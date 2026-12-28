#define _POSIX_C_SOURCE 200809L
#include "display_guardian.h"
#include <errno.h>
#include <poll.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>

static int64_t now_ms(void){struct timespec t;if(clock_gettime(CLOCK_MONOTONIC,&t))return -1;return (int64_t)t.tv_sec*1000+t.tv_nsec/1000000;}
static bool on_time(int64_t deadline){int64_t now=now_ms();return now>=0&&now<deadline;}
static bool valid_text(const char*s,size_t n){return memchr(s,0,n)!=NULL;}
static bool mode_key(DisplayMode a,DisplayMode b){return a.width==b.width&&a.height==b.height&&a.mhz==b.mhz;}
static int find_head(const DisplaySnapshot*s,const char*name){for(int i=0;i<s->count;i++)if(!strcmp(s->heads[i].name,name))return i;return -1;}
static int find_mode(const DisplayHead*h,DisplayMode m){for(int i=0;i<h->mode_count;i++)if(mode_key(h->modes[i],m))return i;return -1;}
static bool snapshot_valid(const DisplaySnapshot*s){
 if(!s||s->version!=4||s->count<1||s->count>DISPLAY_HEAD_LIMIT)return false;
 for(int i=0;i<s->count;i++){
   const DisplayHead*h=&s->heads[i];
   if(!h->token||!valid_text(h->name,sizeof h->name)||!*h->name||!valid_text(h->make,sizeof h->make)||!valid_text(h->model,sizeof h->model)||!valid_text(h->serial,sizeof h->serial))return false;
   for(int j=0;j<i;j++)if(h->token==s->heads[j].token||!strcmp(h->name,s->heads[j].name))return false;
   if(h->mode_count<0||h->mode_count>DISPLAY_MODE_LIMIT)return false;
   for(int m=0;m<h->mode_count;m++){
     DisplayMode v=h->modes[m];
     if(v.width<=0||v.height<=0||v.width>32768||v.height>32768||v.mhz<0)return false;
     for(int n=0;n<m;n++)if(mode_key(v,h->modes[n]))return false;
   }
   if(h->enabled){
     if(h->current<0||h->current>=h->mode_count||h->scale<=0||h->scale>4096||h->transform<0||h->transform>7||!h->adaptive_known||h->adaptive<0||h->adaptive>1)return false;
   }else if(h->current!=-1)return false;
 }
 return true;
}
bool display_guard_topology_same(const DisplaySnapshot*a,const DisplaySnapshot*b){
 if(!snapshot_valid(a)||!snapshot_valid(b)||a->count!=b->count)return false;
 for(int i=0;i<a->count;i++){
    const DisplayHead*h=&a->heads[i];int j=find_head(b,h->name);if(j<0)return false;
    const DisplayHead*k=&b->heads[j];
    if(h->token!=k->token||strcmp(h->make,k->make)||strcmp(h->model,k->model)||strcmp(h->serial,k->serial)||h->mode_count!=k->mode_count)return false;
    for(int m=0;m<h->mode_count;m++){int n=find_mode(k,h->modes[m]);if(n<0||h->modes[m].preferred!=k->modes[n].preferred)return false;}
 }
 return true;
}
bool display_guard_same(const DisplaySnapshot*a,const DisplaySnapshot*b){
 if(!display_guard_topology_same(a,b))return false;
 for(int i=0;i<a->count;i++){
    const DisplayHead*h=&a->heads[i],*k=&b->heads[find_head(b,h->name)];
    if(h->enabled!=k->enabled)return false;
    if(h->enabled&&(!mode_key(h->modes[h->current],k->modes[k->current])||h->x!=k->x||h->y!=k->y||h->scale!=k->scale||h->transform!=k->transform||h->adaptive!=k->adaptive))return false;
 }
 return true;
}
typedef struct {int64_t left,top,right,bottom;} Bounds;
static bool bounds(const DisplayHead*h,Bounds*b){
 DisplayMode v=h->modes[h->current];int w=(h->transform&1)?v.height:v.width,hgt=(h->transform&1)?v.width:v.height;
 /* conservative extent, including fractional edge pixels */
 int64_t lw=((int64_t)w*256+h->scale-1)/h->scale,lh=((int64_t)hgt*256+h->scale-1)/h->scale;
 *b=(Bounds){h->x,h->y,(int64_t)h->x+lw,(int64_t)h->y+lh};
 return lw>0&&lh>0&&b->right<=INT32_MAX&&b->bottom<=INT32_MAX;
}
static bool disjoint(const DisplaySnapshot*s){
 for(int i=0;i<s->count;i++)if(s->heads[i].enabled){
    Bounds a;if(!bounds(&s->heads[i],&a))return false;
    for(int j=0;j<i;j++)if(s->heads[j].enabled){
      Bounds b;if(!bounds(&s->heads[j],&b))return false;
      if(a.left<b.right&&b.left<a.right&&a.top<b.bottom&&b.top<a.bottom)return false;
    }
 }
 return true;
}
bool display_guard_can_edit(const DisplaySnapshot*s){
 if(!snapshot_valid(s)||!disjoint(s))return false;
 for(int i=0;i<s->count;i++)if(s->heads[i].enabled)return true;
 return false;
}
int display_guard_plan(const DisplaySnapshot*original,const DisplayEdit*e,DisplaySnapshot*out){
 if(!out)return -1;memset(out,0,sizeof *out);
 if(!snapshot_valid(original)||!disjoint(original)||!e||!valid_text(e->connector,sizeof e->connector)||e->scale<128||e->scale>1024||e->transform<0||e->transform>3||e->x< -32768||e->x>32768||e->y< -32768||e->y>32768)return -1;
 int i=find_head(original,e->connector);if(i<0||!original->heads[i].enabled)return -1;
 int m=find_mode(&original->heads[i],(DisplayMode){e->width,e->height,e->mhz,false});if(m<0)return -1;
 *out=*original;DisplayHead*h=&out->heads[i];h->current=m;h->x=e->x;h->y=e->y;h->scale=e->scale;h->transform=e->transform;
 if(!disjoint(out)){memset(out,0,sizeof *out);return -1;}return 0;
}
static bool send_event(int fd,uint64_t token,int status,int64_t deadline){DisplayGuardEvent e={.token=token,.deadline_ms=deadline,.version=DISPLAY_GUARD_WIRE_VERSION,.status=status};return send(fd,&e,sizeof e,MSG_DONTWAIT|MSG_NOSIGNAL)==sizeof e;}
static int finish(int fd,uint64_t token,int status){send_event(fd,token,status,0);return status;}
static bool awaiting_parent(int fd){struct pollfd p={.fd=fd,.events=POLLIN};return poll(&p,1,0)==0;}
static int await_decision(int fd,uint64_t token,int64_t deadline){
 for(;;){
   int64_t now=now_ms();if(now<0||now>=deadline)return DISPLAY_GUARD_REVERT;
   struct pollfd p={.fd=fd,.events=POLLIN};int result=poll(&p,1,(int)(deadline-now));
   if(result<0&&errno==EINTR)continue;
   if(result<=0||p.revents&(POLLERR|POLLNVAL|POLLHUP))return DISPLAY_GUARD_REVERT;
   DisplayGuardCommand c;
   if(recv(fd,&c,sizeof c,MSG_DONTWAIT|MSG_TRUNC)!=sizeof c||c.version!=DISPLAY_GUARD_WIRE_VERSION||c.token!=token)return DISPLAY_GUARD_REVERT;
   return c.action==DISPLAY_GUARD_KEEP?DISPLAY_GUARD_KEEP:DISPLAY_GUARD_REVERT;
 }
}
static int restore(int fd,uint64_t token,const DisplaySnapshot*original,const DisplayGuardBackend*b,bool changed){
 int64_t now=now_ms();if(now<0)return finish(fd,token,DISPLAY_GUARD_UNKNOWN);
 /* Restore deserves its own bounded I/O budget after the confirmation
    timeout. No unbounded retries or blind replay of stale topology. */
 int64_t deadline=now+3000;
 DisplaySnapshot actual,after;
 if(b->read(b->context,&actual,deadline)||!on_time(deadline))return finish(fd,token,DISPLAY_GUARD_UNKNOWN);
 if(display_guard_same(original,&actual))return finish(fd,token,changed?DISPLAY_GUARD_RESTORED:DISPLAY_GUARD_UNCHANGED);
 if(!display_guard_topology_same(original,&actual)||b->test(b->context,original,deadline)||!on_time(deadline)||b->read(b->context,&after,deadline)||!on_time(deadline)||!display_guard_same(&actual,&after))return finish(fd,token,DISPLAY_GUARD_UNKNOWN);
 now=now_ms();if(now<0||now>=deadline)return finish(fd,token,DISPLAY_GUARD_UNKNOWN);
 int applied=b->apply(b->context,original,deadline);
 (void)applied; /* Wire acknowledgement alone is not proof of restoration. */
 if(!on_time(deadline)||b->read(b->context,&after,deadline)||!on_time(deadline)||!display_guard_same(original,&after))return finish(fd,token,DISPLAY_GUARD_UNKNOWN);
 return finish(fd,token,DISPLAY_GUARD_RESTORED);
}
int display_guardian_run(int fd,const DisplaySnapshot*original,const DisplayEdit*edit,const DisplayGuardBackend*b,uint64_t token,int timeout_ms){
 int type=0;socklen_t type_size=sizeof type;
 if(fd<0||!token||getsockopt(fd,SOL_SOCKET,SO_TYPE,&type,&type_size)||type!=SOCK_SEQPACKET||!b||!b->read||!b->test||!b->apply||timeout_ms<50||timeout_ms>15000)return finish(fd,token,DISPLAY_GUARD_REJECTED);
 DisplaySnapshot desired,observed;
 if(display_guard_plan(original,edit,&desired))return finish(fd,token,DISPLAY_GUARD_REJECTED);
 int64_t now=now_ms();if(now<0)return finish(fd,token,DISPLAY_GUARD_REJECTED);
 int64_t preflight=now+3000;
 if(b->read(b->context,&observed,preflight)||!on_time(preflight)||!display_guard_same(original,&observed)||!awaiting_parent(fd))return finish(fd,token,DISPLAY_GUARD_REJECTED);
 if(display_guard_same(original,&desired))return finish(fd,token,DISPLAY_GUARD_UNCHANGED);
 if(b->test(b->context,&desired,preflight)||!on_time(preflight)||b->read(b->context,&observed,preflight)||!on_time(preflight)||!display_guard_same(original,&observed)||!awaiting_parent(fd))return finish(fd,token,DISPLAY_GUARD_REJECTED);
 now=now_ms();if(now<0||now>=preflight)return finish(fd,token,DISPLAY_GUARD_REJECTED);
 int64_t deadline=now+timeout_ms;
 /* The deadline is set before any mutation request. The independent
    guardian retains immutable original state even after UI death. */
 int applied=b->apply(b->context,&desired,deadline);
 bool read_ok=on_time(deadline)&&b->read(b->context,&observed,deadline)==0&&on_time(deadline);
 bool changed=read_ok&&!display_guard_same(original,&observed);
 if(applied||!read_ok||!display_guard_same(&desired,&observed)||now_ms()>=deadline)return restore(fd,token,original,b,changed);
 if(!send_event(fd,token,DISPLAY_GUARD_READY,deadline))return restore(fd,token,original,b,true);
 if(await_decision(fd,token,deadline)==DISPLAY_GUARD_KEEP){
    if(on_time(deadline)&&!b->read(b->context,&observed,deadline)&&display_guard_same(&desired,&observed)&&on_time(deadline))return finish(fd,token,DISPLAY_GUARD_KEEP);
 }
 return restore(fd,token,original,b,true);
}
