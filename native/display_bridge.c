#include "display_snapshot.h"
#include "display_process.h"
#include "display_session_internal.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sys/un.h>
static DisplaySnapshot current;
static bool fixture_active;
static DisplayProcess process={.fd=-1};
int32_t sangui_shm_display_load(void){
    if(process.fd>=0)return -1;
    fixture_active=false;
    memset(&current,0,sizeof current);
    /* Never consume an inherited single-use Wayland fd for a second connection. */
    if(getenv("WAYLAND_SOCKET"))return -1;
    int64_t now=display_session_now();if(now<0)return -1;
    struct wl_display*d=display_process_connect(getenv("XDG_RUNTIME_DIR"),getenv("WAYLAND_DISPLAY"),now+600);if(!d)return -1;
    int result=display_snapshot_read(d,&current,600);
    wl_display_disconnect(d);return result;
}
int32_t sangui_shm_display_fixture(int32_t scenario){
    if(process.fd>=0)return -1;fixture_active=true;
    memset(&current,0,sizeof current);
    if(scenario==2)return -1;
    current.version=4;current.serial=42;
    if(scenario==3)return 0;
    current.count=scenario==1?1:3;
    DisplayHead*a=&current.heads[0];
    snprintf(a->name,sizeof a->name,"eDP-1");snprintf(a->description,sizeof a->description,"Built-in display");
    a->enabled=true;a->x=0;a->y=0;a->scale=320;a->transform=0;a->current=0;a->adaptive_known=true;a->adaptive=1;
    a->mode_count=4;
    a->modes[0]=(DisplayMode){2560,1600,120000,true};a->modes[1]=(DisplayMode){2560,1600,60000,false};
    a->modes[2]=(DisplayMode){1920,1200,60000,false};a->modes[3]=(DisplayMode){1600,1000,59940,false};
    if(scenario==4){current.count=1;a->mode_count=12;for(int i=4;i<12;i++)a->modes[i]=(DisplayMode){1440-i*32,900-i*20,60000,false};}
    if(current.count==1)return 0;
    DisplayHead*b=&current.heads[1];
    snprintf(b->name,sizeof b->name,"DP-2");snprintf(b->description,sizeof b->description,"External display");
    b->enabled=true;b->x=-1920;b->y=80;b->scale=256;b->transform=0;b->current=0;b->adaptive_known=true;
    b->mode_count=3;b->modes[0]=(DisplayMode){1920,1080,180000,true};b->modes[1]=(DisplayMode){1920,1080,144000,false};b->modes[2]=(DisplayMode){1920,1080,60000,false};
    DisplayHead*c=&current.heads[2];
    snprintf(c->name,sizeof c->name,"HDMI-A-1");snprintf(c->description,sizeof c->description,"Disconnected from layout");
    c->current=-1;c->mode_count=1;c->modes[0]=(DisplayMode){1920,1080,60000,true};
    return 0;
}
int32_t sangui_shm_display_count(void){return current.count;}
int32_t sangui_shm_display_version(void){return (int32_t)current.version;}
int32_t sangui_shm_display_number(int32_t i,int32_t field){
    if(i<0||i>=current.count)return -1;DisplayHead*h=&current.heads[i];
    switch(field){case 0:return h->enabled;case 1:return h->x;case 2:return h->y;case 3:return h->scale;case 4:return h->transform;case 5:return h->current;case 6:return h->mode_count;case 7:return h->adaptive_known?h->adaptive:-1;default:return -1;}
}
int32_t sangui_shm_display_text(int32_t i,int32_t field,uint8_t*out,uint64_t capacity){
    if(i<0||i>=current.count||!out||!capacity)return 0;
    const char*s=field==0?current.heads[i].name:field==1?current.heads[i].description:"";
    size_t n=strlen(s);if(n>capacity)n=capacity;memcpy(out,s,n);return (int32_t)n;
}
int32_t sangui_shm_display_mode(int32_t i,int32_t m,int32_t field){
    if(i<0||i>=current.count||m<0||m>=current.heads[i].mode_count)return -1;
    DisplayMode*v=&current.heads[i].modes[m];
    switch(field){case 0:return v->width;case 1:return v->height;case 2:return v->mhz;case 3:return v->preferred;default:return -1;}
}

/* A one-shot snapshot is advisory only. Real authority belongs to the fresh,
 * persistent guardian handshake and its object-generation tokens. */
