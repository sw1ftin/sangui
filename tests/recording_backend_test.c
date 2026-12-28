#define _GNU_SOURCE
#include "../native/recording_backend.h"
#include <assert.h>
#include <fcntl.h>
#include <dirent.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

static void pause_ms(int ms){struct timespec t={.tv_sec=ms/1000,.tv_nsec=(ms%1000)*1000000L};nanosleep(&t,NULL);}
static int wait_status(RecorderSession*s,int expected){
 for(int i=0;i<200;i++){
  int state=recorder_poll(s);
  if(state==expected)return 1;
  if(state<0)return state==expected;
  pause_ms(10);
 }
 return 0;
}
static void check_parent_death(const char*directory,RecorderOptions*o){
 assert(prctl(PR_SET_CHILD_SUBREAPER,1)==0);
 pid_t owner=fork();assert(owner>=0);
 if(!owner){
  RecorderSession*s=recorder_start(directory,o);assert(s);
  pause_ms(150);assert(recorder_poll(s)==RECORDER_RUNNING);
  /* Simulate abrupt loss of the visible recorder controller. */
  _exit(0);
 }
 int status;assert(waitpid(owner,&status,0)==owner&&WIFEXITED(status)&&WEXITSTATUS(status)==0);
 pid_t backend=-1;
 for(int i=0;i<200;i++){
  backend=waitpid(-1,&status,WNOHANG);if(backend>0)break;
  pause_ms(10);
 }
 assert(backend>0&&WIFSIGNALED(status)&&WTERMSIG(status)==SIGKILL);
 /* The killed owner cannot clean up its private unfinished fixture; nothing
    is published. Only the exact known test temporary directory is removed. */
 DIR*d=opendir(directory);assert(d);struct dirent*e;int partial=0;
 int dfd=dirfd(d);
 while((e=readdir(d))){
  if(!strncmp(e->d_name,".sangui-recording-",18)){
   int tmp=openat(dfd,e->d_name,O_RDONLY|O_DIRECTORY|O_NOFOLLOW);assert(tmp>=0);
   assert(unlinkat(tmp,"capture.mp4",0)==0);close(tmp);
   assert(unlinkat(dfd,e->d_name,AT_REMOVEDIR)==0);partial++;
  }else assert(!strcmp(e->d_name,".")||!strcmp(e->d_name,".."));
 }
 closedir(d);assert(partial==1);
}
int main(int argc,char**argv){
 assert(argc==2);
 char path[]="/tmp/sangui-record-test-XXXXXX";assert(mkdtemp(path));
 RecorderOptions opt={.output="eDP-1",.bounds={-1920,0,1920,1080},.area={-1900,10,200,100},
  .region=1,.fps=30,.format=1,.mic=0,.source="",.indicator=1,.unlocked=1};
 assert(recorder_options_valid(&opt));
 opt.area.x=-10;assert(!recorder_options_valid(&opt));opt.area.x=-1900;
 opt.output="--help";assert(!recorder_options_valid(&opt));opt.output="eDP-1";
 opt.mic=1;opt.source="alsa_output.foo.monitor";assert(!recorder_options_valid(&opt));
 opt.source="alsa_input.foo";assert(!recorder_options_valid(&opt));opt.mic_verified=1;assert(recorder_options_valid(&opt));
 opt.mic=0;opt.source="";opt.mic_verified=0;
 opt.indicator=0;assert(!recorder_start(path,&opt));opt.indicator=1;
 opt.unlocked=0;assert(!recorder_start(path,&opt));opt.unlocked=1;
 assert(setenv("PATH",argv[1],1)==0&&recorder_available());
 assert(!recorder_region_available()&&!recorder_start(path,&opt));
 opt.region=0;
 RecorderSession*s=recorder_start(path,&opt);assert(s);
 char saved[4096];assert(recorder_save(s,saved,sizeof saved)<0);
 pause_ms(150);assert(recorder_stop(s)==0);
 assert(wait_status(s,RECORDER_REVIEW));
 char expected[4096];assert(recorder_destination(s,expected,sizeof expected)==0);
 int occupied=open(expected,O_WRONLY|O_CREAT|O_EXCL,0600);assert(occupied>=0);
 assert(write(occupied,"do not overwrite",16)==16);close(occupied);
 assert(recorder_save(s,saved,sizeof saved)<0&&recorder_poll(s)==RECORDER_REVIEW);
 occupied=open(expected,O_RDONLY);char held[17]={0};assert(occupied>=0&&read(occupied,held,16)==16&&!strcmp(held,"do not overwrite"));close(occupied);unlink(expected);
 assert(recorder_save(s,saved,sizeof saved)==0&&!strcmp(expected,saved));
 struct stat st;assert(!stat(saved,&st)&&S_ISREG(st.st_mode)&&st.st_size>0&&(st.st_mode&077)==0);
 FILE*f=fopen(saved,"r");assert(f);char data[2048]={0};assert(fread(data,1,sizeof data-1,f)>0);fclose(f);
 assert(strstr(data,"--output=eDP-1")&&!strstr(data,"--geometry")&&strstr(data,"--framerate=30")&&strstr(data,"--muxer=mp4"));
 assert(!strstr(data,"--audio"));recorder_close(s);assert(!unlink(saved));
 s=recorder_start(path,&opt);assert(s);pause_ms(100);recorder_abort(s);recorder_close(s);
 assert(setenv("RECORDER_FIXTURE_FAIL","1",1)==0);
 s=recorder_start(path,&opt);assert(s);assert(wait_status(s,RECORDER_FAILED));
 assert(recorder_save(s,saved,sizeof saved)<0);recorder_close(s);unsetenv("RECORDER_FIXTURE_FAIL");
 opt.mic=1;opt.mic_verified=1;opt.source="alsa_input.fixture";opt.format=2;opt.fps=60;
 s=recorder_start(path,&opt);assert(s);pause_ms(150);assert(recorder_stop(s)==0);
 assert(wait_status(s,RECORDER_REVIEW));assert(recorder_save(s,saved,sizeof saved)==0);
 f=fopen(saved,"r");assert(f);memset(data,0,sizeof data);assert(fread(data,1,sizeof data-1,f)>0);fclose(f);
 assert(strstr(data,"--audio=alsa_input.fixture")&&strstr(data,"--audio-backend=pulse")&&strstr(data,"--muxer=matroska")&&strstr(data,"--framerate=60"));
 recorder_close(s);unlink(saved);
 opt.mic=0;opt.mic_verified=0;opt.source="";opt.format=1;opt.fps=30;
 assert(setenv("RECORDER_FIXTURE_STUCK","1",1)==0);
 s=recorder_start(path,&opt);assert(s);pause_ms(150);assert(recorder_stop(s)==0);
 int saw_failure=0;for(int i=0;i<700;i++){
   int state=recorder_poll(s);if(state==RECORDER_FAILED){saw_failure=1;break;}
   assert(state==RECORDER_STOPPING);pause_ms(10);
 }
 assert(saw_failure&&recorder_save(s,saved,sizeof saved)<0);recorder_close(s);unsetenv("RECORDER_FIXTURE_STUCK");
 check_parent_death(path,&opt);
 /* Failure/abort must not leave a published or partial file in this directory. */
 assert(rmdir(path)==0);
 puts("PASS: optional recorder literal argv, explicit start/stop/save, region containment, mic opt-in and cleanup");
}
