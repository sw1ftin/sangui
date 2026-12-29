#include "display_snapshot.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
static DisplaySnapshot current;
int32_t sangui_shm_display_load(void){
    memset(&current,0,sizeof current);
    /* Never consume an inherited single-use Wayland fd for a second connection. */
    if(getenv("WAYLAND_SOCKET"))return -1;
    struct wl_display*d=wl_display_connect(NULL);if(!d)return -1;
    int result=display_snapshot_read(d,&current,600);
    wl_display_disconnect(d);return result;
}
int32_t sangui_shm_display_fixture(int32_t scenario){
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
