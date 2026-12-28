#define _GNU_SOURCE
#include "recording_backend.h"
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/random.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

struct RecorderSession {
 pid_t pid;int pidfd,state,dirfd,tmpfd,timed_out;
 int64_t deadline;
 char *directory;
 char temp[64],filename[32],final[96];
};

static int exact_token(const char*s,size_t max){
 if(!s||!*s||s[0]=='-'||strlen(s)>=max)return 0;
 for(;*s;s++)if(!((*s>='0'&&*s<='9')||(*s>='A'&&*s<='Z')||
   (*s>='a'&&*s<='z')||*s=='-'||*s=='.'||*s=='_'))return 0;
 return 1;
}
static int exact_source(const char*s){
 if(!exact_token(s,129))return 0;
 if(strncmp(s,"alsa_input.",11)&&strncmp(s,"bluez_input.",12))return 0;
 size_t n=strlen(s);if(n<=11||(!strncmp(s,"bluez_input.",12)&&n<=12))return 0;return n<8||strcasecmp(s+n-8,".monitor");
}
static int rect_valid(RecorderRect r){
 return r.w>0&&r.h>0&&r.w<=32768&&r.h<=32768&&r.x>=-1000000&&r.y>=-1000000&&r.x<=1000000&&r.y<=1000000;
}
static int contains(RecorderRect o,RecorderRect a){
 return rect_valid(o)&&rect_valid(a)&&a.x>=o.x&&a.y>=o.y&&
  (int64_t)a.x+a.w<=(int64_t)o.x+o.w&&(int64_t)a.y+a.h<=(int64_t)o.y+o.h;
}
int recorder_options_valid(const RecorderOptions*o){
 if(!o||!exact_token(o->output,128)||!strcasecmp(o->output,"all")||
    !rect_valid(o->bounds)||(o->region!=0&&o->region!=1)||
    (o->region&&!contains(o->bounds,o->area))||
    (o->fps!=15&&o->fps!=30&&o->fps!=60)||(o->format!=1&&o->format!=2)||
    (o->mic!=0&&o->mic!=1))return 0;
 return o->mic?o->mic_verified==1&&exact_source(o->source):o->source&&!*o->source;
}
static char*backend(const char*name){
 const char*path=getenv("PATH");if(!path)return NULL;
 char*dirs=strdup(path),*cursor=NULL,*exe=NULL;if(!dirs)return NULL;
 for(char*d=strtok_r(dirs,":",&cursor);d;d=strtok_r(NULL,":",&cursor)){
   if(*d!='/')continue;
   char candidate[PATH_MAX];int n=snprintf(candidate,sizeof candidate,"%s/%s",d,name);
   struct stat st;
   if(n<0||(size_t)n>=sizeof candidate||access(candidate,X_OK)||stat(candidate,&st)||!S_ISREG(st.st_mode)||(st.st_mode&(S_ISUID|S_ISGID)))continue;
   exe=realpath(candidate,NULL);if(exe)break;
 }
 free(dirs);return exe;
}
int recorder_available(void){char*p=backend("wf-recorder");int ok=p!=NULL;free(p);return ok;}
/* wf-recorder silently expands an invalid region to an entire output.
 * Until a backend can guarantee strict region capture, never invoke it with -g. */
