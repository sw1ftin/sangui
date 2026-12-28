#define _POSIX_C_SOURCE 200809L
#include "display_snapshot.h"
#include "wlr-output-management-unstable-v1-client-protocol.h"
#include <errno.h>
#include <poll.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <glib.h>

typedef struct ReadContext ReadContext;
typedef struct {struct zwlr_output_mode_v1 *proxy;DisplayMode value;bool live,size;} ModeRow;
typedef struct {
    ReadContext *owner;
    struct zwlr_output_head_v1 *proxy;
    struct zwlr_output_mode_v1 *current;
    DisplayHead value;
    ModeRow modes[DISPLAY_MODE_LIMIT];
    int used;
    bool live,enabled_seen,position_seen,transform_seen,scale_seen;
} HeadRow;
struct ReadContext {
    struct zwlr_output_manager_v1 *manager;
    uint32_t version,serial,global;
    HeadRow heads[DISPLAY_HEAD_LIMIT];
    DisplaySnapshot *committed;
    int used;
    bool failed,done,discovered;
};
static void text(char *to,size_t cap,const char *from){
    if(!from||strlen(from)>=cap||!g_utf8_validate(from,-1,NULL)){to[0]=0;return;}
    for(const unsigned char*p=(const unsigned char*)from;*p;p++)if(*p<32||*p==127){to[0]=0;return;}
    memcpy(to,from,strlen(from)+1);
}
static bool connector(const char *s){
    if(!*s)return false;
    for(const unsigned char*p=(const unsigned char*)s;*p;p++)if(!g_ascii_isalnum(*p)&&*p!='-')return false;
    return true;
}
static void mode_size(void *d,struct zwlr_output_mode_v1*p,int32_t w,int32_t h){(void)p;ModeRow*r=d;r->value.width=w;r->value.height=h;r->size=true;}
static void mode_refresh(void*d,struct zwlr_output_mode_v1*p,int32_t mhz){(void)p;((ModeRow*)d)->value.mhz=mhz;}
static void mode_preferred(void*d,struct zwlr_output_mode_v1*p){(void)p;((ModeRow*)d)->value.preferred=true;}
static void mode_finished(void*d,struct zwlr_output_mode_v1*p){(void)p;((ModeRow*)d)->live=false;}
static const struct zwlr_output_mode_v1_listener mode_listener={mode_size,mode_refresh,mode_preferred,mode_finished};
static void head_name(void*d,struct zwlr_output_head_v1*p,const char*s){(void)p;HeadRow*r=d;text(r->value.name,sizeof r->value.name,s);}
static void head_desc(void*d,struct zwlr_output_head_v1*p,const char*s){(void)p;HeadRow*r=d;text(r->value.description,sizeof r->value.description,s);}
static void head_physical(void*d,struct zwlr_output_head_v1*p,int32_t w,int32_t h){(void)d;(void)p;(void)w;(void)h;}
static void head_mode(void*d,struct zwlr_output_head_v1*p,struct zwlr_output_mode_v1*m){
    (void)p;HeadRow*r=d;
    if(r->used>=DISPLAY_MODE_LIMIT){r->owner->failed=true;wl_proxy_destroy((struct wl_proxy*)m);return;}
    ModeRow*v=&r->modes[r->used++];v->proxy=m;v->live=true;
    if(zwlr_output_mode_v1_add_listener(m,&mode_listener,v)<0)r->owner->failed=true;
}
static void head_enabled(void*d,struct zwlr_output_head_v1*p,int32_t enabled){
    (void)p;HeadRow*r=d;if(enabled!=0&&enabled!=1){r->owner->failed=true;return;}
    r->value.enabled=enabled!=0;r->enabled_seen=true;
}
static void head_current(void*d,struct zwlr_output_head_v1*p,struct zwlr_output_mode_v1*m){(void)p;((HeadRow*)d)->current=m;}
static void head_position(void*d,struct zwlr_output_head_v1*p,int32_t x,int32_t y){(void)p;HeadRow*r=d;r->value.x=x;r->value.y=y;r->position_seen=true;}
static void head_transform(void*d,struct zwlr_output_head_v1*p,int32_t t){(void)p;HeadRow*r=d;r->value.transform=t;r->transform_seen=true;}
static void head_scale(void*d,struct zwlr_output_head_v1*p,wl_fixed_t scale){(void)p;HeadRow*r=d;r->value.scale=scale;r->scale_seen=true;}
static void head_finished(void*d,struct zwlr_output_head_v1*p){(void)p;((HeadRow*)d)->live=false;}
static void head_make(void*d,struct zwlr_output_head_v1*p,const char*s){(void)p;HeadRow*r=d;text(r->value.make,sizeof r->value.make,s);}
static void head_model(void*d,struct zwlr_output_head_v1*p,const char*s){(void)p;HeadRow*r=d;text(r->value.model,sizeof r->value.model,s);}
static void head_serial(void*d,struct zwlr_output_head_v1*p,const char*s){(void)p;HeadRow*r=d;text(r->value.serial,sizeof r->value.serial,s);}
static void head_adaptive(void*d,struct zwlr_output_head_v1*p,uint32_t state){(void)p;HeadRow*r=d;if(state<=1){r->value.adaptive=state;r->value.adaptive_known=true;}}
static const struct zwlr_output_head_v1_listener head_listener={
    head_name,head_desc,head_physical,head_mode,head_enabled,head_current,head_position,head_transform,head_scale,head_finished,head_make,head_model,head_serial,head_adaptive
};
static void manager_head(void*d,struct zwlr_output_manager_v1*p,struct zwlr_output_head_v1*h){
    (void)p;ReadContext*c=d;
    if(c->used>=DISPLAY_HEAD_LIMIT){c->failed=true;wl_proxy_destroy((struct wl_proxy*)h);return;}
    HeadRow*r=&c->heads[c->used++];r->proxy=h;r->owner=c;r->live=true;
    if(zwlr_output_head_v1_add_listener(h,&head_listener,r)<0)c->failed=true;
}
static bool snapshot_copy(ReadContext*,DisplaySnapshot*);
static void manager_done(void*d,struct zwlr_output_manager_v1*p,uint32_t serial){
    (void)p;ReadContext*c=d;c->serial=serial;
    memset(c->committed,0,sizeof *c->committed);
    if(snapshot_copy(c,c->committed))c->done=true;else c->failed=true;
}
static void manager_finished(void*d,struct zwlr_output_manager_v1*p){ReadContext*c=d;c->failed=true;c->manager=NULL;wl_proxy_destroy((struct wl_proxy*)p);}
static const struct zwlr_output_manager_v1_listener manager_listener={manager_head,manager_done,manager_finished};
static void registry_global(void*d,struct wl_registry*r,uint32_t id,const char*interface,uint32_t version){
    ReadContext*c=d;if(strcmp(interface,zwlr_output_manager_v1_interface.name))return;
    if(c->manager){c->failed=true;return;}
    c->global=id;c->version=version>4?4:version;
    if(!c->version){c->failed=true;return;}
    c->manager=wl_registry_bind(r,id,&zwlr_output_manager_v1_interface,c->version);
    if(!c->manager||zwlr_output_manager_v1_add_listener(c->manager,&manager_listener,c)<0)c->failed=true;
}
static void registry_remove(void*d,struct wl_registry*r,uint32_t id){(void)r;ReadContext*c=d;if(c->global==id)c->failed=true;}
static const struct wl_registry_listener registry_listener={registry_global,registry_remove};
static void discovered(void*d,struct wl_callback*p,uint32_t serial){(void)p;(void)serial;((ReadContext*)d)->discovered=true;}
static const struct wl_callback_listener sync_listener={discovered};
static int64_t monotonic_ms(void){struct timespec t;if(clock_gettime(CLOCK_MONOTONIC,&t))return -1;return (int64_t)t.tv_sec*1000+t.tv_nsec/1000000;}
static bool snapshot_copy(ReadContext*c,DisplaySnapshot*out){
    out->version=c->version;out->serial=c->serial;
    for(int i=0;i<c->used;i++){
        HeadRow*r=&c->heads[i];if(!r->live)continue;
        DisplayHead*h=&out->heads[out->count];
        if(!connector(r->value.name)||!r->enabled_seen)return false;
        for(int j=0;j<out->count;j++)if(!strcmp(out->heads[j].name,r->value.name))return false;
        *h=r->value;h->current=-1;h->mode_count=0;
        for(int j=0;j<r->used;j++){
            ModeRow*m=&r->modes[j];if(!m->live)continue;
            if(!m->size||m->value.width<=0||m->value.width>32768||m->value.height<=0||m->value.height>32768||m->value.mhz<0)return false;
            if(m->proxy==r->current)h->current=h->mode_count;
            h->modes[h->mode_count++]=m->value;
        }
        if(h->enabled&&(!r->position_seen||!r->transform_seen||!r->scale_seen||h->current<0||h->transform<0||h->transform>7||h->scale<=0||h->scale>4096))return false;
        if(!h->enabled)h->current=-1;
        out->count++;
    }
    return true;
}
int display_snapshot_read(struct wl_display *d,DisplaySnapshot*out,int timeout_ms){
    if(!out)return -1;memset(out,0,sizeof *out);
    if(!d||timeout_ms<1||timeout_ms>3000)return -1;
    ReadContext*c=calloc(1,sizeof *c);if(!c)return -1;c->committed=out;
    struct wl_registry*r=wl_display_get_registry(d);
    struct wl_callback*sync=NULL;int result=-1;
    if(!r||wl_registry_add_listener(r,&registry_listener,c)<0)goto finish;
    sync=wl_display_sync(d);
    if(!sync||wl_callback_add_listener(sync,&sync_listener,c)<0)goto finish;
    int64_t start=monotonic_ms();if(start<0)goto finish;
    int64_t deadline=start+timeout_ms;
    while(!c->failed){
        if(wl_display_dispatch_pending(d)<0)break;
        if(c->failed)break;
        if(c->done){result=0;break;}
        if(c->discovered&&!c->manager)break;
        int64_t now=monotonic_ms();if(now<0||now>=deadline)break;
        if(wl_display_prepare_read(d)<0)continue;
        int flush=wl_display_flush(d);if(flush<0&&errno!=EAGAIN){wl_display_cancel_read(d);break;}
        struct pollfd fd={.fd=wl_display_get_fd(d),.events=POLLIN|(flush<0?POLLOUT:0)};
        int ready=poll(&fd,1,(int)(deadline-now));
        if(ready<=0||fd.revents&(POLLERR|POLLNVAL|POLLHUP)){wl_display_cancel_read(d);if(ready<0&&errno==EINTR)continue;break;}
        if(fd.revents&POLLIN){if(wl_display_read_events(d)<0)break;}else wl_display_cancel_read(d);
    }
finish:
    if(sync)wl_callback_destroy(sync);
    for(int i=0;i<c->used;i++){
        HeadRow*h=&c->heads[i];
        for(int j=0;j<h->used;j++)if(h->modes[j].proxy)wl_proxy_destroy((struct wl_proxy*)h->modes[j].proxy);
        if(h->proxy)wl_proxy_destroy((struct wl_proxy*)h->proxy);
    }
    if(c->manager)wl_proxy_destroy((struct wl_proxy*)c->manager);
    if(r)wl_registry_destroy(r);free(c);
    if(result)memset(out,0,sizeof *out);
    return result;
}
