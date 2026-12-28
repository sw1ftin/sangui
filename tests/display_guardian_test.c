#define _GNU_SOURCE
#include "../native/display_guardian.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include <poll.h>
#include <time.h>

typedef struct {DisplaySnapshot current;int reads,tests,applies,scenario;} Fake;
static DisplaySnapshot baseline(void){
 DisplaySnapshot s={.version=4,.serial=9,.count=2};
 DisplayHead*h=&s.heads[0];strcpy(h->name,"eDP-1");strcpy(h->serial,"fixture-a");h->token=1;h->enabled=true;h->x=0;h->y=0;h->scale=256;h->current=0;h->adaptive_known=true;h->mode_count=2;
 h->modes[0]=(DisplayMode){1920,1080,60000,false};h->modes[1]=(DisplayMode){1920,1080,120000,true};
 h=&s.heads[1];strcpy(h->name,"DP-2");strcpy(h->serial,"fixture-b");h->token=2;h->enabled=true;h->x=1920;h->y=0;h->scale=256;h->current=0;h->adaptive_known=true;h->mode_count=1;h->modes[0]=(DisplayMode){2560,1440,60000,true};
 return s;
}
static DisplayEdit edit(void){DisplayEdit e={.width=1920,.height=1080,.mhz=120000,.x=0,.y=0,.scale=320,.transform=0};strcpy(e.connector,"eDP-1");return e;}
static int64_t test_now(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return (int64_t)t.tv_sec*1000+t.tv_nsec/1000000;}
static void to_deadline(int64_t deadline){while(test_now()<deadline){struct timespec t={.tv_nsec=1000000};nanosleep(&t,NULL);}}
static int read_fake(void*p,DisplaySnapshot*s,int64_t deadline){
 Fake*f=p;f->reads++;if(test_now()>=deadline)return -1;
 if((f->scenario==10&&f->reads==3)||(f->scenario==11&&f->reads==4)){to_deadline(deadline);return -1;}
 *s=f->current;return 0;
}
static int test_fake(void*p,const DisplaySnapshot*s,int64_t deadline){
 (void)s;Fake*f=p;f->tests++;if(test_now()>=deadline)return -1;
 if(f->scenario==12&&f->tests==2)f->current.heads[1].token=91; /* hotplug during restore test */
 return f->scenario==1?-1:0;
}
static int apply_fake(void*p,const DisplaySnapshot*s,int64_t deadline){
 Fake*f=p;assert(test_now()<deadline);f->applies++;
 if(f->scenario==2)return 0; /* compositor acknowledges but no state change */
 if(f->scenario==3&&f->applies==2)return -1; /* revert cannot apply */
 f->current=*s;f->current.serial++;
 if(f->scenario==4&&f->applies==1)f->current.heads[0].x=-100; /* unexpected state, must revert */
 if(f->scenario==5&&f->applies==1){strcpy(f->current.heads[1].serial,"different-hardware");}
 if(f->scenario==7&&f->applies==1)for(int i=0;i<f->current.count;i++){f->current.heads[i].enabled=false;f->current.heads[i].current=-1;}
 if(f->scenario==8&&f->applies==1)f->current.heads[1].token=9;
 if(f->scenario==9&&f->applies==1){to_deadline(deadline);return -1;}
 return 0;
}
static int read_event(int fd){struct pollfd p={.fd=fd,.events=POLLIN};assert(poll(&p,1,4000)>0);DisplayGuardEvent e;assert(recv(fd,&e,sizeof e,MSG_TRUNC)==sizeof e);assert(e.version==DISPLAY_GUARD_WIRE_VERSION&&e.token==42);assert((e.deadline_ms>0)==(e.status==DISPLAY_GUARD_READY));return e.status;}
static void run(int scenario,int command,int first,int expected,int apply_count){
 DisplaySnapshot original=baseline();DisplayEdit e=edit();Fake*f=mmap(NULL,sizeof *f,PROT_READ|PROT_WRITE,MAP_SHARED|MAP_ANONYMOUS,-1,0);assert(f!=MAP_FAILED);
 memset(f,0,sizeof *f);f->current=original;f->scenario=scenario;
 if(scenario==6)f->current.heads[1].x=2400;
 int64_t start=test_now();int s[2];assert(!socketpair(AF_UNIX,SOCK_SEQPACKET,0,s));pid_t child=fork();assert(child>=0);
 if(!child){close(s[0]);DisplayGuardBackend b={f,read_fake,test_fake,apply_fake};int result=display_guardian_run(s[1],&original,&e,&b,42,150);close(s[1]);_exit(result==expected?0:1);}
 close(s[1]);assert(read_event(s[0])==first);
 if(first==DISPLAY_GUARD_READY){
    if(command==0){close(s[0]);s[0]=-1;}
    else if(command>0){DisplayGuardCommand c={.token=command==999?43:42,.version=DISPLAY_GUARD_WIRE_VERSION,.action=command==999?DISPLAY_GUARD_KEEP:command};assert(send(s[0],&c,sizeof c,0)==sizeof c);}
    if(s[0]>=0)assert(read_event(s[0])==expected);
 }
 if(s[0]>=0)close(s[0]);int status;assert(waitpid(child,&status,0)==child&&WIFEXITED(status)&&WEXITSTATUS(status)==0);
 assert(test_now()-start<1800);assert(f->applies==apply_count);
 if(expected==DISPLAY_GUARD_RESTORED||expected==DISPLAY_GUARD_UNCHANGED)assert(display_guard_same(&f->current,&original));
 if(expected==DISPLAY_GUARD_KEEP){DisplaySnapshot desired;assert(!display_guard_plan(&original,&e,&desired));assert(display_guard_same(&f->current,&desired));}
 munmap(f,sizeof *f);
}
int main(void){
 DisplaySnapshot original=baseline(),desired;DisplayEdit e=edit();
 assert(!display_guard_plan(&original,&e,&desired));assert(desired.heads[0].current==1&&desired.heads[0].scale==320&&desired.heads[1].current==0&&desired.heads[1].adaptive_known);
 e.x=1910;assert(display_guard_plan(&original,&e,&desired));e=edit();e.mhz=99999;assert(display_guard_plan(&original,&e,&desired));
 e=edit();original.heads[0].adaptive_known=false;assert(display_guard_plan(&original,&e,&desired));original=baseline();original.heads[0].modes[1]=original.heads[0].modes[0];assert(display_guard_plan(&original,&e,&desired));
 run(0,DISPLAY_GUARD_KEEP,DISPLAY_GUARD_READY,DISPLAY_GUARD_KEEP,1);
 run(0,DISPLAY_GUARD_REVERT,DISPLAY_GUARD_READY,DISPLAY_GUARD_RESTORED,2);
 run(0,999,DISPLAY_GUARD_READY,DISPLAY_GUARD_RESTORED,2); /* stale generation cannot Keep */
 run(0,-1,DISPLAY_GUARD_READY,DISPLAY_GUARD_RESTORED,2);
 run(0,0,DISPLAY_GUARD_READY,DISPLAY_GUARD_RESTORED,2); /* UI connection gone */
 run(1,-1,DISPLAY_GUARD_REJECTED,DISPLAY_GUARD_REJECTED,0);
 run(2,-1,DISPLAY_GUARD_UNCHANGED,DISPLAY_GUARD_UNCHANGED,1);
 run(3,-1,DISPLAY_GUARD_READY,DISPLAY_GUARD_UNKNOWN,2);
 run(4,-1,DISPLAY_GUARD_RESTORED,DISPLAY_GUARD_RESTORED,2);
 run(5,-1,DISPLAY_GUARD_UNKNOWN,DISPLAY_GUARD_UNKNOWN,1);
 run(6,-1,DISPLAY_GUARD_REJECTED,DISPLAY_GUARD_REJECTED,0);
 run(7,-1,DISPLAY_GUARD_RESTORED,DISPLAY_GUARD_RESTORED,2);
 run(8,-1,DISPLAY_GUARD_UNKNOWN,DISPLAY_GUARD_UNKNOWN,1);
 run(9,-1,DISPLAY_GUARD_RESTORED,DISPLAY_GUARD_RESTORED,2);
 run(10,-1,DISPLAY_GUARD_RESTORED,DISPLAY_GUARD_RESTORED,2);
 run(11,DISPLAY_GUARD_KEEP,DISPLAY_GUARD_READY,DISPLAY_GUARD_RESTORED,2);
 run(12,-1,DISPLAY_GUARD_READY,DISPLAY_GUARD_UNKNOWN,1);
 puts("display guardian: exact plan, test rejection, observed keep, independent timeout/EOF/revert, no-op, failed restore and topology change passed (mock-only)");
}
