#define _POSIX_C_SOURCE 200809L
#include "display_snapshot.h"
#include "wlr-output-management-unstable-v1-client-protocol.h"
#include <errno.h>
#include <poll.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <glib.h>

#include "display_session_internal.h"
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
static void mode_size(void *d,struct zwlr_output_mode_v1*p,int32_t w,int32_t h){(void)p;ModeRow*r=d;r->owner->owner->dirty=true;r->value.width=w;r->value.height=h;r->size=true;}
static void mode_refresh(void*d,struct zwlr_output_mode_v1*p,int32_t mhz){(void)p;ModeRow*r=d;r->owner->owner->dirty=true;r->value.mhz=mhz;}
static void mode_preferred(void*d,struct zwlr_output_mode_v1*p){(void)p;ModeRow*r=d;r->owner->owner->dirty=true;r->value.preferred=true;}
static void mode_finished(void*d,struct zwlr_output_mode_v1*p){(void)p;ModeRow*r=d;r->owner->owner->dirty=true;r->live=false;}
static const struct zwlr_output_mode_v1_listener mode_listener={mode_size,mode_refresh,mode_preferred,mode_finished};
static void head_name(void*d,struct zwlr_output_head_v1*p,const char*s){(void)p;HeadRow*r=d;r->owner->dirty=true;text(r->value.name,sizeof r->value.name,s);}
static void head_desc(void*d,struct zwlr_output_head_v1*p,const char*s){(void)p;HeadRow*r=d;r->owner->dirty=true;text(r->value.description,sizeof r->value.description,s);}
static void head_physical(void*d,struct zwlr_output_head_v1*p,int32_t w,int32_t h){(void)d;(void)p;(void)w;(void)h;}
static void head_mode(void*d,struct zwlr_output_head_v1*p,struct zwlr_output_mode_v1*m){
    (void)p;HeadRow*r=d;r->owner->dirty=true;
    if(r->used>=DISPLAY_MODE_LIMIT){r->owner->failed=true;wl_proxy_destroy((struct wl_proxy*)m);return;}
    ModeRow*v=&r->modes[r->used++];v->owner=r;v->proxy=m;v->live=true;
    if(zwlr_output_mode_v1_add_listener(m,&mode_listener,v)<0)r->owner->failed=true;
}
static void head_enabled(void*d,struct zwlr_output_head_v1*p,int32_t enabled){
    (void)p;HeadRow*r=d;r->owner->dirty=true;if(enabled!=0&&enabled!=1){r->owner->failed=true;return;}
    r->value.enabled=enabled!=0;r->enabled_seen=true;
    if(!enabled){r->current=NULL;r->position_seen=r->transform_seen=r->scale_seen=false;r->value.adaptive_known=false;}
}
static void head_current(void*d,struct zwlr_output_head_v1*p,struct zwlr_output_mode_v1*m){(void)p;HeadRow*r=d;r->owner->dirty=true;r->current=m;}
static void head_position(void*d,struct zwlr_output_head_v1*p,int32_t x,int32_t y){(void)p;HeadRow*r=d;r->owner->dirty=true;r->value.x=x;r->value.y=y;r->position_seen=true;}
static void head_transform(void*d,struct zwlr_output_head_v1*p,int32_t t){(void)p;HeadRow*r=d;r->owner->dirty=true;r->value.transform=t;r->transform_seen=true;}
static void head_scale(void*d,struct zwlr_output_head_v1*p,wl_fixed_t scale){(void)p;HeadRow*r=d;r->owner->dirty=true;r->value.scale=scale;r->scale_seen=true;}
static void head_finished(void*d,struct zwlr_output_head_v1*p){(void)p;HeadRow*r=d;r->owner->dirty=true;r->live=false;}
static void head_make(void*d,struct zwlr_output_head_v1*p,const char*s){(void)p;HeadRow*r=d;r->owner->dirty=true;text(r->value.make,sizeof r->value.make,s);}
static void head_model(void*d,struct zwlr_output_head_v1*p,const char*s){(void)p;HeadRow*r=d;r->owner->dirty=true;text(r->value.model,sizeof r->value.model,s);}
static void head_serial(void*d,struct zwlr_output_head_v1*p,const char*s){(void)p;HeadRow*r=d;r->owner->dirty=true;text(r->value.serial,sizeof r->value.serial,s);}
static void head_adaptive(void*d,struct zwlr_output_head_v1*p,uint32_t state){(void)p;HeadRow*r=d;r->owner->dirty=true;r->value.adaptive_known=state<=1;if(state<=1)r->value.adaptive=state;}
static const struct zwlr_output_head_v1_listener head_listener={
    head_name,head_desc,head_physical,head_mode,head_enabled,head_current,head_position,head_transform,head_scale,head_finished,head_make,head_model,head_serial,head_adaptive
};
static void manager_head(void*d,struct zwlr_output_manager_v1*p,struct zwlr_output_head_v1*h){
    (void)p;ReadContext*c=d;c->dirty=true;
    if(c->used>=DISPLAY_HEAD_LIMIT){c->failed=true;wl_proxy_destroy((struct wl_proxy*)h);return;}
    HeadRow*r=&c->heads[c->used++];r->proxy=h;r->owner=c;r->live=true;if(c->persistent)r->value.token=++c->next_token;
    if(zwlr_output_head_v1_add_listener(h,&head_listener,r)<0)c->failed=true;
}
static bool snapshot_copy(ReadContext*,DisplaySnapshot*);
static void manager_done(void*d,struct zwlr_output_manager_v1*p,uint32_t serial){
    (void)p;ReadContext*c=d;c->serial=serial;
    memset(&c->committed,0,sizeof c->committed);
    if(snapshot_copy(c,&c->committed)){c->done=true;c->dirty=false;}else c->failed=true;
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
static void discovered(void*d,struct wl_callback*p,uint32_t serial){(void)serial;ReadContext*c=d;c->sync_complete=true;c->discovered=true;c->sync=NULL;wl_callback_destroy(p);if(!c->manager)c->failed=true;}
static const struct wl_callback_listener sync_listener={discovered};
int64_t display_session_now(void){struct timespec t;if(clock_gettime(CLOCK_MONOTONIC,&t))return -1;return (int64_t)t.tv_sec*1000+t.tv_nsec/1000000;}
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
int display_session_pump(ReadContext*c,int64_t deadline,bool(*ready)(ReadContext*,void*),void*data){
    if(!c||!ready||!c->connection)return -1;
    struct wl_display*d=c->connection;
    while(!c->failed){
        int64_t now=display_session_now();if(now<0||now>=deadline)return -1;
        if(wl_display_dispatch_pending(d)<0){c->failed=true;break;}
        if(c->failed)break;
        now=display_session_now();if(now<0||now>=deadline)return -1;
        if(ready(c,data))return 0;
        if(wl_display_prepare_read(d)<0)continue;
        int flush=wl_display_flush(d);if(flush<0&&errno!=EAGAIN){wl_display_cancel_read(d);c->failed=true;break;}
        struct pollfd fd={.fd=wl_display_get_fd(d),.events=POLLIN|(flush<0?POLLOUT:0)};
        int delay=(int)((deadline-now)>3000?3000:deadline-now);
        int n=poll(&fd,1,delay);
        if(n<=0||fd.revents&(POLLERR|POLLNVAL|POLLHUP)){
            wl_display_cancel_read(d);
            if(n<0&&errno==EINTR)continue;
            if(n==0)continue;
            c->failed=true;break;
        }
        if(fd.revents&POLLIN){if(wl_display_read_events(d)<0){c->failed=true;break;}}else wl_display_cancel_read(d);
    }
    return -1;
}
static bool first_ready(ReadContext*c,void*d){(void)d;return c->done&&(!c->persistent||(!c->dirty&&c->sync_complete));}
static bool refreshed(ReadContext*c,void*d){(void)d;return c->done&&!c->dirty&&c->sync_complete;}
static bool sync_start(ReadContext*c){
    c->sync_complete=false;c->sync=wl_display_sync(c->connection);
    return c->sync&&wl_callback_add_listener(c->sync,&sync_listener,c)==0;
}
static void sync_cancel(ReadContext*c){if(c->sync){wl_callback_destroy(c->sync);c->sync=NULL;}}
ReadContext *display_session_open(struct wl_display*d,int64_t deadline,bool persistent){
    if(!d||display_session_now()<0||display_session_now()>=deadline)return NULL;
    ReadContext*c=calloc(1,sizeof *c);if(!c)return NULL;
    c->connection=d;c->persistent=persistent;c->registry=wl_display_get_registry(d);
    if(!c->registry||wl_registry_add_listener(c->registry,&registry_listener,c)<0||!sync_start(c)||display_session_pump(c,deadline,first_ready,NULL)){
        display_session_close(c);return NULL;
    }
    sync_cancel(c);return c;
}
int display_session_read(ReadContext*c,DisplaySnapshot*out,int64_t deadline){
    if(!out)return -1;memset(out,0,sizeof *out);
    if(!c||!c->persistent||c->failed||display_session_now()<0||display_session_now()>=deadline||!sync_start(c)){if(c)sync_cancel(c);return -1;}
    int result=display_session_pump(c,deadline,refreshed,NULL);sync_cancel(c);
    if(!result)*out=c->committed;return result;
}
void display_session_close(ReadContext*c){
    if(!c)return;sync_cancel(c);
    for(int i=0;i<c->used;i++){
        HeadRow*h=&c->heads[i];
        for(int j=0;j<h->used;j++)if(h->modes[j].proxy)wl_proxy_destroy((struct wl_proxy*)h->modes[j].proxy);
        if(h->proxy)wl_proxy_destroy((struct wl_proxy*)h->proxy);
    }
    if(c->manager)wl_proxy_destroy((struct wl_proxy*)c->manager);
    if(c->registry)wl_registry_destroy(c->registry);free(c);
}
int display_snapshot_read(struct wl_display*d,DisplaySnapshot*out,int timeout_ms){
    if(!out)return -1;memset(out,0,sizeof *out);
    if(!d||timeout_ms<1||timeout_ms>3000)return -1;
    int64_t start=display_session_now();if(start<0)return -1;
    ReadContext*c=display_session_open(d,start+timeout_ms,false);if(!c)return -1;
    *out=c->committed;display_session_close(c);return 0;
}
