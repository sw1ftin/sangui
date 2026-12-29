#define _GNU_SOURCE
#include "display_process.h"
#include "display_session_internal.h"
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <spawn.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
extern char **environ;
static bool before(int64_t deadline){int64_t n=display_session_now();return n>=0&&n<deadline;}
/* This token is generation identity, not authentication. The private socket
 * is established before spawning, and both endpoints require same UID. */
static bool private_channel(int fd){
 int type=0;socklen_t n=sizeof type;struct ucred cred;socklen_t c=sizeof cred;
 return fd>=0&&!getsockopt(fd,SOL_SOCKET,SO_TYPE,&type,&n)&&type==SOCK_SEQPACKET&&
     !getsockopt(fd,SOL_SOCKET,SO_PEERCRED,&cred,&c)&&cred.uid==geteuid();
}
static bool send_packet(int fd,const void*p,size_t n){return send(fd,p,n,MSG_DONTWAIT|MSG_NOSIGNAL)==(ssize_t)n;}
static int receive_packet(int fd,void*p,size_t n,int64_t deadline){
 for(;;){
   int64_t now=display_session_now();if(now<0||now>=deadline)return -1;
   struct pollfd f={.fd=fd,.events=POLLIN};int result=poll(&f,1,(int)(deadline-now));
   if(result<0&&errno==EINTR)continue;
   if(result<=0||f.revents&(POLLERR|POLLNVAL|POLLHUP))return -1;
   return recv(fd,p,n,MSG_DONTWAIT|MSG_TRUNC)==(ssize_t)n?0:-1;
 }
}
static int reject_event(int fd,uint64_t token){
 DisplayGuardEvent e={.token=token,.version=DISPLAY_GUARD_WIRE_VERSION,.status=DISPLAY_GUARD_REJECTED};
 send_packet(fd,&e,sizeof e);return DISPLAY_GUARD_REJECTED;
}
int display_process_serve(int fd,uint64_t token,const DisplayGuardBackend*b,int edit_ms,int confirm_ms){
 if(!private_channel(fd)||!token||!b||!b->read||edit_ms<50||edit_ms>120000)return DISPLAY_GUARD_REJECTED;
 DisplayProcessSnapshot packet={.version=DISPLAY_PROCESS_VERSION,.token=token};
 int64_t now=display_session_now();if(now<0)return DISPLAY_GUARD_REJECTED;
 if(b->read(b->context,&packet.snapshot,now+600)||!display_guard_can_edit(&packet.snapshot)){
   memset(&packet.snapshot,0,sizeof packet.snapshot);send_packet(fd,&packet,sizeof packet);return DISPLAY_GUARD_REJECTED;
 }
 packet.status=1;
 if(!send_packet(fd,&packet,sizeof packet))return DISPLAY_GUARD_REJECTED;
 DisplayProcessRequest req={0};now=display_session_now();
 if(now<0||receive_packet(fd,&req,sizeof req,now+edit_ms)||req.version!=DISPLAY_PROCESS_VERSION||req.action!=1||req.token!=token||!req.head_token||
    !memchr(req.edit.connector,0,sizeof req.edit.connector))return reject_event(fd,token);
 bool match=false;
 for(int i=0;i<packet.snapshot.count;i++)if(packet.snapshot.heads[i].token==req.head_token&&!strcmp(packet.snapshot.heads[i].name,req.edit.connector))match=true;
 if(!match)return reject_event(fd,token);
 return display_guardian_run(fd,&packet.snapshot,&req.edit,b,token,confirm_ms);
}
static int runtime_lock(void){
 const char*r=getenv("XDG_RUNTIME_DIR");if(!r||r[0]!='/')return -1;
 int dir=open(r,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);if(dir<0)return -1;
 struct stat st;if(fstat(dir,&st)||st.st_uid!=geteuid()||(st.st_mode&077)){close(dir);return -1;}
 int fd=openat(dir,"sangui-display-edit.lock",O_RDWR|O_CREAT|O_NOFOLLOW|O_CLOEXEC,0600);close(dir);
 if(fd<0)return -1;
 if(fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_uid!=geteuid()||st.st_nlink!=1||(st.st_mode&077)||flock(fd,LOCK_EX|LOCK_NB)){close(fd);return -1;}
 return fd;
}
int display_process_path(const char*runtime,const char*display,char*out,size_t cap){
 if(!runtime||runtime[0]!='/'||!display||!*display||!out||!cap)return -1;
 size_t n=strlen(runtime);while(n>1&&runtime[n-1]=='/')n--;
 if(n<=1||n>=sizeof(((struct sockaddr_un*)0)->sun_path))return -1;
 const char*name=display;
 if(display[0]=='/'){
   if(strncmp(display,runtime,n)||display[n]!='/')return -1;
   name=display+n+1;
 }
 if(!*name||!strcmp(name,".")||!strcmp(name,".."))return -1;
 for(const unsigned char*p=(const unsigned char*)name;*p;p++){
   unsigned char c=*p;
   if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.'))return -1;
 }
 int length=snprintf(out,cap,"%.*s/%s",(int)n,runtime,name);
 return length>=0&&(size_t)length<cap?0:-1;
}
struct wl_display*display_process_connect(const char*runtime,const char*display,int64_t deadline){
 struct sockaddr_un a={.sun_family=AF_UNIX};
 if(!before(deadline)||display_process_path(runtime,display,a.sun_path,sizeof a.sun_path))return NULL;
 int fd=socket(AF_UNIX,SOCK_STREAM|SOCK_CLOEXEC|SOCK_NONBLOCK,0);if(fd<0)return NULL;
 if(connect(fd,(struct sockaddr*)&a,sizeof a)<0){
   if(errno!=EINPROGRESS){close(fd);return NULL;}
   for(;;){
     int64_t now=display_session_now();if(now<0||now>=deadline){close(fd);return NULL;}
     struct pollfd p={.fd=fd,.events=POLLOUT};int64_t left=deadline-now;int ready=poll(&p,1,(int)(left>600?600:left));
     if(ready<0&&errno==EINTR)continue;
     int error=0;socklen_t len=sizeof error;
     if(ready<=0||p.revents&(POLLERR|POLLNVAL|POLLHUP)||getsockopt(fd,SOL_SOCKET,SO_ERROR,&error,&len)||error){close(fd);return NULL;}
     break;
   }
 }
 struct ucred peer;socklen_t size=sizeof peer;
 if(!before(deadline)||getsockopt(fd,SOL_SOCKET,SO_PEERCRED,&peer,&size)||size!=sizeof peer||peer.uid!=geteuid()){close(fd);return NULL;}
 /* libwayland takes ownership even on failure. */
 return wl_display_connect_to_fd(fd);
}
int display_process_child(int fd){
 if(fd!=DISPLAY_PROCESS_FD||!private_channel(fd)||getenv("WAYLAND_SOCKET"))return 2;
 int lock=runtime_lock();if(lock<0)return 2;
 int64_t now=display_session_now();if(now<0){close(lock);return 2;}
 int64_t deadline=now+600;
 struct wl_display*d=display_process_connect(getenv("XDG_RUNTIME_DIR"),getenv("WAYLAND_DISPLAY"),deadline);if(!d){close(lock);return 2;}
 DisplayProtocolBackend*p=display_protocol_backend_open(d,deadline);
 if(!p){wl_display_disconnect(d);close(lock);return 2;}
 DisplayGuardBackend b=display_protocol_backend_api(p);uint64_t token=((uint64_t)now<<24)^(uint64_t)getpid();if(!token)token=1;
 display_process_serve(fd,token,&b,120000,15000);
 display_protocol_backend_close(p);wl_display_disconnect(d);close(lock);close(fd);return 0;
}
static void reap(DisplayProcess*p){
 if(p->pid>0){int status;pid_t n=waitpid(p->pid,&status,WNOHANG);if(n==p->pid||(n<0&&errno==ECHILD))p->pid=0;}
}
bool display_process_pending(DisplayProcess*p){if(!p)return false;reap(p);return p->fd>=0||p->pid>0;}
void display_process_init(DisplayProcess*p){if(p)*p=(DisplayProcess){.fd=-1};}
void display_process_close(DisplayProcess*p){
 if(!p)return;if(p->fd>=0)close(p->fd);p->fd=-1;p->token=p->deadline=0;p->submitted=p->ready=false;reap(p);
}
int display_process_start(DisplayProcess*p,DisplaySnapshot*out){
 if(!p||!out||p->fd>=0)return -1;memset(out,0,sizeof *out);reap(p);
 if(p->pid>0||getenv("WAYLAND_SOCKET"))return -1;
 int f[2];if(socketpair(AF_UNIX,SOCK_SEQPACKET|SOCK_CLOEXEC,0,f))return -1;
 posix_spawn_file_actions_t actions;int rc=posix_spawn_file_actions_init(&actions);
 if(rc){close(f[0]);close(f[1]);return -1;}
 /* Duplicate only the private child endpoint. Close all other inherited
    descriptors, including any not already marked CLOEXEC. */
 rc=posix_spawn_file_actions_addclose(&actions,f[0]);
 if(!rc)rc=posix_spawn_file_actions_adddup2(&actions,f[1],DISPLAY_PROCESS_FD);
 if(!rc)rc=posix_spawn_file_actions_addclosefrom_np(&actions,DISPLAY_PROCESS_FD+1);
 char*argv[]={"sangui","--display-guardian-fd","3",NULL};
 posix_spawnattr_t attr;bool attr_ready=posix_spawnattr_init(&attr)==0;
 if(!attr_ready)rc=ENOMEM;
 if(!rc){sigset_t mask;sigemptyset(&mask);rc=posix_spawnattr_setsigmask(&attr,&mask);if(!rc)rc=posix_spawnattr_setflags(&attr,POSIX_SPAWN_SETSID|POSIX_SPAWN_SETSIGMASK);}
 pid_t pid=0;if(!rc)rc=posix_spawn(&pid,"/proc/self/exe",&actions,&attr,argv,environ);
 if(attr_ready)posix_spawnattr_destroy(&attr);posix_spawn_file_actions_destroy(&actions);close(f[1]);
 if(rc){close(f[0]);return -1;}
 p->pid=pid;p->fd=f[0];DisplayProcessSnapshot packet;int64_t now=display_session_now();
 if(now<0||receive_packet(p->fd,&packet,sizeof packet,now+1400)||packet.version!=DISPLAY_PROCESS_VERSION||packet.status!=1||!packet.token||!display_guard_can_edit(&packet.snapshot)){
    display_process_close(p);return -1;
 }
 p->token=packet.token;*out=packet.snapshot;return 0;
}
int display_process_submit(DisplayProcess*p,const DisplaySnapshot*s,int head,int mode,int scale,int transform,int x,int y){
 if(!p||p->fd<0||!p->token||p->submitted||!s||head<0||head>=s->count)return -1;
 const DisplayHead*h=&s->heads[head];if(!h->enabled||!h->token||mode<0||mode>=h->mode_count)return -1;
 DisplayMode m=h->modes[mode];DisplayProcessRequest r={.version=DISPLAY_PROCESS_VERSION,.action=1,.token=p->token,.head_token=h->token,
    .edit={.width=m.width,.height=m.height,.mhz=m.mhz,.scale=scale,.transform=transform,.x=x,.y=y}};
 snprintf(r.edit.connector,sizeof r.edit.connector,"%s",h->name);
 DisplaySnapshot desired;if(display_guard_plan(s,&r.edit,&desired)||display_guard_same(s,&desired))return -1;
 if(!send_packet(p->fd,&r,sizeof r))return -1;p->submitted=true;return 0;
}
int display_process_event(DisplayProcess*p){
 if(!p||p->fd<0)return 0;DisplayGuardEvent e;
 ssize_t n=recv(p->fd,&e,sizeof e,MSG_DONTWAIT|MSG_TRUNC);
 if(n<0&&(errno==EAGAIN||errno==EINTR))return 0;
 if(n!=sizeof e||e.version!=DISPLAY_GUARD_WIRE_VERSION||e.token!=p->token){display_process_close(p);return DISPLAY_GUARD_UNKNOWN;}
 if(e.status==DISPLAY_GUARD_READY){
    if(!p->submitted||e.deadline_ms<=0){display_process_close(p);return DISPLAY_GUARD_UNKNOWN;}
    p->ready=true;p->deadline=(uint64_t)e.deadline_ms;return e.status;
 }
 if(e.status!=DISPLAY_GUARD_KEEP&&e.status!=DISPLAY_GUARD_RESTORED&&e.status!=DISPLAY_GUARD_UNCHANGED&&e.status!=DISPLAY_GUARD_REJECTED&&e.status!=DISPLAY_GUARD_UNKNOWN){display_process_close(p);return DISPLAY_GUARD_UNKNOWN;}
 int status=e.status;display_process_close(p);return status;
}
int display_process_decide(DisplayProcess*p,bool keep){
 if(!p||p->fd<0||!p->submitted||!p->ready)return -1;
 DisplayGuardCommand c={.token=p->token,.version=DISPLAY_GUARD_WIRE_VERSION,.action=keep&&before((int64_t)p->deadline)?DISPLAY_GUARD_KEEP:DISPLAY_GUARD_REVERT};
 if(!send_packet(p->fd,&c,sizeof c))return -1;p->ready=false;return 0;
}
