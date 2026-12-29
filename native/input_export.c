#define _GNU_SOURCE
#include "input_export.h"
#include "input_edit_wire.h"
#include "input_snapshot.h"
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#define EXPORT_MAX 4096
static const char name[]="input.lua",marker[]="-- Sangui input v1\n";
static bool owned(struct stat s){return s.st_uid==getuid()&&!(s.st_mode&0022);}
static bool directory(int fd){struct stat s;return !fstat(fd,&s)&&S_ISDIR(s.st_mode)&&owned(s);}
static int open_root(const char *path){
 if(!path||*path!='/'||strlen(path)>=PATH_MAX)return -1;
 int dir=open("/",O_RDONLY|O_DIRECTORY|O_CLOEXEC);if(dir<0)return -1;
 const char *p=path+1;while(*p){const char *e=strchr(p,'/');size_t n=e?(size_t)(e-p):strlen(p);char component[NAME_MAX+1];
  if(!n||n>NAME_MAX||(n==1&&*p=='.')||(n==2&&!memcmp(p,"..",2)))break;
  memcpy(component,p,n);component[n]=0;
  int next=openat(dir,component,O_DIRECTORY|O_RDONLY|O_NOFOLLOW|O_CLOEXEC);
  if(next<0&&errno==ENOENT&&!e&&!strcmp(component,"sangui")){if(mkdirat(dir,component,0700)&&errno!=EEXIST)break;next=openat(dir,component,O_DIRECTORY|O_RDONLY|O_NOFOLLOW|O_CLOEXEC);}
  if(next<0)break;close(dir);dir=next;
  if(!e){if(!strcmp(component,"sangui")&&directory(dir))return dir;break;}
  p=e+1;
 }close(dir);return -1;
}
static bool safe_file(struct stat s){return S_ISREG(s.st_mode)&&owned(s)&&s.st_nlink==1&&s.st_size>=0&&s.st_size<EXPORT_MAX;}
static bool same(struct stat a,struct stat b){return a.st_dev==b.st_dev&&a.st_ino==b.st_ino&&a.st_size==b.st_size&&a.st_ctim.tv_sec==b.st_ctim.tv_sec&&a.st_ctim.tv_nsec==b.st_ctim.tv_nsec;}
static int load(int dir,char *buf,struct stat *st){
 struct stat entry;if(fstatat(dir,name,&entry,AT_SYMLINK_NOFOLLOW))return errno==ENOENT?0:-1;if(!safe_file(entry))return -1;
 int fd=openat(dir,name,O_RDONLY|O_NONBLOCK|O_NOFOLLOW|O_CLOEXEC);if(fd<0)return -1;int result=-1;struct stat after;size_t n=0;
 if(fstat(fd,st)||!safe_file(*st)||!same(*st,entry))goto done;
 while(n<EXPORT_MAX){ssize_t r=read(fd,buf+n,EXPORT_MAX-n);if(r<0&&errno==EINTR)continue;if(r<0)goto done;if(!r)break;n+=(size_t)r;}
 if(n!=(size_t)st->st_size||n>=EXPORT_MAX||memchr(buf,0,n)||fstat(fd,&after)||!same(*st,after))goto done;
 buf[n]=0;result=(int)n; /* empty existing file is never accepted */
 if(!n)result=-1;
 done:close(fd);return result;
}
static int entry(char *out,size_t cap,int id,int value){
 char line[128];if(!input_edit_config_line(id,value,line,sizeof line))return -1;
 int n=snprintf(out,cap,"-- option %d %d\n%s\n",id,value,line);return n>0&&(size_t)n<cap?n:-1;
}
static bool read_entries(const char *buf,int size,int *values,bool *present){
 if(!size)return true;size_t off=sizeof marker-1;if((size_t)size<off||memcmp(buf,marker,off))return false;
 int last=-1;while(off<(size_t)size){int id,value;char *end;const char *p=buf+off;
  if(strncmp(p,"-- option ",10))return false;p+=10;errno=0;long a=strtol(p,&end,10);if(errno||end==p||*end!=' '||a<0||a>=INPUT_OPTION_COUNT)return false;
  p=end+1;errno=0;long b=strtol(p,&end,10);if(errno||end==p||*end!='\n'||b<INT_MIN||b>INT_MAX)return false;id=(int)a;value=(int)b;
  if(id<=last)return false;char canonical[160];int n=entry(canonical,sizeof canonical,id,value);if(n<0||(size_t)n>(size_t)size-off||memcmp(buf+off,canonical,(size_t)n))return false;
  values[id]=value;present[id]=true;last=id;off+=(size_t)n;
 }return true;
}
static bool write_all(int fd,const char *p,size_t n){while(n){ssize_t k=write(fd,p,n);if(k<0&&errno==EINTR)continue;if(k<=0)return false;p+=k;n-=(size_t)k;}return true;}
int input_export_write(const char *root,int id,int units){
 char scratch[160];if(entry(scratch,sizeof scratch,id,units)<0)return -1;
 int rootfd=open_root(root);if(rootfd<0)return -1;int dir=-1,fd=-1,result=-1;char temp[64]={0};bool made=false;
 if(mkdirat(rootfd,"generated",0700)&&errno!=EEXIST)goto done;
 dir=openat(rootfd,"generated",O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);if(dir<0||!directory(dir)||flock(dir,LOCK_EX|LOCK_NB))goto done;
 char previous[EXPORT_MAX],current[EXPORT_MAX],next[EXPORT_MAX];struct stat oldst,newst;int old=load(dir,previous,&oldst);if(old<0)goto done;
 int values[INPUT_OPTION_COUNT]={0};bool present[INPUT_OPTION_COUNT]={0};if(!read_entries(previous,old,values,present))goto done;
 values[id]=units;present[id]=true;size_t n=sizeof marker-1;memcpy(next,marker,n);
 for(int i=0;i<INPUT_OPTION_COUNT;i++)if(present[i]){int k=entry(next+n,sizeof next-n,i,values[i]);if(k<0)goto done;n+=(size_t)k;}
 if(old==(int)n&&!memcmp(previous,next,n)){result=0;goto done;}
 for(unsigned i=0;i<32;i++){snprintf(temp,sizeof temp,".input-%ld-%u",(long)getpid(),i);fd=openat(dir,temp,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0600);if(fd>=0){made=true;break;}if(errno!=EEXIST)goto done;}
 if(fd<0||!write_all(fd,next,n)||fsync(fd))goto done;
 if(close(fd)){fd=-1;goto done;}fd=-1;
 int fresh=load(dir,current,&newst);if(fresh!=old||(old>0&&(!same(oldst,newst)||memcmp(previous,current,(size_t)old))))goto done;
 if(old==0){if(linkat(dir,temp,dir,name,0))goto done;if(unlinkat(dir,temp,0))goto done;}else if(renameat(dir,temp,dir,name))goto done;
 made=false;if(!fsync(dir))result=0;
 done:if(fd>=0)close(fd);if(made)unlinkat(dir,temp,0);if(dir>=0)close(dir);close(rootfd);return result;
}