int recorder_region_available(void){return 0;}
static int64_t now_ms(void){
 struct timespec t;if(clock_gettime(CLOCK_MONOTONIC,&t)<0)return 0;
 return (int64_t)t.tv_sec*1000+t.tv_nsec/1000000;
}
static int is_regular_file(RecorderSession*s,struct stat*out){
 return s->tmpfd>=0&&fstatat(s->tmpfd,s->filename,out,AT_SYMLINK_NOFOLLOW)==0&&
  S_ISREG(out->st_mode)&&out->st_uid==getuid()&&out->st_size>0&&out->st_nlink==1;
}
static void cleanup_temp(RecorderSession*s){
 if(s->tmpfd>=0){
   if(*s->filename)(void)unlinkat(s->tmpfd,s->filename,0);
   close(s->tmpfd);s->tmpfd=-1;
 }
 if(s->dirfd>=0&&*s->temp){(void)unlinkat(s->dirfd,s->temp,AT_REMOVEDIR);s->temp[0]=0;}
}
static void finish_child(RecorderSession*s,int status,int known);
static int owned_child_alive(RecorderSession*s){
 if(s->pid<=0)return 0;
 int status=0;pid_t r;
 do r=waitpid(s->pid,&status,WNOHANG);while(r<0&&errno==EINTR);
 if(r==0)return 1;
 finish_child(s,status,r>0);return 0;
}
static void signal_child(RecorderSession*s,int sig){
 if(!owned_child_alive(s))return;
#ifdef SYS_pidfd_send_signal
 if(s->pidfd>=0){
   if(syscall(SYS_pidfd_send_signal,s->pidfd,sig,NULL,0)==0||errno==ESRCH)return;
   /* Some sandboxes allow pidfd_open but deny pidfd_send_signal.
      Revalidate the still-owned child before falling back to its PID. */
   if(!owned_child_alive(s))return;
 }
#endif
 /* An unreaped direct child cannot have its PID reused. */
 (void)kill(s->pid,sig);
}
static void finish_child(RecorderSession*s,int status,int known){
 s->pid=0;if(s->pidfd>=0){close(s->pidfd);s->pidfd=-1;}
 struct stat st;
 if(s->state==RECORDER_STOPPING&&!s->timed_out&&known&&WIFEXITED(status)&&WEXITSTATUS(status)==0&&is_regular_file(s,&st)){
   s->state=RECORDER_REVIEW;return;
 }
 s->state=s->state==RECORDER_ABORTING?RECORDER_CANCELLED:RECORDER_FAILED;
 cleanup_temp(s);
}
int recorder_poll(RecorderSession*s){
 if(!s)return RECORDER_FAILED;
 if(s->pid<=0)return s->state;
 int status=0;pid_t r;
 do r=waitpid(s->pid,&status,WNOHANG);while(r<0&&errno==EINTR);
 if(r>0||r<0){finish_child(s,status,r>0);return s->state;}
 if(s->state==RECORDER_STOPPING&&!s->timed_out&&now_ms()>=s->deadline){
   /* Timeout is failure, not a saveable recording. Keep process ownership
      until SIGKILL is reaped; never silently detach. */
   s->timed_out=1;signal_child(s,SIGKILL);
 }
 return s->state;
}
int recorder_poll_fd(const RecorderSession*s){return s?s->pidfd:-1;}
int recorder_stop(RecorderSession*s){
 if(!s||recorder_poll(s)!=RECORDER_RUNNING)return -1;
 s->state=RECORDER_STOPPING;s->deadline=now_ms()+5000;signal_child(s,SIGINT);return 0;
}
void recorder_abort(RecorderSession*s){
 if(!s)return;
 if(s->pid>0){s->state=RECORDER_ABORTING;signal_child(s,SIGKILL);}
 else if(s->state!=RECORDER_SAVED){cleanup_temp(s);s->state=RECORDER_CANCELLED;}
}
static int random_stem(char*out,size_t cap){
 unsigned char bytes[12];size_t used=0;
 while(used<sizeof bytes){
   ssize_t n=getrandom(bytes+used,sizeof bytes-used,0);
   if(n<0&&errno==EINTR)continue;
   if(n<=0)return -1;
   used+=(size_t)n;
 }
 if(cap<sizeof bytes*2+1)return -1;
 const char hex[]="0123456789abcdef";
 for(size_t i=0;i<sizeof bytes;i++){out[i*2]=hex[bytes[i]>>4];out[i*2+1]=hex[bytes[i]&15];}
 out[sizeof bytes*2]=0;return 0;
}
static int make_temp(RecorderSession*s,const char*directory,int format){
 if(!directory||directory[0]!='/'||strlen(directory)>=PATH_MAX-128)return -1;
 for(const unsigned char*p=(const unsigned char*)directory;*p;p++)if(*p<32||*p==127)return -1;
 s->directory=realpath(directory,NULL);if(!s->directory)return -1;
 s->dirfd=open(s->directory,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
 struct stat st;
 if(s->dirfd<0||fstat(s->dirfd,&st)<0||st.st_uid!=getuid()||(st.st_mode&0022))return -1;
 char stem[25];
 if(random_stem(stem,sizeof stem)<0)return -1;
 snprintf(s->temp,sizeof s->temp,".sangui-recording-%s",stem);
 if(mkdirat(s->dirfd,s->temp,0700)<0){s->temp[0]=0;return -1;}
 s->tmpfd=openat(s->dirfd,s->temp,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
 if(s->tmpfd<0)return -1;
 const char*ext=format==1?"mp4":"mkv";
 snprintf(s->filename,sizeof s->filename,"capture.%s",ext);
 time_t t=time(NULL);struct tm tm;char date[24]="recording";
 if(localtime_r(&t,&tm))strftime(date,sizeof date,"%Y%m%d-%H%M%S",&tm);
 snprintf(s->final,sizeof s->final,"Sangui-%s-%s.%s",date,stem,ext);
 return 0;
}
RecorderSession*recorder_start(const char*directory,const RecorderOptions*o){
 if(!recorder_options_valid(o)||o->indicator!=1||o->unlocked!=1||o->region)return NULL;
 char*exe=backend("wf-recorder");if(!exe)return NULL;
 RecorderSession*s=calloc(1,sizeof *s);
 if(!s){free(exe);return NULL;}
 s->dirfd=s->tmpfd=s->pidfd=-1;s->state=RECORDER_FAILED;
 if(make_temp(s,directory,o->format)<0)goto fail;
 char output[160],fps[32],mux[40],file[64],audio[160];
 snprintf(output,sizeof output,"--output=%s",o->output);
 snprintf(fps,sizeof fps,"--framerate=%d",o->fps);
 snprintf(mux,sizeof mux,"--muxer=%s",o->format==1?"mp4":"matroska");
 snprintf(file,sizeof file,"--file=%s",s->filename);
 char*argv[8]={exe,output,fps,mux,file,NULL,NULL,NULL};
 if(o->mic){snprintf(audio,sizeof audio,"--audio=%s",o->source);argv[5]=audio;argv[6]="--audio-backend=pulse";}
 int errors[2];if(pipe2(errors,O_CLOEXEC)<0)goto fail;
 int nullfd=open("/dev/null",O_RDWR|O_CLOEXEC);
 if(nullfd<0){close(errors[0]);close(errors[1]);goto fail;}
 long maxfd=sysconf(_SC_OPEN_MAX);if(maxfd<0)maxfd=1024;
 pid_t parent=getpid();pid_t pid=fork();
 if(pid==0){
   close(errors[0]);
   unsigned char failed=1;
   if(prctl(PR_SET_PDEATHSIG,SIGKILL)<0||getppid()!=parent||fchdir(s->tmpfd)<0||
      dup2(nullfd,0)<0||dup2(nullfd,1)<0||dup2(nullfd,2)<0)goto child_fail;
   umask(077);
   signal(SIGINT,SIG_DFL);signal(SIGTERM,SIG_DFL);
#ifdef SYS_close_range
   if(syscall(SYS_close_range,3u,~0u,4u)<0)
#endif
     for(long fd=3;fd<maxfd;fd++)if(fd!=errors[1])close((int)fd);
   execv(exe,argv);
child_fail:
   (void)write(errors[1],&failed,1);_exit(127);
 }
 close(errors[1]);close(nullfd);
 if(pid<0){close(errors[0]);goto fail;}
 s->pid=pid;s->state=RECORDER_RUNNING;
#ifdef SYS_pidfd_open
 s->pidfd=(int)syscall(SYS_pidfd_open,pid,0);
#endif
 unsigned char failed;ssize_t n;
 do n=read(errors[0],&failed,1);while(n<0&&errno==EINTR);
 close(errors[0]);free(exe);
 if(n!=0){recorder_close(s);return NULL;}
 return s;
fail:
 free(exe);recorder_close(s);return NULL;
}
int recorder_destination(const RecorderSession*s,char*out,size_t capacity){
 if(!s||!out||!s->directory||!*s->final||strlen(s->directory)+1+strlen(s->final)>=capacity)return -1;
 snprintf(out,capacity,"%s/%s",s->directory,s->final);return 0;
}
int recorder_save(RecorderSession*s,char*saved,size_t capacity){
 if(!s||!saved||!capacity||recorder_poll(s)!=RECORDER_REVIEW)return -1;
 size_t len=strlen(s->directory)+1+strlen(s->final);
 if(len>=capacity)return -1;
 struct stat expected,actual;
 if(!is_regular_file(s,&expected))return -1;
 int fd=openat(s->tmpfd,s->filename,O_RDONLY|O_NOFOLLOW|O_CLOEXEC);
 if(fd<0)return -1;
 int ok=fstat(fd,&actual)==0&&actual.st_dev==expected.st_dev&&actual.st_ino==expected.st_ino&&
  fchmod(fd,0600)==0&&fsync(fd)==0;
 close(fd);if(!ok)return -1;
 /* Hard-link only after a successful explicit stop. Never overwrite. The
    private temp and destination are on the same filesystem by construction. */
 if(linkat(s->tmpfd,s->filename,s->dirfd,s->final,0)<0)return -1;
 if(fsync(s->dirfd)<0){(void)unlinkat(s->dirfd,s->final,0);return -1;}
 snprintf(saved,capacity,"%s/%s",s->directory,s->final);
 cleanup_temp(s);s->state=RECORDER_SAVED;return 0;
}
void recorder_close(RecorderSession*s){
 if(!s)return;
 if(s->pid>0){
   recorder_abort(s);int status;
   /* signal_child may already have reaped this exact child. Never waitpid(0). */
   if(s->pid>0){while(waitpid(s->pid,&status,0)<0&&errno==EINTR){}s->pid=0;}
 }
 if(s->pidfd>=0)close(s->pidfd);
 cleanup_temp(s);if(s->dirfd>=0)close(s->dirfd);free(s->directory);free(s);
}