int32_t sangui_shm_display_edit_capable(void){
    if(getenv("WAYLAND_SOCKET")||process.fd>=0)return 0;
    char path[sizeof(((struct sockaddr_un*)0)->sun_path)];
    if(!fixture_active&&display_process_path(getenv("XDG_RUNTIME_DIR"),getenv("WAYLAND_DISPLAY"),path,sizeof path))return 0;
    DisplaySnapshot advisory=current;
    if(advisory.count<1||advisory.count>DISPLAY_HEAD_LIMIT)return 0;
    for(int i=0;i<advisory.count;i++)advisory.heads[i].token=(uint64_t)i+1;
    return display_guard_can_edit(&advisory);
}
int32_t sangui_shm_display_edit_open(void){
    if(fixture_active||!sangui_shm_display_edit_capable())return -1;
    DisplaySnapshot fresh;
    if(display_process_start(&process,&fresh))return -1;
    current=fresh;return 0;
}
int32_t sangui_shm_display_edit_valid(int32_t head,int32_t mode,int32_t scale,int32_t transform,int32_t x,int32_t y){
    if(process.fd<0||process.submitted||head<0||head>=current.count)return 0;
    const DisplayHead*h=&current.heads[head];
    if(mode<0||mode>=h->mode_count||!h->enabled)return 0;
    DisplayMode m=h->modes[mode];
    DisplayEdit e={.width=m.width,.height=m.height,.mhz=m.mhz,.scale=scale,.transform=transform,.x=x,.y=y};
    snprintf(e.connector,sizeof e.connector,"%s",h->name);
    DisplaySnapshot desired;
    return !display_guard_plan(&current,&e,&desired)&&!display_guard_same(&current,&desired);
}
int32_t sangui_shm_display_edit_submit(int32_t head,int32_t mode,int32_t scale,int32_t transform,int32_t x,int32_t y){
    return display_process_submit(&process,&current,head,mode,scale,transform,x,y);
}
/* Resolve the exact advertised tuple into a fresh guardian session. The
 * original UI snapshot must still describe the entire observed layout. */
static int display_bridge_reconcile(const DisplaySnapshot*advisory,const DisplaySnapshot*fresh,int head,int mode,int*out_head,int*out_mode){
    if(!advisory||!fresh||!out_head||!out_mode||advisory->count<1||advisory->count>DISPLAY_HEAD_LIMIT||fresh->count!=advisory->count||head<0||head>=advisory->count)return -1;
    if(mode<0||mode>=advisory->heads[head].mode_count)return -1;
    DisplaySnapshot mapped=*advisory;int selected=-1,selected_mode=-1;
    for(int i=0;i<mapped.count;i++){
        int found=-1;for(int j=0;j<fresh->count;j++)if(!strcmp(mapped.heads[i].name,fresh->heads[j].name)){if(found>=0)return -1;found=j;}
        if(found<0)return -1;mapped.heads[i].token=fresh->heads[found].token;
        if(i==head)selected=found;
    }
    if(!display_guard_same(&mapped,fresh)||selected<0)return -1;
    DisplayMode wanted=mapped.heads[head].modes[mode];
    for(int j=0;j<fresh->heads[selected].mode_count;j++){DisplayMode v=fresh->heads[selected].modes[j];if(v.width==wanted.width&&v.height==wanted.height&&v.mhz==wanted.mhz){if(selected_mode>=0)return -1;selected_mode=j;}}
    if(selected_mode<0)return -1;*out_head=selected;*out_mode=selected_mode;return 0;
}
int32_t sangui_shm_display_edit_submit_checked(int32_t head,int32_t mode,int32_t scale,int32_t transform,int32_t x,int32_t y){
    if(fixture_active||!sangui_shm_display_edit_capable())return -1;
    DisplaySnapshot fresh;int next_head,next_mode;
    if(display_process_start(&process,&fresh))return -1;
    if(display_bridge_reconcile(&current,&fresh,head,mode,&next_head,&next_mode)||display_process_submit(&process,&fresh,next_head,next_mode,scale,transform,x,y)){display_process_close(&process);return -1;}
    current=fresh;return 0;
}
int32_t sangui_shm_display_edit_status(void){return display_process_event(&process);}
uint64_t sangui_shm_display_edit_token(void){return process.token;}
uint64_t sangui_shm_display_edit_deadline(void){return process.deadline;}
uint64_t sangui_shm_display_edit_now(void){int64_t n=display_session_now();return n<0?UINT64_MAX:(uint64_t)n;}
int32_t sangui_shm_display_edit_decide(int32_t keep){return display_process_decide(&process,keep==1);}
int32_t sangui_shm_display_edit_pending(void){return display_process_pending(&process);}
void sangui_shm_display_edit_close(void){display_process_close(&process);}
int32_t sangui_shm_display_guardian_child(int32_t fd){return display_process_child(fd);}
