#define _GNU_SOURCE
#include "../native/display_process.h"
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
typedef struct {DisplaySnapshot s;int applied;} Fake;
static Fake fake(void){
 Fake f={.s={.version=4,.serial=7,.count=1}};
 DisplayHead*h=&f.s.heads[0];strcpy(h->name,"eDP-1");h->token=99;h->enabled=true;h->scale=256;h->current=0;h->adaptive_known=true;h->mode_count=2;
 h->modes[0]=(DisplayMode){1920,1080,60000,false};h->modes[1]=(DisplayMode){1920,1080,120000,true};return f;
}
static int read_fake(void*p,DisplaySnapshot*s,int64_t deadline){(void)deadline;*s=((Fake*)p)->s;return 0;}
static int test_fake(void*p,const DisplaySnapshot*s,int64_t deadline){(void)p;(void)s;(void)deadline;return 0;}
static int apply_fake(void*p,const DisplaySnapshot*s,int64_t deadline){(void)deadline;Fake*f=p;f->s=*s;f->applied++;return 0;}
static int serve(void){
 /* Actual self-exec fixture: inherited arbitrary fd must have been closed. */
 assert(fcntl(90,F_GETFD)==-1&&errno==EBADF);assert(getsid(0)==getpid());
 Fake f=fake();DisplayGuardBackend b={&f,read_fake,test_fake,apply_fake};
 int result=display_process_serve(DISPLAY_PROCESS_FD,77,&b,500,300);
 if(result==DISPLAY_GUARD_KEEP)assert(f.applied==1);
 else if(result==DISPLAY_GUARD_RESTORED)assert(f.applied==2&&f.s.heads[0].current==0);
 else if(result==DISPLAY_GUARD_REJECTED)assert(!f.applied);
 return 0;
}
static int wait_event(DisplayProcess*p){
 for(int i=0;i<200;i++){int e=display_process_event(p);if(e)return e;struct timespec t={.tv_nsec=10000000};nanosleep(&t,NULL);}return 0;
}
static void reap_test(DisplayProcess*p){
 for(int i=0;i<200&&p->pid>0;i++){display_process_close(p);struct timespec t={.tv_nsec=10000000};nanosleep(&t,NULL);}
 assert(!p->pid);
}
int main(int argc,char**argv){
 if(argc==3&&!strcmp(argv[1],"--display-guardian-fd")&&!strcmp(argv[2],"3"))return serve();
 unsetenv("WAYLAND_SOCKET");int extra=open("/dev/null",O_RDONLY);assert(extra>=0);assert(dup2(extra,90)==90);close(extra);
 DisplayProcess p;display_process_init(&p);DisplaySnapshot s;
 assert(!display_process_start(&p,&s)&&s.count==1&&s.heads[0].token==99);
 assert(display_process_start(&p,&s)<0&&p.fd>=0); /* cannot replace active session */
 assert(!display_process_submit(&p,&s,0,1,320,0,0,0));assert(display_process_submit(&p,&s,0,0,256,0,0,0)<0);
 assert(wait_event(&p)==DISPLAY_GUARD_READY);assert(!display_process_decide(&p,true));assert(wait_event(&p)==DISPLAY_GUARD_KEEP);reap_test(&p);
 assert(!display_process_start(&p,&s));assert(!display_process_submit(&p,&s,0,1,320,0,0,0));assert(wait_event(&p)==DISPLAY_GUARD_READY);assert(!display_process_decide(&p,false));assert(wait_event(&p)==DISPLAY_GUARD_RESTORED);reap_test(&p);
 assert(!display_process_start(&p,&s));DisplayProcessRequest bad={.version=DISPLAY_PROCESS_VERSION,.action=1,.token=p.token,.head_token=123,.edit={.width=1920,.height=1080,.mhz=120000,.scale=320}};strcpy(bad.edit.connector,"eDP-1");
 assert(send(p.fd,&bad,sizeof bad,0)==sizeof bad);assert(wait_event(&p)==DISPLAY_GUARD_REJECTED);reap_test(&p);
 assert(!display_process_start(&p,&s));display_process_close(&p);reap_test(&p);close(90);
 puts("display process: real self-exec private handshake, inherited-fd isolation, exact head token, explicit Apply/Keep/Revert and edit cancellation passed (mock backend only)");
}
