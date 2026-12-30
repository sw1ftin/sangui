#define _GNU_SOURCE
#include "input_edit_endpoint.h"
#include <errno.h>
#include <fcntl.h>
#include <glib.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <sys/file.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>

typedef struct {int runtime,instance,lock;struct sockaddr_un address;dev_t device;ino_t inode;gint64 end;} Endpoint;
static bool runtime_clean(const char*r,size_t*n){
 if(!r||r[0]!='/'||!r[1])return false;*n=strnlen(r,sizeof(((struct sockaddr_un*)0)->sun_path));if(*n>=sizeof(((struct sockaddr_un*)0)->sun_path))return false;while(*n>1&&r[*n-1]=='/')(*n)--;
 if(*n<=1||*n>=sizeof(((struct sockaddr_un*)0)->sun_path))return false;
 size_t begin=1;for(size_t i=1;i<=*n;i++){unsigned char c=i==*n?'/':(unsigned char)r[i];if(c<32||c==127)return false;if(c=='/'){size_t len=i-begin;if(!len||(len==1&&r[begin]=='.')||(len==2&&r[begin]=='.'&&r[begin+1]=='.'))return false;begin=i+1;}}
 return true;
}
static bool signature_clean(const char*s){if(!s||!*s||strnlen(s,sizeof(((struct sockaddr_un*)0)->sun_path))>=sizeof(((struct sockaddr_un*)0)->sun_path)||!strcmp(s,".")||!strcmp(s,".."))return false;for(const unsigned char*p=(const unsigned char*)s;*p;p++)if(!g_ascii_isalnum(*p)&&*p!='_'&&*p!='-'&&*p!='.')return false;return true;}
int input_edit_endpoint_path(const char*r,const char*s,char*out,size_t cap){size_t n;if(!out||!cap||!runtime_clean(r,&n)||!signature_clean(s))return -1;int k=snprintf(out,cap,"%.*s/hypr/%s/.socket.sock",(int)n,r,s);return k>0&&(size_t)k<cap&&(size_t)k<sizeof(((struct sockaddr_un*)0)->sun_path)?0:-1;}
static int runtime_open(const char*path,size_t n){
 int fd=open("/",O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK);if(fd<0)return -1;size_t begin=1;
 for(size_t i=1;i<=n;i++)if(i==n||path[i]=='/'){
  char part[sizeof(((struct sockaddr_un*)0)->sun_path)];size_t len=i-begin;if(!len||len>=sizeof part){close(fd);return -1;}memcpy(part,path+begin,len);part[len]=0;
  int next=openat(fd,part,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK);close(fd);if(next<0)return -1;fd=next;begin=i+1;
 }
 return fd;
}
static bool owned_directory(int fd,bool private_root){struct stat st;return fd>=0&&!fstat(fd,&st)&&S_ISDIR(st.st_mode)&&st.st_uid==geteuid()&&!(st.st_mode&(private_root?077:022));}
static void endpoint_close(Endpoint*e){if(e->lock>=0)close(e->lock);if(e->instance>=0)close(e->instance);if(e->runtime>=0)close(e->runtime);*e=(Endpoint){.runtime=-1,.instance=-1,.lock=-1};}
static bool socket_identity(Endpoint*e,struct stat*out){struct stat a,b;if(fstatat(e->instance,".socket.sock",&a,AT_SYMLINK_NOFOLLOW)||lstat(e->address.sun_path,&b)||!S_ISSOCK(a.st_mode)||!S_ISSOCK(b.st_mode)||a.st_uid!=geteuid()||b.st_uid!=geteuid()||a.st_dev!=b.st_dev||a.st_ino!=b.st_ino)return false;*out=a;return true;}
static bool socket_same(Endpoint*e){struct stat st;return socket_identity(e,&st)&&st.st_dev==e->device&&st.st_ino==e->inode;}
static int remaining(Endpoint*e){gint64 left=e->end-g_get_monotonic_time();return left>=1000?(int)(left/1000):0;}
static int endpoint_open(Endpoint*e,int timeout){
 *e=(Endpoint){.runtime=-1,.instance=-1,.lock=-1,.address={.sun_family=AF_UNIX}};
 const char*r=getenv("XDG_RUNTIME_DIR"),*s=getenv("HYPRLAND_INSTANCE_SIGNATURE"),*niri=getenv("NIRI_SOCKET"),*mango=getenv("MANGO_INSTANCE_SIGNATURE");size_t n;
 if(timeout<=0||timeout>2000||getenv("WAYLAND_SOCKET")||(niri&&*niri)||(mango&&*mango)||!runtime_clean(r,&n)||input_edit_endpoint_path(r,s,e->address.sun_path,sizeof e->address.sun_path))return -1;
 e->end=g_get_monotonic_time()+(gint64)timeout*1000;
 e->runtime=runtime_open(r,n);if(!owned_directory(e->runtime,true))goto refuse;
 int hypr=openat(e->runtime,"hypr",O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK);if(!owned_directory(hypr,false)){if(hypr>=0)close(hypr);goto refuse;}
 e->instance=openat(hypr,s,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK);close(hypr);if(!owned_directory(e->instance,false))goto refuse;
 struct stat st;if(!socket_identity(e,&st))goto refuse;e->device=st.st_dev;e->inode=st.st_ino;
 e->lock=openat(e->runtime,"sangui-input-edit.lock",O_RDWR|O_CREAT|O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK,0600);
 if(e->lock<0||fstat(e->lock,&st)||!S_ISREG(st.st_mode)||st.st_uid!=geteuid()||st.st_nlink!=1||(st.st_mode&077)||flock(e->lock,LOCK_EX|LOCK_NB)||!remaining(e))goto refuse;
 return 0;
 refuse:endpoint_close(e);return -1;
}
static int endpoint_next(void*context){
 Endpoint*e=context;if(!e||!remaining(e)||!socket_same(e))return -1;
 int fd=socket(AF_UNIX,SOCK_STREAM|SOCK_CLOEXEC|SOCK_NONBLOCK,0);if(fd<0)return -1;
 if(connect(fd,(struct sockaddr*)&e->address,sizeof e->address)<0){
  if(errno!=EINPROGRESS)goto refuse;
  for(;;){int ms=remaining(e);if(!ms)goto refuse;struct pollfd p={.fd=fd,.events=POLLOUT};int ready=poll(&p,1,ms);if(ready<0&&errno==EINTR)continue;if(ready<=0||p.revents&(POLLERR|POLLNVAL|POLLHUP))goto refuse;int error=0;socklen_t size=sizeof error;if(getsockopt(fd,SOL_SOCKET,SO_ERROR,&error,&size)||size!=sizeof error||error)goto refuse;break;}
 }
 struct ucred peer;socklen_t size=sizeof peer;if(!remaining(e)||!socket_same(e)||getsockopt(fd,SOL_SOCKET,SO_PEERCRED,&peer,&size)||size!=sizeof peer||peer.uid!=geteuid()||peer.pid<=0)goto refuse;
 return fd;
 refuse:close(fd);return -1;
}
int input_edit_local_observe(int id,InputEditSeen*out,int timeout){if(!out)return EDIT_UNAVAILABLE;memset(out,0,sizeof *out);Endpoint e;if(endpoint_open(&e,timeout))return EDIT_UNAVAILABLE;int left=remaining(&e);int result=left?input_edit_wire_observe((InputEditWire){endpoint_next,&e},id,out,left):EDIT_UNAVAILABLE;endpoint_close(&e);return result;}
int input_edit_local_apply(const InputEditSeen*seen,int target,int timeout){if(!seen)return EDIT_UNAVAILABLE;Endpoint e;if(endpoint_open(&e,timeout))return EDIT_UNAVAILABLE;int left=remaining(&e);int result=left?input_edit_wire_apply((InputEditWire){endpoint_next,&e},seen,target,left):EDIT_UNAVAILABLE;endpoint_close(&e);return result;}
