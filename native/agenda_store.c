#define _GNU_SOURCE
#include "agenda_store.h"
#include <glib.h>
#include <glib/gstdio.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#define AGENDA_CAP 65536u
#define AGENDA_FILE "agenda.tsv"
#define AGENDA_LOCK "agenda.lock"

static int private_dir(int create){
 char *path=g_build_filename(g_get_user_state_dir(),"sangui",NULL);
 if(create&&g_mkdir_with_parents(path,0700)<0){g_free(path);return -1;}
 int fd=open(path,O_RDONLY|O_DIRECTORY|O_CLOEXEC|O_NOFOLLOW);int err=errno;g_free(path);
 if(fd<0){if(!create&&err==ENOENT)return -2;return -1;}
 struct stat st;if(fstat(fd,&st)<0||!S_ISDIR(st.st_mode)||st.st_uid!=getuid()||(st.st_mode&077)){close(fd);return -1;}
 return fd;
}
static int valid_bytes(const uint8_t *data,size_t n){return data&&n>0&&n<=AGENDA_CAP&&!memchr(data,0,n)&&g_utf8_validate((const char*)data,(gssize)n,NULL);}
static ssize_t read_retry(int fd,void *buf,size_t n){ssize_t got;do{got=read(fd,buf,n);}while(got<0&&errno==EINTR);return got;}
static int read_at(int dir,uint8_t *out,size_t cap){
 int fd=openat(dir,AGENDA_FILE,O_RDONLY|O_NONBLOCK|O_CLOEXEC|O_NOFOLLOW);
 if(fd<0)return errno==ENOENT?0:-1;
 struct stat st;if(fstat(fd,&st)<0||!S_ISREG(st.st_mode)||st.st_uid!=getuid()||(st.st_mode&077)||st.st_size<=0||(uint64_t)st.st_size>cap||(uint64_t)st.st_size>AGENDA_CAP){close(fd);return -1;}
 size_t pos=0,need=(size_t)st.st_size;while(pos<need){ssize_t n=read_retry(fd,out+pos,need-pos);if(n<=0){close(fd);return -1;}pos+=(size_t)n;}
 uint8_t extra;ssize_t n=read_retry(fd,&extra,1);close(fd);
 return n==0&&valid_bytes(out,pos)?(int)pos:-1;
}
int agenda_store_read(uint8_t *out,size_t cap){
 if(!out||!cap||cap>AGENDA_CAP)return -1;
 int dir=private_dir(0);if(dir==-2)return 0;if(dir<0)return -1;
 int n=read_at(dir,out,cap);close(dir);return n;
}
static int matches(int dir,const uint8_t *expected,size_t len){
 uint8_t existing[AGENDA_CAP];int n=read_at(dir,existing,sizeof existing);
 return n>=0&&(size_t)n==len&&(!len||!memcmp(existing,expected,len));
}
static int writer_lock(int dir){
 int fd=openat(dir,AGENDA_LOCK,O_RDWR|O_CREAT|O_NONBLOCK|O_CLOEXEC|O_NOFOLLOW,0600);
 if(fd<0)return -1;
 struct stat st;if(fstat(fd,&st)<0||!S_ISREG(st.st_mode)||st.st_uid!=getuid()||(st.st_mode&077)||st.st_nlink!=1||flock(fd,LOCK_EX|LOCK_NB)<0){close(fd);return -1;}
 return fd;
}
static int write_all(int fd,const uint8_t *data,size_t n){
 size_t pos=0;while(pos<n){ssize_t rc=write(fd,data+pos,n-pos);if(rc<0&&errno==EINTR)continue;if(rc<=0)return -1;pos+=(size_t)rc;}return 0;
}
int agenda_store_save(const uint8_t *expected,size_t expected_len,const uint8_t *data,size_t len){
 if(!valid_bytes(data,len)||(expected_len&&!valid_bytes(expected,expected_len)))return -1;
 int dir=private_dir(1);if(dir<0)return -1;
 int lock=writer_lock(dir);if(lock<0){close(dir);return -1;}
 if(!matches(dir,expected,expected_len)){close(lock);close(dir);return -1;}
 char tmp[64];int fd=-1;for(int i=0;i<8;i++){snprintf(tmp,sizeof tmp,".agenda-%08x.tmp",g_random_int());fd=openat(dir,tmp,O_WRONLY|O_CREAT|O_EXCL|O_CLOEXEC|O_NOFOLLOW,0600);if(fd>=0||errno!=EEXIST)break;}
 if(fd<0){close(lock);close(dir);return -1;}
 int ok=write_all(fd,data,len)==0&&fsync(fd)==0;
 if(close(fd)<0)ok=0;
 if(ok)ok=matches(dir,expected,expected_len)&&renameat(dir,tmp,dir,AGENDA_FILE)==0;
 if(ok){(void)fsync(dir);}else{(void)unlinkat(dir,tmp,0);}
 close(lock);close(dir);return ok?0:-1;
}
int32_t sangui_shm_agenda_read(uint8_t*out,uint64_t cap){return cap<=AGENDA_CAP?agenda_store_read(out,(size_t)cap):-1;}
int32_t sangui_shm_agenda_save(const uint8_t *expected,uint64_t expected_len,const uint8_t *data,uint64_t len){
 return expected_len<=AGENDA_CAP&&len<=AGENDA_CAP?agenda_store_save(expected,(size_t)expected_len,data,(size_t)len):-1;
}
