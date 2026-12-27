#define _GNU_SOURCE
#include "../native/wayland.h"
#include "ext-data-control-v1-server-protocol.h"
#include <wayland-server-core.h>
#include <wayland-server-protocol.h>
#include <assert.h>
#include <sys/socket.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <string.h>
static void destroy(struct wl_client *c,struct wl_resource *r){(void)c;wl_resource_destroy(r);}
static int reads, restored=-1;static bool restored_ok,marker;
static void receive(struct wl_client *c,struct wl_resource *r,const char *mime,int fd){
 (void)c;assert(!wl_resource_get_user_data(r));assert(!strcmp(mime,"text/plain;charset=utf-8"));
 reads++;assert(write(fd,"fixture text",12)==12);close(fd);
}
static const struct ext_data_control_offer_v1_interface offer_impl={.receive=receive,.destroy=destroy};
static void offer(struct wl_resource *device,bool private){
 struct wl_client *c=wl_resource_get_client(device);
 struct wl_resource *r=wl_resource_create(c,&ext_data_control_offer_v1_interface,1,0);
 assert(r);wl_resource_set_implementation(r,&offer_impl,private?(void*)1:NULL,NULL);
 ext_data_control_device_v1_send_data_offer(device,r);
 ext_data_control_offer_v1_send_offer(r,"text/plain;charset=utf-8");
 if(private)ext_data_control_offer_v1_send_offer(r,"application/x-kde-passwordManagerHint");
 ext_data_control_device_v1_send_selection(device,r);
}
static void source_offer(struct wl_client *c,struct wl_resource *r,const char *mime){(void)c;(void)r;if(!strcmp(mime,"application/x-sangui-no-history"))marker=true;}
static const struct ext_data_control_source_v1_interface src_impl={.offer=source_offer,.destroy=destroy};
static void create_source(struct wl_client *c,struct wl_resource *m,uint32_t id){
 (void)m;struct wl_resource *s=wl_resource_create(c,&ext_data_control_source_v1_interface,1,id);assert(s);wl_resource_set_implementation(s,&src_impl,NULL,NULL);
}
static void set_selection(struct wl_client *c,struct wl_resource *d,struct wl_resource *src){(void)c;assert(src&&marker);int fd[2];assert(!pipe2(fd,O_NONBLOCK|O_CLOEXEC));restored=fd[0];ext_data_control_source_v1_send_send(src,"text/plain;charset=utf-8",fd[1]);close(fd[1]);offer(d,true);}
static const struct ext_data_control_device_v1_interface dev_impl={.set_selection=set_selection,.destroy=destroy};
static void get_device(struct wl_client *c,struct wl_resource *m,uint32_t id,struct wl_resource *seat){
 (void)m;assert(seat);struct wl_resource *d=wl_resource_create(c,&ext_data_control_device_v1_interface,1,id);assert(d);wl_resource_set_implementation(d,&dev_impl,NULL,NULL);offer(d,false);
}
static const struct ext_data_control_manager_v1_interface mgr_impl={.create_data_source=create_source,.get_data_device=get_device,.destroy=destroy};
static void bind_mgr(struct wl_client *c,void *data,uint32_t version,uint32_t id){
 (void)data;(void)version;struct wl_resource *r=wl_resource_create(c,&ext_data_control_manager_v1_interface,1,id);assert(r);wl_resource_set_implementation(r,&mgr_impl,NULL,NULL);
}
static void bind_seat(struct wl_client *c,void *data,uint32_t version,uint32_t id){
 (void)data;(void)version;assert(wl_resource_create(c,&wl_seat_interface,1,id));
}
static void server(int fd){
 struct wl_display *d=wl_display_create();assert(d);assert(wl_global_create(d,&wl_seat_interface,1,NULL,bind_seat));assert(wl_global_create(d,&ext_data_control_manager_v1_interface,1,NULL,bind_mgr));assert(wl_client_create(d,fd));
 struct wl_event_loop *loop=wl_display_get_event_loop(d);
 for(int i=0;i<100;i++){wl_event_loop_dispatch(loop,30);wl_display_flush_clients(d);if(restored>=0){char b[32];ssize_t n=read(restored,b,sizeof b);if(n>0){assert(n==12&&!memcmp(b,"fixture text",12));restored_ok=true;close(restored);restored=-1;}}if(restored_ok&&reads==1&&wl_list_empty(wl_display_get_client_list(d)))break;}
 assert(reads==1&&restored_ok);wl_display_destroy_clients(d);wl_display_destroy(d);_exit(0);
}
struct globals {struct wl_seat *seat;uint32_t ext;};
static void global(void *data,struct wl_registry *r,uint32_t name,const char *interface,uint32_t version){
 (void)version;struct globals *g=data;if(!strcmp(interface,"wl_seat"))g->seat=wl_registry_bind(r,name,&wl_seat_interface,1);if(!strcmp(interface,"ext_data_control_manager_v1"))g->ext=name;
}
static void removed(void *data,struct wl_registry *r,uint32_t name){(void)data;(void)r;(void)name;}
static const struct wl_registry_listener reg_listener={.global=global,.global_remove=removed};
static uint64_t now(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return (uint64_t)t.tv_sec*1000+t.tv_nsec/1000000;}
int main(void){
 int sock[2];assert(!socketpair(AF_UNIX,SOCK_STREAM,0,sock));pid_t pid=fork();assert(pid>=0);
 if(!pid){close(sock[0]);server(sock[1]);}
 close(sock[1]);struct wl_display *d=wl_display_connect_to_fd(sock[0]);assert(d);
 struct wl_registry *r=wl_display_get_registry(d);struct globals g={0};wl_registry_add_listener(r,&reg_listener,&g);assert(wl_display_roundtrip(d)>=0);assert(g.seat&&g.ext);
 struct clip_history h={0};assert(!clip_wayland_open(r,g.seat,g.ext,&h));clip_enable(&h,true);
 assert(!clip_wayland_open(r,g.seat,0,&h));
 struct clip_wayland *w=clip_wayland_open(r,g.seat,g.ext,&h);assert(clip_wayland_available(w));
 assert(wl_display_roundtrip(d)>=0);assert(wl_display_roundtrip(d)>=0);
 for(int i=0;i<10&&!h.count;i++){clip_wayland_tick(w,now());usleep(1000);}
 assert(h.count==1&&h.items[0].size==12&&!memcmp(h.items[0].data,"fixture text",12));
 assert(clip_pin(&h,h.items[0].id,now()));
 assert(clip_wayland_deadline(w,now())==UINT64_MAX);
 assert(clip_wayland_restore(w,h.items[0].id,now()));
 assert(wl_display_roundtrip(d)>=0);assert(wl_display_roundtrip(d)>=0);
 clip_wayland_tick(w,now());assert(h.count==1);
 clip_wayland_clear(w);assert(!h.count&&!h.bytes);clip_wayland_close(w);wl_seat_destroy(g.seat);wl_registry_destroy(r);wl_display_disconnect(d);
 int status;assert(waitpid(pid,&status,0)==pid&&WIFEXITED(status)&&WEXITSTATUS(status)==0);
 return 0;
}
