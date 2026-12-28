#define _GNU_SOURCE
#include "../native/display_protocol_backend.h"
#include "../native/wlr-output-management-unstable-v1-client-protocol.h"
#include <wayland-server.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include <poll.h>
#include <time.h>

/* The only compositor in this fixture is a child listening on an inherited
 * socketpair. These request tables match the pinned upstream protocol XML. */
#define WIRE_HEADS 3
typedef struct Fake Fake;
typedef struct {struct wl_resource *head,*modes[2];int current,x,y,scale,transform,adaptive;bool enabled;} Head;
typedef struct {int tests,applies,custom_requests,scenario,mode,scale,x;} Stats;
struct Fake {struct wl_display*d;struct wl_resource*manager;struct wl_client*client;struct wl_listener destroyed;Head heads[WIRE_HEADS];uint32_t serial;Stats*stats;};
typedef struct Config Config;
typedef struct {Config*c;struct wl_resource*child;int index,mode,x,y,scale,transform,adaptive,mask;bool enabled,configured;} Choice;
struct Config {Fake*f;struct wl_resource*resource;struct wl_event_source*delayed;uint32_t serial;Choice choice[WIRE_HEADS];};
static int64_t now_ms(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return (int64_t)t.tv_sec*1000+t.tv_nsec/1000000;}
static void post_state(Fake*f,int i){
 Head*h=&f->heads[i];wl_resource_post_event(h->head,4,h->enabled?1:0);
 if(h->enabled){wl_resource_post_event(h->head,5,h->modes[h->current]);wl_resource_post_event(h->head,6,h->x,h->y);
 wl_resource_post_event(h->head,7,h->transform);wl_resource_post_event(h->head,8,h->scale);wl_resource_post_event(h->head,13,(uint32_t)h->adaptive);}
}
static void head_create(Fake*f,int i){
 Head*h=&f->heads[i];h->head=wl_resource_create(f->client,&zwlr_output_head_v1_interface,4,0);assert(h->head);
 wl_resource_post_event(f->manager,0,h->head);wl_resource_post_event(h->head,0,i==2?"HDMI-A-1":i==1?"DP-2":"eDP-1");wl_resource_post_event(h->head,1,"Synthetic output");
 wl_resource_post_event(h->head,12,i==2?"fixture-c":i==1?"fixture-b":"fixture-a");
 for(int m=0;m<2;m++){
  h->modes[m]=wl_resource_create(f->client,&zwlr_output_mode_v1_interface,3,0);assert(h->modes[m]);
  wl_resource_post_event(h->head,3,h->modes[m]);wl_resource_post_event(h->modes[m],0,i?2560:1920,i?1440:1080);wl_resource_post_event(h->modes[m],1,m?120000:60000);
 }
 post_state(f,i);
}
static int head_index(Fake*f,struct wl_resource*r){for(int i=0;i<WIRE_HEADS;i++)if(f->heads[i].head==r)return i;return -1;}
static Choice*choice(struct wl_resource*r){return wl_resource_get_user_data(r);}
static void set_mode(struct wl_client*c,struct wl_resource*r,struct wl_resource*m){(void)c;Choice*q=choice(r);Head*h=&q->c->f->heads[q->index];q->mode=m==h->modes[0]?0:m==h->modes[1]?1:-1;q->mask|=1;}
static void set_custom(struct wl_client*c,struct wl_resource*r,int32_t w,int32_t h,int32_t hz){(void)c;(void)w;(void)h;(void)hz;choice(r)->c->f->stats->custom_requests++;}
static void set_pos(struct wl_client*c,struct wl_resource*r,int32_t x,int32_t y){(void)c;Choice*q=choice(r);q->x=x;q->y=y;q->mask|=2;}
static void set_transform(struct wl_client*c,struct wl_resource*r,int32_t t){(void)c;Choice*q=choice(r);q->transform=t;q->mask|=4;}
static void set_scale(struct wl_client*c,struct wl_resource*r,wl_fixed_t s){(void)c;Choice*q=choice(r);q->scale=s;q->mask|=8;}
static void set_adaptive(struct wl_client*c,struct wl_resource*r,uint32_t a){(void)c;Choice*q=choice(r);q->adaptive=a;q->mask|=16;}
static const void*head_methods[]={set_mode,set_custom,set_pos,set_transform,set_scale,set_adaptive};
static void child_free(struct wl_resource*r){Choice*q=wl_resource_get_user_data(r);if(q)q->child=NULL;}
static void config_enable(struct wl_client*c,struct wl_resource*r,uint32_t id,struct wl_resource*h){
 Config*f=wl_resource_get_user_data(r);int i=head_index(f->f,h);assert(i>=0&&!f->choice[i].configured);
 Choice*q=&f->choice[i];*q=(Choice){.c=f,.index=i,.mode=-1,.enabled=true,.configured=true};
 struct wl_resource*child=wl_resource_create(c,&zwlr_output_configuration_head_v1_interface,4,id);assert(child);
 q->child=child;wl_resource_set_implementation(child,head_methods,q,child_free);
}
static void config_disable(struct wl_client*c,struct wl_resource*r,struct wl_resource*h){(void)c;Config*f=wl_resource_get_user_data(r);int i=head_index(f->f,h);assert(i>=0&&!f->choice[i].configured);f->choice[i].configured=true;}
static bool valid(Config*c){if(c->serial!=c->f->serial)return false;for(int i=0;i<WIRE_HEADS;i++){Choice*q=&c->choice[i];if(!q->configured)return false;if(i==2){if(q->enabled||q->mask)return false;continue;}if(!q->enabled||q->mask!=31||q->mode<0||q->scale<128||q->scale>1024||q->transform<0||q->transform>3||q->adaptive!=c->f->heads[i].adaptive)return false;}return true;}
static void config_test(struct wl_client*c,struct wl_resource*r){
 (void)c;Config*q=wl_resource_get_user_data(r);Fake*f=q->f;assert(valid(q));f->stats->tests++;
 if(f->stats->scenario==1)return; /* no reply: deadline must stop client */
 if(f->stats->scenario==7){wl_resource_post_event(r,1);return;}
 if(f->stats->scenario==8){wl_resource_post_event(r,2);return;}
 wl_resource_post_event(r,0);
 if(f->stats->scenario==2)wl_resource_post_event(f->manager,1,++f->serial); /* test serial obsolete */
 if(f->stats->scenario==5&&f->stats->tests==2){wl_resource_post_event(f->heads[1].head,9);head_create(f,1);wl_resource_post_event(f->manager,1,++f->serial);}
}
static int delayed_ack(void*d){Config*q=d;wl_resource_post_event(q->resource,0);wl_event_source_remove(q->delayed);q->delayed=NULL;return 0;}
static void config_apply(struct wl_client*c,struct wl_resource*r){
 (void)c;Config*q=wl_resource_get_user_data(r);Fake*f=q->f;assert(valid(q));f->stats->applies++;
 if(f->stats->scenario!=3){
  for(int i=0;i<WIRE_HEADS;i++){Choice*v=&q->choice[i];Head*h=&f->heads[i];h->enabled=v->enabled;if(v->enabled){h->current=v->mode;h->x=v->x;h->y=v->y;h->scale=v->scale;h->transform=v->transform;h->adaptive=v->adaptive;}if(f->stats->scenario==10&&f->stats->applies==1)h->enabled=false;post_state(f,i);}
  f->stats->mode=f->heads[0].current;f->stats->scale=f->heads[0].scale;f->stats->x=f->heads[0].x;
  wl_resource_post_event(f->manager,1,++f->serial);
 }
 if(f->stats->scenario==6&&f->stats->applies==1){q->delayed=wl_event_loop_add_timer(wl_display_get_event_loop(f->d),delayed_ack,q);assert(q->delayed&&!wl_event_source_timer_update(q->delayed,250));return;}
 if(f->stats->scenario==9&&f->stats->applies==1)return; /* no terminal result, restoration must be unknown */
 wl_resource_post_event(r,0);
}
static void config_destroy(struct wl_client*c,struct wl_resource*r){(void)c;wl_resource_destroy(r);}
static const void*config_methods[]={config_enable,config_disable,config_apply,config_test,config_destroy};
static void config_free(struct wl_resource*r){Config*q=wl_resource_get_user_data(r);if(q){if(q->delayed)wl_event_source_remove(q->delayed);for(int i=0;i<WIRE_HEADS;i++)if(q->choice[i].child)wl_resource_destroy(q->choice[i].child);free(q);}}
static void create_config(struct wl_client*c,struct wl_resource*r,uint32_t id,uint32_t serial){
 Fake*f=wl_resource_get_user_data(r);Config*q=calloc(1,sizeof *q);assert(q);q->f=f;q->serial=serial;q->resource=wl_resource_create(c,&zwlr_output_configuration_v1_interface,4,id);assert(q->resource);
 wl_resource_set_implementation(q->resource,config_methods,q,config_free);
}
static void manager_stop(struct wl_client*c,struct wl_resource*r){(void)c;wl_resource_post_event(r,2);wl_resource_destroy(r);}
static const void*manager_methods[]={create_config,manager_stop};
static void bind_manager(struct wl_client*c,void*d,uint32_t version,uint32_t id){
 Fake*f=d;assert(version==4||version==3);f->manager=wl_resource_create(c,&zwlr_output_manager_v1_interface,version,id);assert(f->manager);
 wl_resource_set_implementation(f->manager,manager_methods,f,NULL);
 if(version<4){wl_resource_post_event(f->manager,1,f->serial);return;}
 for(int i=0;i<WIRE_HEADS;i++)head_create(f,i);wl_resource_post_event(f->manager,1,f->serial);
 if(f->stats->scenario==4)wl_resource_post_event(f->heads[0].head,6,999,999); /* partial revision without done */
}
static void client_destroyed(struct wl_listener*l,void*d){(void)d;Fake*f=wl_container_of(l,f,destroyed);wl_display_terminate(f->d);}
static void server(int fd,Stats*s){
 Fake f={.serial=7,.stats=s};f.d=wl_display_create();assert(f.d);f.client=wl_client_create(f.d,fd);assert(f.client);
 f.destroyed.notify=client_destroyed;wl_client_add_destroy_listener(f.client,&f.destroyed);
 f.heads[0]=(Head){.enabled=true,.scale=256,.adaptive=1};f.heads[1]=(Head){.enabled=true,.scale=256,.x=1920};f.heads[2]=(Head){.enabled=false,.scale=256};
 assert(wl_global_create(f.d,&zwlr_output_manager_v1_interface,s->scenario==11?3:4,&f,bind_manager));wl_display_run(f.d);wl_display_destroy(f.d);_exit(0);
}
static void run(int scenario){
 Stats*s=mmap(NULL,sizeof *s,PROT_READ|PROT_WRITE,MAP_SHARED|MAP_ANONYMOUS,-1,0);assert(s!=MAP_FAILED);memset(s,0,sizeof *s);s->scenario=scenario;s->scale=256;
 int f[2];assert(!socketpair(AF_UNIX,SOCK_STREAM,0,f));pid_t child=fork();assert(child>=0);
 if(!child){close(f[0]);server(f[1],s);}
 close(f[1]);struct wl_display*d=wl_display_connect_to_fd(f[0]);assert(d);
 DisplayProtocolBackend*w=display_protocol_backend_open(d,now_ms()+600);assert(w);DisplayGuardBackend b=display_protocol_backend_api(w);
 DisplaySnapshot original,desired,observed;assert(!b.read(b.context,&original,now_ms()+500));assert(original.count==WIRE_HEADS&&!original.heads[2].enabled&&original.version==4&&original.heads[0].token&&original.heads[1].token&&original.heads[0].token!=original.heads[1].token);
 DisplayEdit e={.width=1920,.height=1080,.mhz=120000,.scale=320};strcpy(e.connector,"eDP-1");assert(!display_guard_plan(&original,&e,&desired));
 int64_t t=now_ms();int tested=b.test(b.context,&desired,t+100);
 if(scenario==1||scenario==7||scenario==8){assert(tested<0&&now_ms()-t<500&&s->applies==0);}
 else{
   assert(!tested);int result=b.apply(b.context,&desired,now_ms()+500);
   if(scenario==2){assert(result<0&&s->applies==0);}
   else{assert(!result);assert(!b.read(b.context,&observed,now_ms()+500));
      if(scenario==3)assert(display_guard_same(&observed,&original));
      else {assert(display_guard_same(&observed,&desired));assert(!b.test(b.context,&original,now_ms()+500));assert(!b.apply(b.context,&original,now_ms()+500));assert(!b.read(b.context,&observed,now_ms()+500));assert(display_guard_same(&observed,&original));}
   }
 }
 assert(!s->custom_requests);display_protocol_backend_close(w);wl_display_disconnect(d);int status;assert(waitpid(child,&status,0)==child&&WIFEXITED(status)&&!WEXITSTATUS(status));munmap(s,sizeof *s);
}

