#define _GNU_SOURCE
#include "../native/paste_transport.h"
#include <wayland-server-core.h>
#include <wayland-server-protocol.h>
#include <assert.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static const char path[]="/home/fixture/Проект с пробелами";
static const char mime[]="text/plain;charset=utf-8";
struct fixture {struct wl_resource *device;int reads,held_fd;};
static void destroy(struct wl_client *c,struct wl_resource *r){(void)c;wl_resource_destroy(r);}
static void give_offer(struct fixture *f);
static void receive(struct wl_client *c,struct wl_resource *r,const char *type,int fd){
 (void)c;struct fixture *f=wl_resource_get_user_data(r);assert(!strcmp(type,mime));f->reads++;
 if(f->reads==4){f->held_fd=fd;return;}
 if(f->reads==2){assert(write(fd,"a\nb",3)==3);}
 else if(f->reads==3){char over[256];memset(over,'x',sizeof over);assert(write(fd,over,sizeof over)==sizeof over);}
 else assert(write(fd,path,sizeof path-1)==sizeof path-1);
 close(fd);
 if(f->reads==6)give_offer(f); /* old in-flight offer becomes stale */
}
static void accept_offer(struct wl_client *c,struct wl_resource *r,uint32_t serial,const char *type){
 (void)c;(void)r;(void)serial;(void)type;assert(!"drag/drop or implicit accept unsupported");
}
static const struct wl_data_offer_interface offer_impl={.accept=accept_offer,.receive=receive,.destroy=destroy};
static void give_offer(struct fixture *f){
 struct wl_client *c=wl_resource_get_client(f->device);
 struct wl_resource *o=wl_resource_create(c,&wl_data_offer_interface,1,0);assert(o);
 wl_resource_set_implementation(o,&offer_impl,f,NULL);
 wl_data_device_send_data_offer(f->device,o);
 wl_data_offer_send_offer(o,"image/png");wl_data_offer_send_offer(o,"text/plain");wl_data_offer_send_offer(o,mime);
 wl_data_device_send_selection(f->device,o);
}
static const struct wl_data_device_interface device_impl={0};
static void get_device(struct wl_client *c,struct wl_resource *m,uint32_t id,struct wl_resource *seat){
 assert(seat);struct fixture *f=wl_resource_get_user_data(m);
 f->device=wl_resource_create(c,&wl_data_device_interface,1,id);assert(f->device);
 wl_resource_set_implementation(f->device,&device_impl,f,NULL);give_offer(f);
}
static const struct wl_data_device_manager_interface mgr_impl={.get_data_device=get_device};
static void bind_manager(struct wl_client *c,void *data,uint32_t version,uint32_t id){
 (void)version;struct wl_resource *r=wl_resource_create(c,&wl_data_device_manager_interface,1,id);assert(r);
 wl_resource_set_implementation(r,&mgr_impl,data,NULL);
}
static void bind_seat(struct wl_client *c,void *data,uint32_t version,uint32_t id){
 (void)data;(void)version;assert(wl_resource_create(c,&wl_seat_interface,1,id));
}
static void server(int fd,int expected_reads){
 signal(SIGPIPE,SIG_IGN);struct fixture f={.held_fd=-1};
 struct wl_display *d=wl_display_create();assert(d);assert(wl_global_create(d,&wl_seat_interface,1,NULL,bind_seat));
 assert(wl_global_create(d,&wl_data_device_manager_interface,1,&f,bind_manager));assert(wl_client_create(d,fd));
 struct wl_event_loop *l=wl_display_get_event_loop(d);
 for(int i=0;i<200;i++){wl_event_loop_dispatch(l,20);wl_display_flush_clients(d);if(wl_list_empty(wl_display_get_client_list(d)))break;}
 if(f.held_fd>=0)close(f.held_fd);
 assert(f.reads==expected_reads);wl_display_destroy_clients(d);wl_display_destroy(d);_exit(0);
}
struct globals {struct wl_seat *seat;uint32_t manager,version;};
static void added(void *data,struct wl_registry *r,uint32_t name,const char *iface,uint32_t version){
 struct globals *g=data;
 if(!strcmp(iface,"wl_seat"))g->seat=wl_registry_bind(r,name,&wl_seat_interface,1);
 if(!strcmp(iface,"wl_data_device_manager")){g->manager=name;g->version=version;}
}
static void removed(void *d,struct wl_registry *r,uint32_t n){(void)d;(void)r;(void)n;}
static const struct wl_registry_listener reg_listener={.global=added,.global_remove=removed};
static uint64_t now(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return (uint64_t)t.tv_sec*1000+t.tv_nsec/1000000;}
static bool complete(struct paste_transport *p){
 for(int i=0;i<10;i++){if(paste_transport_tick(p,now(),true))return true;usleep(1000);}return false;
}
int main(void){
 int sock[2];assert(!socketpair(AF_UNIX,SOCK_STREAM,0,sock));pid_t pid=fork();assert(pid>=0);
 if(!pid){close(sock[0]);server(sock[1],6);}
 close(sock[1]);struct wl_display *d=wl_display_connect_to_fd(sock[0]);assert(d);
 struct wl_registry *r=wl_display_get_registry(d);struct globals g={0};wl_registry_add_listener(r,&reg_listener,&g);
 assert(wl_display_roundtrip(d)>=0&&g.seat&&g.manager);
 struct paste_transport *p=paste_transport_open(r,g.seat,g.manager,g.version);assert(p);
 assert(wl_display_roundtrip(d)>=0);
 unsigned char out[256];struct pollfd fd;int timeout=-1;
 /* Offers contain MIME metadata only; no fd/read until explicit request. */
 assert(!paste_transport_poll(p,&fd,&timeout,now())&&timeout==-1);
 assert(!paste_transport_tick(p,now(),true)&&!paste_transport_take(p,out,sizeof out));
 for(int i=1;i<=6;i++){
   uint64_t t=now();assert(paste_transport_request(p,t));
   timeout=-1;assert(paste_transport_poll(p,&fd,&timeout,t)==1&&timeout==PASTE_TIMEOUT_MS);
   assert(wl_display_roundtrip(d)>=0);
   if(i==1){assert(complete(p));int n=paste_transport_take(p,out,sizeof out);assert(n==sizeof path-1&&!memcmp(out,path,n));assert(!paste_transport_take(p,out,sizeof out));}
   else if(i==4){assert(!paste_transport_tick(p,t+PASTE_TIMEOUT_MS,true));}
   else if(i==5){assert(complete(p));assert(!paste_transport_tick(p,now(),false));assert(!paste_transport_take(p,out,sizeof out));}
   else {assert(!complete(p));assert(!paste_transport_take(p,out,sizeof out));}
   timeout=-1;assert(!paste_transport_poll(p,&fd,&timeout,now()));
 }
 paste_transport_focus_lost(p);assert(!paste_transport_request(p,now()));
 paste_transport_close(p);wl_seat_destroy(g.seat);wl_registry_destroy(r);wl_display_disconnect(d);
 int status;assert(waitpid(pid,&status,0)==pid&&WIFEXITED(status)&&WEXITSTATUS(status)==0);
 puts("PASS: core wl_data_device metadata-only, explicit UTF-8 paste, malformed/oversize/timeout/focus/stale-offer rejection");
 return 0;
}
