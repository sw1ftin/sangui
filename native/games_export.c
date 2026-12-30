#define _GNU_SOURCE
#include "games_export.h"
#include <stdbool.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

static const char name[]="games.lua";
static const char disabled[]="-- Sangui games v1\n";
/* Upstream fullscreen=true covers maximized and fullscreen; content restricts
 * to applications declaring game content, and focus prevents a background trap. */
static const char enabled[]="-- Sangui games v1\nhl.window_rule({match={content=\"game\",fullscreen=true,focus=true},confine_pointer=true})\n";
static bool owned(struct stat s){return s.st_uid==getuid()&&!(s.st_mode&0022);}
static bool directory(int fd){struct stat s;return !fstat(fd,&s)&&S_ISDIR(s.st_mode)&&owned(s);}
static bool same(struct stat a,struct stat b){return a.st_dev==b.st_dev&&a.st_ino==b.st_ino&&a.st_size==b.st_size&&a.st_ctim.tv_sec==b.st_ctim.tv_sec&&a.st_ctim.tv_nsec==b.st_ctim.tv_nsec;}
/* Return -2 only for an absent final directory; never create during status read. */
static int open_root(const char *path,bool create){
 if(!path||*path!='/'||strlen(path)>=PATH_MAX)return -1;
 int dir=open("/",O_RDONLY|O_DIRECTORY|O_CLOEXEC);if(dir<0)return -1;
 const char *p=path+1;while(*p){
  const char *e=strchr(p,'/');size_t n=e?(size_t)(e-p):strlen(p);char component[NAME_MAX+1];
  if(!n||n>NAME_MAX||(n==1&&*p=='.')||(n==2&&!memcmp(p,"..",2)))break;
  memcpy(component,p,n);component[n]=0;
  int next=openat(dir,component,O_DIRECTORY|O_RDONLY|O_NOFOLLOW|O_CLOEXEC);
  if(next<0&&errno==ENOENT&&!e&&!strcmp(component,"sangui")){
   if(!create){close(dir);return -2;}
   if(mkdirat(dir,component,0700)&&errno!=EEXIST)break;
   next=openat(dir,component,O_DIRECTORY|O_RDONLY|O_NOFOLLOW|O_CLOEXEC);
  }
  if(next<0)break;
  close(dir);dir=next;
  if(!e){if(!strcmp(component,"sangui")&&directory(dir))return dir;break;}
  p=e+1;
 }close(dir);return -1;
}
static int generated(int root,bool create){
 if(create&&mkdirat(root,"generated",0700)&&errno!=EEXIST)return -1;
 int dir=openat(root,"generated",O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
 if(dir<0)return errno==ENOENT&&!create?-2:-1;
 if(!directory(dir)){close(dir);return -1;}return dir;
}
static bool safe_file(struct stat st){return S_ISREG(st.st_mode)&&owned(st)&&st.st_nlink==1&&(st.st_size==(off_t)(sizeof disabled-1)||st.st_size==(off_t)(sizeof enabled-1));}
static int read_state(int dir,struct stat *st){
 struct stat entry;if(fstatat(dir,name,&entry,AT_SYMLINK_NOFOLLOW))return errno==ENOENT?GAMES_ABSENT:GAMES_UNMANAGED;
 if(!safe_file(entry))return GAMES_UNMANAGED;
 int fd=openat(dir,name,O_RDONLY|O_NONBLOCK|O_NOFOLLOW|O_CLOEXEC);if(fd<0)return GAMES_UNMANAGED;
 int result=GAMES_UNMANAGED;struct stat after;char buf[sizeof enabled];size_t n=0;
 if(fstat(fd,st)||!safe_file(*st)||!same(*st,entry))goto done;
 while(n<sizeof buf){ssize_t r=read(fd,buf+n,sizeof buf-n);if(r<0&&errno==EINTR)continue;if(r<0)goto done;if(!r)break;n+=(size_t)r;}
 if(n!=(size_t)st->st_size||fstat(fd,&after)||!same(*st,after))goto done;
 if(n==sizeof enabled-1&&!memcmp(buf,enabled,n))result=GAMES_ENABLED;
 if(n==sizeof disabled-1&&!memcmp(buf,disabled,n))result=GAMES_DISABLED;
 done:close(fd);return result;
}
int games_export_status(const char *root){
 int r=open_root(root,false);if(r<0)return r==-2?GAMES_ABSENT:GAMES_UNMANAGED;
 int d=generated(r,false);close(r);if(d<0)return d==-2?GAMES_ABSENT:GAMES_UNMANAGED;
 struct stat st;int state=read_state(d,&st);close(d);return state;
}
static bool write_all(int fd,const char *p,size_t n){while(n){ssize_t k=write(fd,p,n);if(k<0&&errno==EINTR)continue;if(k<=0)return false;p+=k;n-=(size_t)k;}return true;}
int games_export_write(const char *root,int expected,int on){
 if(expected<GAMES_ABSENT||expected>GAMES_ENABLED||(on!=0&&on!=1)||(!on&&expected==GAMES_ABSENT))return -1;
 /* First compare without creating directories; callers supply the actual paint state. */
 if(games_export_status(root)!=expected)return -1;
 int r=open_root(root,true);if(r<0)return -1;int d=generated(r,true);close(r);if(d<0)return -1;
 int fd=-1,result=-1;char temp[64]={0};bool made=false;
 if(flock(d,LOCK_EX|LOCK_NB))goto done;
 struct stat oldst,newst;int old=read_state(d,&oldst);if(old!=expected)goto done;
 if(old==(on?GAMES_ENABLED:GAMES_DISABLED)){result=0;goto done;}
 for(unsigned i=0;i<32;i++){
  snprintf(temp,sizeof temp,".games-%ld-%u",(long)getpid(),i);
  fd=openat(d,temp,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0600);
  if(fd>=0){made=true;break;}if(errno!=EEXIST)goto done;
 }
 const char *next=on?enabled:disabled;
 if(fd<0||!write_all(fd,next,strlen(next))||fsync(fd))goto done;
 if(close(fd)){fd=-1;goto done;}fd=-1;
 int fresh=read_state(d,&newst);if(fresh!=old||(old>0&&!same(oldst,newst)))goto done;
 if(old==GAMES_ABSENT){if(linkat(d,temp,d,name,0)||unlinkat(d,temp,0))goto done;}
 else if(renameat(d,temp,d,name))goto done;
 made=false;if(!fsync(d))result=0;
 done:if(fd>=0)close(fd);if(made)unlinkat(d,temp,0);close(d);return result;
}
