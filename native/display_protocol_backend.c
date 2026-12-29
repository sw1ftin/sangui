/* Deliberately test-only until independent wire/guardian review. No runtime
 * command dispatch or production package source entry calls this adapter. */
#include "display_protocol_backend.h"
#include "display_session_internal.h"
#include <stdlib.h>
#include <string.h>
typedef struct {struct zwlr_output_configuration_v1*cfg;struct zwlr_output_configuration_head_v1*children[DISPLAY_HEAD_LIMIT];int status,count;} PendingConfig;
struct DisplayProtocolBackend {
    ReadContext *session;
    DisplaySnapshot tested_before,tested_target;
    bool has_test;
    PendingConfig *pending;
};
typedef struct {HeadRow*head;struct zwlr_output_mode_v1*mode;} Choice;
static bool on_time(int64_t deadline){int64_t now=display_session_now();return now>=0&&now<deadline;}
static HeadRow *live_head(ReadContext*c,const DisplayHead*h){
    for(int i=0;i<c->used;i++){
        HeadRow*r=&c->heads[i];if(r->live&&r->value.token==h->token&&!strcmp(r->value.name,h->name))return r;
    }
    return NULL;
}
static struct zwlr_output_mode_v1 *live_mode(HeadRow*h,DisplayMode v){
    struct zwlr_output_mode_v1 *found=NULL;
    for(int i=0;i<h->used;i++){
        ModeRow*m=&h->modes[i];if(!m->live||!m->size)continue;
        if(v.width==m->value.width&&v.height==m->value.height&&v.mhz==m->value.mhz){
            if(found)return NULL;found=m->proxy;
        }
    }
    return found;
}
static void cfg_succeeded(void*d,struct zwlr_output_configuration_v1*c){(void)c;*(int*)d=1;}
static void cfg_failed(void*d,struct zwlr_output_configuration_v1*c){(void)c;*(int*)d=-1;}
static void cfg_cancelled(void*d,struct zwlr_output_configuration_v1*c){(void)c;*(int*)d=-2;}
static const struct zwlr_output_configuration_v1_listener cfg_listener={cfg_succeeded,cfg_failed,cfg_cancelled};
static bool cfg_ready(ReadContext*c,void*d){(void)c;return *(int*)d!=0;}
static void release_config(ReadContext*c,PendingConfig*p){
    if(!p)return;
    for(int i=0;i<p->count;i++)if(p->children[i])zwlr_output_configuration_head_v1_destroy(p->children[i]);
    if(p->cfg)zwlr_output_configuration_v1_destroy(p->cfg);
    wl_display_flush(c->connection);free(p);
}
static int settle_pending(DisplayProtocolBackend*b,int64_t deadline){
    if(!b->pending)return 0;
    PendingConfig*p=b->pending;
    if(!on_time(deadline)||display_session_pump(b->session,deadline,cfg_ready,&p->status)||!p->status)return -1;
    b->pending=NULL;release_config(b->session,p);return 0;
}
static int configure(DisplayProtocolBackend*b,const DisplaySnapshot*target,bool apply,int64_t deadline){
    ReadContext*c=b->session;
    if(b->pending)return -1;
    if(!c||c->failed||c->dirty||c->version!=4||!on_time(deadline)||!display_guard_topology_same(&c->committed,target))return -1;
    Choice choices[DISPLAY_HEAD_LIMIT]={0};
    for(int i=0;i<target->count;i++){
        const DisplayHead*h=&target->heads[i];choices[i].head=live_head(c,h);if(!choices[i].head)return -1;
        if(h->enabled){
            if(h->current<0||h->current>=h->mode_count||!h->adaptive_known||h->adaptive<0||h->adaptive>1)return -1;
            choices[i].mode=live_mode(choices[i].head,h->modes[h->current]);if(!choices[i].mode)return -1;
        }
    }
    if(!on_time(deadline))return -1;
    PendingConfig*p=calloc(1,sizeof *p);if(!p)return -1;p->count=target->count;
    p->cfg=zwlr_output_manager_v1_create_configuration(c->manager,c->committed.serial);
    if(!p->cfg){free(p);return -1;}int result=-1;struct zwlr_output_configuration_v1*cfg=p->cfg;
    if(zwlr_output_configuration_v1_add_listener(cfg,&cfg_listener,&p->status)<0)goto finish;
    for(int i=0;i<target->count;i++){
        if(!on_time(deadline))goto finish;
        const DisplayHead*h=&target->heads[i];HeadRow*r=choices[i].head;
        if(!h->enabled){zwlr_output_configuration_v1_disable_head(cfg,r->proxy);continue;}
        struct zwlr_output_configuration_head_v1*k=zwlr_output_configuration_v1_enable_head(cfg,r->proxy);if(!k)goto finish;
        p->children[i]=k;
        zwlr_output_configuration_head_v1_set_mode(k,choices[i].mode);
        zwlr_output_configuration_head_v1_set_position(k,h->x,h->y);
        zwlr_output_configuration_head_v1_set_transform(k,h->transform);
        zwlr_output_configuration_head_v1_set_scale(k,h->scale);
        zwlr_output_configuration_head_v1_set_adaptive_sync(k,(uint32_t)h->adaptive);
    }
    if(!on_time(deadline))goto finish;
    if(apply)zwlr_output_configuration_v1_apply(cfg);else zwlr_output_configuration_v1_test(cfg);
    if(!display_session_pump(c,deadline,cfg_ready,&p->status)&&p->status==1&&on_time(deadline))result=0;
    if(apply&&!p->status){
        /* An unresolved apply can mutate later. Keep the listener and proxy
           until the guardian's separate restore budget observes a terminal
           result. No second config may race it. */
        b->pending=p;return -1;
    }
finish:
    release_config(c,p);return result;
}
static int read_snapshot(void*p,DisplaySnapshot*out,int64_t deadline){
    if(!out)return -1;memset(out,0,sizeof *out);DisplayProtocolBackend*b=p;return b&&!settle_pending(b,deadline)?display_session_read(b->session,out,deadline):-1;
}
static int test_configuration(void*p,const DisplaySnapshot*target,int64_t deadline){
    DisplayProtocolBackend*b=p;if(!b||!target)return -1;b->has_test=false;
    DisplaySnapshot before;if(read_snapshot(b,&before,deadline)||!display_guard_topology_same(&before,target))return -1;
    if(configure(b,target,false,deadline))return -1;
    b->tested_before=before;b->tested_target=*target;b->has_test=true;return 0;
}
static int apply_configuration(void*p,const DisplaySnapshot*target,int64_t deadline){
    DisplayProtocolBackend*b=p;if(!b||!target||!b->has_test)return -1;
    b->has_test=false; /* A successful test is single-use. */
    if(!display_guard_same(&b->tested_target,target))return -1;
    DisplaySnapshot current;if(read_snapshot(b,&current,deadline)||current.serial!=b->tested_before.serial||!display_guard_same(&b->tested_before,&current))return -1;
    return configure(b,target,true,deadline);
}
DisplayProtocolBackend *display_protocol_backend_open(struct wl_display*d,int64_t deadline){
    DisplayProtocolBackend*b=calloc(1,sizeof *b);if(!b)return NULL;
    b->session=display_session_open(d,deadline,true);
    if(!b->session||b->session->version!=4){display_protocol_backend_close(b);return NULL;}
    return b;
}
void display_protocol_backend_close(DisplayProtocolBackend*b){if(b){if(b->pending)release_config(b->session,b->pending);display_session_close(b->session);free(b);}}
DisplayGuardBackend display_protocol_backend_api(DisplayProtocolBackend*b){
    return (DisplayGuardBackend){.context=b,.read=read_snapshot,.test=test_configuration,.apply=apply_configuration};
}