static void unavailable_read(int scenario){
 Stats*s=mmap(NULL,sizeof *s,PROT_READ|PROT_WRITE,MAP_SHARED|MAP_ANONYMOUS,-1,0);assert(s!=MAP_FAILED);memset(s,0,sizeof *s);s->scenario=scenario;
 int f[2];assert(!socketpair(AF_UNIX,SOCK_STREAM,0,f));pid_t child=fork();assert(child>=0);
 if(!child){close(f[0]);server(f[1],s);}
 close(f[1]);struct wl_display*d=wl_display_connect_to_fd(f[0]);assert(d);
 int64_t start=now_ms();DisplayProtocolBackend*w=display_protocol_backend_open(d,start+100);
 assert(!w&&now_ms()-start<500&&s->applies==0);wl_display_disconnect(d);int status;assert(waitpid(child,&status,0)==child&&WIFEXITED(status)&&!WEXITSTATUS(status));munmap(s,sizeof *s);
}
static DisplayGuardEvent event(int fd){struct pollfd p={.fd=fd,.events=POLLIN};assert(poll(&p,1,4000)>0);DisplayGuardEvent e;assert(recv(fd,&e,sizeof e,MSG_TRUNC)==sizeof e&&e.version==DISPLAY_GUARD_WIRE_VERSION&&e.token==77);return e;}
static void guardian_run(int scenario,int command,int first,int expected,int apply_count){
 Stats*s=mmap(NULL,sizeof *s,PROT_READ|PROT_WRITE,MAP_SHARED|MAP_ANONYMOUS,-1,0);assert(s!=MAP_FAILED);memset(s,0,sizeof *s);s->scenario=scenario;s->scale=256;
 int wire[2],ui[2];assert(!socketpair(AF_UNIX,SOCK_STREAM,0,wire));assert(!socketpair(AF_UNIX,SOCK_SEQPACKET,0,ui));
 pid_t compositor=fork();assert(compositor>=0);if(!compositor){close(wire[0]);close(ui[0]);close(ui[1]);server(wire[1],s);}
 close(wire[1]);pid_t guardian=fork();assert(guardian>=0);
 if(!guardian){
    close(ui[0]);struct wl_display*d=wl_display_connect_to_fd(wire[0]);assert(d);DisplayProtocolBackend*w=display_protocol_backend_open(d,now_ms()+600);assert(w);DisplayGuardBackend b=display_protocol_backend_api(w);
    DisplaySnapshot original;assert(!b.read(b.context,&original,now_ms()+500));
    DisplayEdit e={.width=1920,.height=1080,.mhz=120000,.scale=320};strcpy(e.connector,"eDP-1");
    int result=display_guardian_run(ui[1],&original,&e,&b,77,150);
    display_protocol_backend_close(w);wl_display_disconnect(d);close(ui[1]);_exit(result==expected?0:1);
 }
 close(wire[0]);close(ui[1]);DisplayGuardEvent a=event(ui[0]);assert(a.status==first);
 if(first==DISPLAY_GUARD_READY){
    assert(a.deadline_ms>now_ms());
    if(command==0){close(ui[0]);ui[0]=-1;}
    else if(command>0){DisplayGuardCommand c={.token=77,.version=DISPLAY_GUARD_WIRE_VERSION,.action=command};assert(send(ui[0],&c,sizeof c,0)==sizeof c);}
    if(ui[0]>=0)assert(event(ui[0]).status==expected);
 }
 if(ui[0]>=0)close(ui[0]);int status;assert(waitpid(guardian,&status,0)==guardian&&WIFEXITED(status)&&!WEXITSTATUS(status));
 assert(waitpid(compositor,&status,0)==compositor&&WIFEXITED(status)&&!WEXITSTATUS(status));assert(s->applies==apply_count&&!s->custom_requests);
 if(expected==DISPLAY_GUARD_KEEP){assert(s->mode==1&&s->scale==320);}
 if(expected==DISPLAY_GUARD_RESTORED||expected==DISPLAY_GUARD_UNCHANGED){assert(s->mode==0&&s->scale==256);}
 munmap(s,sizeof *s);
}
int main(void){for(int i=0;i<4;i++)run(i);run(7);run(8);unavailable_read(4);unavailable_read(11);
 guardian_run(0,DISPLAY_GUARD_KEEP,DISPLAY_GUARD_READY,DISPLAY_GUARD_KEEP,1);
 guardian_run(0,-1,DISPLAY_GUARD_READY,DISPLAY_GUARD_RESTORED,2);
 guardian_run(0,0,DISPLAY_GUARD_READY,DISPLAY_GUARD_RESTORED,2);
 guardian_run(3,-1,DISPLAY_GUARD_UNCHANGED,DISPLAY_GUARD_UNCHANGED,1);
 guardian_run(5,-1,DISPLAY_GUARD_READY,DISPLAY_GUARD_UNKNOWN,1);
 guardian_run(6,-1,DISPLAY_GUARD_RESTORED,DISPLAY_GUARD_RESTORED,2);
 guardian_run(9,-1,DISPLAY_GUARD_UNKNOWN,DISPLAY_GUARD_UNKNOWN,1);
 guardian_run(10,-1,DISPLAY_GUARD_RESTORED,DISPLAY_GUARD_RESTORED,2);
 puts("display wire: exact real protocol configuration/test/apply and verified synthetic rollback, timeout, stale serial and no-op ACK passed; no physical output");}
