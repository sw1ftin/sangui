#define _POSIX_C_SOURCE 200809L
#include "../native/display_snapshot.h"
#include "../native/wlr-output-management-unstable-v1-client-protocol.h"
#include <wayland-server.h>
#include <assert.h>
#include <stdio.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include <string.h>

static int scenario;
static struct wl_resource *head(struct wl_client *c,struct wl_resource *manager,const char *name,int enabled,int scale){
    struct wl_resource *h=wl_resource_create(c,&zwlr_output_head_v1_interface,4,0);assert(h);
    wl_resource_post_event(manager,0,h);
    wl_resource_post_event(h,0,name);
    wl_resource_post_event(h,1,"Synthetic display");
    struct wl_resource *m=wl_resource_create(c,&zwlr_output_mode_v1_interface,3,0);assert(m);
    wl_resource_post_event(h,3,m);wl_resource_post_event(m,0,2560,1440);
    wl_resource_post_event(m,1,59940);wl_resource_post_event(m,2);
    wl_resource_post_event(h,4,enabled);
    if(enabled){
        wl_resource_post_event(h,5,m);wl_resource_post_event(h,6,-2560,40);
        wl_resource_post_event(h,7,1);
        if(scale)wl_resource_post_event(h,8,scale);
        wl_resource_post_event(h,13,1u);
    }
    return h;
}
static void bind_manager(struct wl_client *c,void *data,uint32_t version,uint32_t id){
    (void)data;assert(version==4);
    struct wl_resource *manager=wl_resource_create(c,&zwlr_output_manager_v1_interface,version,id);assert(manager);
    /* No implementation: a configuration request would be protocol error. */
    struct wl_resource *first=head(c,manager,"DP-1",1,scenario==2?0:320);
    head(c,manager,scenario==3?"DP-1":"HDMI-A-1",0,0);
    if(scenario!=1)wl_resource_post_event(manager,1,42u);
    if(scenario==5)wl_resource_post_event(first,6,999,999);
}
static void server(int fd){struct wl_display*d=wl_display_create();assert(d);assert(wl_client_create(d,fd));
    if(scenario!=4)assert(wl_global_create(d,&zwlr_output_manager_v1_interface,4,NULL,bind_manager));
    wl_display_run(d);_exit(0);
}
static void run(int which,bool valid){
    scenario=which;int f[2];assert(!socketpair(AF_UNIX,SOCK_STREAM,0,f));pid_t child=fork();assert(child>=0);
    if(!child){close(f[0]);server(f[1]);}
    close(f[1]);struct wl_display*d=wl_display_connect_to_fd(f[0]);assert(d);
    DisplaySnapshot s={0};int result=display_snapshot_read(d,&s,300);
    assert((result==0)==valid);
    if(valid){assert(s.version==4&&s.serial==42&&s.count==2);
      DisplayHead*h=&s.heads[0];assert(!strcmp(h->name,"DP-1")&&h->enabled&&h->current==0&&h->scale==320&&h->x==-2560&&h->y==40&&h->transform==1&&h->adaptive_known&&h->adaptive==1);
      assert(h->mode_count==1&&h->modes[0].width==2560&&h->modes[0].mhz==59940&&h->modes[0].preferred);
      assert(!s.heads[1].enabled&&s.heads[1].current==-1);
    }else assert(s.count==0);
    wl_display_disconnect(d);kill(child,SIGTERM);int status;assert(waitpid(child,&status,0)==child);
}
int main(void){for(int i=0;i<6;i++)run(i,i==0||i==5);puts("output management: read-only socketpair actual protocol, modes, disabled head, timeout, malformed and unsupported state passed");}
