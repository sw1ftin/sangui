#define _GNU_SOURCE
#include "../native/input_edit_wire.h"
#include "../native/input_snapshot.h"
#include <assert.h>
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include <glib.h>

typedef struct {const char*request,*reply;int delay_ms;int fd;} Item;
typedef struct {Item item[8];pthread_t thread[8];pid_t child[8];int fd[8];size_t count,next;} Fixture;
static void*serve(void*opaque){
 Item*i=opaque;char b[256];size_t at=0;
 for(;;){ssize_t n=recv(i->fd,b+at,sizeof b-at,0);if(n<0&&errno==EINTR)continue;assert(n>=0);if(!n)break;at+=(size_t)n;assert(at<sizeof b);}
 if(!i->request){assert(at==0);close(i->fd);return NULL;}
 assert(at==strlen(i->request)&&!memcmp(b,i->request,at));
 if(i->delay_ms)g_usleep((gulong)i->delay_ms*1000);
 if(i->reply)(void)send(i->fd,i->reply,strlen(i->reply),MSG_NOSIGNAL);
 close(i->fd);return NULL;
}
static int next(void*opaque){Fixture*f=opaque;if(f->next>=f->count)return -1;size_t i=f->next++;int fd=f->fd[i];f->fd[i]=-1;if(!f->child[i])assert(!pthread_create(&f->thread[i],NULL,serve,&f->item[i]));return fd;}
static void prep(Fixture*f,const Item*items,size_t count){memset(f,0,sizeof *f);f->count=count;for(size_t i=0;i<count;i++){int fd[2];assert(!socketpair(AF_UNIX,SOCK_STREAM|SOCK_CLOEXEC,0,fd));f->item[i]=items[i];f->item[i].fd=fd[1];f->fd[i]=fd[0];}}
static void finish(Fixture*f,size_t count){assert(f->next==count);for(size_t i=0;i<f->count;i++){if(f->child[i]){int status;if(i>=f->next)close(f->fd[i]);assert(waitpid(f->child[i],&status,0)==f->child[i]&&WIFEXITED(status)&&WEXITSTATUS(status)==0);}else if(i<f->next)assert(!pthread_join(f->thread[i],NULL));else{close(f->fd[i]);close(f->item[i].fd);}}}
/* The replacement socket is created by a different process, not merely a
 * fabricated PID. The fixture transports its client fd over a control pair. */
static void replace_peer(Fixture*f,size_t index){
 close(f->fd[index]);close(f->item[index].fd);f->fd[index]=f->item[index].fd=-1;
 int control[2];assert(!socketpair(AF_UNIX,SOCK_STREAM|SOCK_CLOEXEC,0,control));
 pid_t child=fork();assert(child>=0);
 if(!child){
  close(control[0]);for(size_t i=0;i<f->count;i++)if(i!=index){close(f->fd[i]);close(f->item[i].fd);}
  int fd[2];assert(!socketpair(AF_UNIX,SOCK_STREAM|SOCK_CLOEXEC,0,fd));
  char flag='x',ancillary[CMSG_SPACE(sizeof(int))]={0};struct iovec iov={&flag,1};
  struct msghdr m={.msg_iov=&iov,.msg_iovlen=1,.msg_control=ancillary,.msg_controllen=sizeof ancillary};
  struct cmsghdr*c=CMSG_FIRSTHDR(&m);c->cmsg_level=SOL_SOCKET;c->cmsg_type=SCM_RIGHTS;c->cmsg_len=CMSG_LEN(sizeof(int));memcpy(CMSG_DATA(c),&fd[0],sizeof(int));
  assert(sendmsg(control[1],&m,MSG_NOSIGNAL)==1);close(fd[0]);close(control[1]);
  Item item={NULL,NULL,0,fd[1]};serve(&item);_exit(0);
 }
 close(control[1]);char flag,ancillary[CMSG_SPACE(sizeof(int))]={0};struct iovec iov={&flag,1};
 struct msghdr m={.msg_iov=&iov,.msg_iovlen=1,.msg_control=ancillary,.msg_controllen=sizeof ancillary};
 assert(recvmsg(control[0],&m,MSG_CMSG_CLOEXEC)==1);close(control[0]);
 struct cmsghdr*c=CMSG_FIRSTHDR(&m);assert(c&&c->cmsg_level==SOL_SOCKET&&c->cmsg_type==SCM_RIGHTS&&c->cmsg_len==CMSG_LEN(sizeof(int)));
 memcpy(&f->fd[index],CMSG_DATA(c),sizeof(int));f->child[index]=child;
}
static InputEditWire wire(Fixture*f){return (InputEditWire){next,f};}
#define STATUS {"j/status","{\"configProvider\":\"lua\",\"backend\":\"wayland\"}",0,0}
#define OLD {"j/getoption input.sensitivity","{\"option\":\"input.sensitivity\",\"float\":0.20,\"set\":true}",0,0}
#define NEW {"j/getoption input.sensitivity","{\"option\":\"input.sensitivity\",\"float\":0.30,\"set\":true}",0,0}
#define WRITE_ACK {"/eval hl.config({[\"input.sensitivity\"]=0.30})","ok",0,0}
static InputEditSeen observed(void){Fixture f;const Item items[]={STATUS,OLD};prep(&f,items,2);InputEditSeen seen;assert(input_edit_wire_observe(wire(&f),INPUT_SENSITIVITY,&seen,500)==EDIT_READY);finish(&f,2);assert(seen.units==20&&seen.peer.pid==getpid()&&seen.peer.started>0);return seen;}
static void malformed(void){
 InputEditSeen seen;Fixture f;
 const char*bad_status[]={"{\"configProvider\":\"error\",\"configProvider\":\"lua\",\"backend\":\"wayland\"}","{\"configProvider\":\"lua\",\"backend\":\"error\"}","{\"configProvider\":\"lua\"}","{\"configProvider\":\"lua\",\"backend\":\"drm\"} trailing"};
 for(size_t i=0;i<sizeof bad_status/sizeof *bad_status;i++){const Item items[]={{"j/status",bad_status[i],0,0}};prep(&f,items,1);assert(input_edit_wire_observe(wire(&f),INPUT_SENSITIVITY,&seen,500)==EDIT_UNAVAILABLE);finish(&f,1);}
 const char*bad_value[]={"{\"option\":\"input.sensitivity\",\"float\":0.201,\"set\":true}","{\"option\":\"input:sensitivity\",\"float\":0.20,\"set\":true}","{\"option\":\"input.sensitivity\",\"float\":0.5,\"float\":0.20,\"set\":true}","{\"option\":\"input.sensitivity\",\"float\":0.20}","{\"option\":\"input.sensitivity\",\"float\":2,\"set\":true}"};
 for(size_t i=0;i<sizeof bad_value/sizeof *bad_value;i++){const Item items[]={STATUS,{"j/getoption input.sensitivity",bad_value[i],0,0}};prep(&f,items,2);assert(input_edit_wire_observe(wire(&f),INPUT_SENSITIVITY,&seen,500)==EDIT_UNAVAILABLE);finish(&f,2);}
}
static void typed(int id,int old,int target,const char*query,const char*before,const char*write,const char*after){
 Fixture f;InputEditSeen seen;
 const Item first[]={STATUS,{query,before,0,0}};prep(&f,first,2);assert(input_edit_wire_observe(wire(&f),id,&seen,500)==EDIT_READY&&seen.units==old);finish(&f,2);
 const Item change[]={STATUS,{query,before,0,0},{write,"ok\n",0,0},STATUS,{query,after,0,0}};prep(&f,change,5);assert(input_edit_wire_apply(wire(&f),&seen,target,500)==EDIT_OBSERVED);finish(&f,5);
}
int main(void){
 InputEditSeen seen=observed();Fixture f;malformed();
 typed(INPUT_ACCEL,0,1,"j/getoption input.accel_profile","{\"option\":\"input.accel_profile\",\"str\":\"flat\",\"set\":true}","/eval hl.config({[\"input.accel_profile\"]=\"adaptive\"})","{\"option\":\"input.accel_profile\",\"str\":\"adaptive\",\"set\":true}");
 typed(INPUT_TAP,0,1,"j/getoption input.touchpad.tap_to_click","{\"option\":\"input.touchpad.tap_to_click\",\"bool\":false,\"set\":false}","/eval hl.config({[\"input.touchpad.tap_to_click\"]=true})","{\"option\":\"input.touchpad.tap_to_click\",\"bool\":true,\"set\":true}");
 typed(INPUT_REPEAT_DELAY,500,700,"j/getoption input.repeat_delay","{\"option\":\"input.repeat_delay\",\"int\":500,\"set\":true}","/eval hl.config({[\"input.repeat_delay\"]=700})","{\"option\":\"input.repeat_delay\",\"int\":700,\"set\":true}");
 const Item good[]={STATUS,OLD,WRITE_ACK,STATUS,NEW};prep(&f,good,5);assert(input_edit_wire_apply(wire(&f),&seen,30,500)==EDIT_OBSERVED);finish(&f,5);
 const Item peer_changed[]={STATUS,OLD,{NULL,NULL,0,0}};prep(&f,peer_changed,3);replace_peer(&f,2);assert(input_edit_wire_apply(wire(&f),&seen,30,500)==EDIT_UNKNOWN);finish(&f,3);
 const Item stale[]={STATUS,NEW};prep(&f,stale,2);assert(input_edit_wire_apply(wire(&f),&seen,30,500)==EDIT_STALE);finish(&f,2);
 const Item unsupported[]={{"j/status","{\"configProvider\":\"error\",\"backend\":\"wayland\"}",0,0}};prep(&f,unsupported,1);assert(input_edit_wire_apply(wire(&f),&seen,30,500)==EDIT_UNAVAILABLE);finish(&f,1);
 const Item late[]={STATUS,OLD,{"/eval hl.config({[\"input.sensitivity\"]=0.30})","ok",350,0},STATUS,NEW};prep(&f,late,5);gint64 start=g_get_monotonic_time();assert(input_edit_wire_apply(wire(&f),&seen,30,60)==EDIT_UNKNOWN);assert(g_get_monotonic_time()-start<250000);finish(&f,3);
 const Item slow_pre[]={{"j/status","{\"configProvider\":\"lua\",\"backend\":\"drm\"}",350,0},OLD,WRITE_ACK};prep(&f,slow_pre,3);start=g_get_monotonic_time();assert(input_edit_wire_apply(wire(&f),&seen,30,60)==EDIT_UNAVAILABLE);assert(g_get_monotonic_time()-start<250000);finish(&f,1);
 const Item slow_after[]={STATUS,OLD,WRITE_ACK,{"j/status",NULL,350,0},NEW};prep(&f,slow_after,5);start=g_get_monotonic_time();assert(input_edit_wire_apply(wire(&f),&seen,30,60)==EDIT_UNKNOWN);assert(g_get_monotonic_time()-start<250000);finish(&f,4);
 const Item noop[]={STATUS,OLD};prep(&f,noop,2);assert(input_edit_wire_apply(wire(&f),&seen,20,500)==EDIT_NO_CHANGE);finish(&f,2);
 const Item disagree[]={STATUS,OLD,WRITE_ACK,STATUS,OLD};prep(&f,disagree,5);assert(input_edit_wire_apply(wire(&f),&seen,30,500)==EDIT_UNKNOWN);finish(&f,5);
 const Item unacked[]={STATUS,OLD,{"/eval hl.config({[\"input.sensitivity\"]=0.30})","error",0,0},STATUS,NEW};prep(&f,unacked,5);assert(input_edit_wire_apply(wire(&f),&seen,30,500)==EDIT_UNKNOWN);finish(&f,5);
 InputEditSeen foreign=seen;foreign.peer.started++;const Item wrong_peer[]={{NULL,NULL,0,0}};prep(&f,wrong_peer,1);assert(input_edit_wire_apply(wire(&f),&foreign,30,500)==EDIT_STALE);finish(&f,1);
 prep(&f,good,5);assert(input_edit_wire_apply(wire(&f),&seen,101,500)==EDIT_UNAVAILABLE);finish(&f,0);
 puts("input edit wire: private socket typed preflight, exact write/readback and late ACK passed");return 0;
}
