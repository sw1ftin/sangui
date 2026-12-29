#include "ui.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>

extern uint32_t sangui_shm_cfg_builtin_color(int32_t,int32_t);
extern uint32_t sangui_shm_cfg_mix_color(uint32_t,uint32_t,uint32_t);
extern uint32_t sangui_shm_cfg_on_accent(uint32_t);
extern int32_t sangui_shm_workspace_ui_fixture(int32_t,uint8_t*,uint64_t);
extern void sangui_shm_workspace_ui_paint(uint64_t,const uint8_t*,uint64_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t);
extern int32_t sangui_shm_workspace_ui_target(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t);

uint32_t sangui_shm_color(int32_t r){
    if(r>=0&&r<7)return sangui_shm_cfg_builtin_color(0,r);
    if(r==7)return sangui_shm_cfg_mix_color(sangui_shm_color(2),sangui_shm_color(4),9);
    if(r==8)return sangui_shm_cfg_mix_color(sangui_shm_color(2),sangui_shm_color(3),20);
    if(r==9)return sangui_shm_cfg_on_accent(sangui_shm_color(3));
    return sangui_shm_color(6);
}
static cairo_t*ctx(uint64_t h){return (cairo_t*)(uintptr_t)h;}
void sangui_shm_start_clip(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t ht){cairo_save(ctx(h));cairo_rectangle(ctx(h),x,y,w,ht);cairo_clip(ctx(h));}
void sangui_shm_start_unclip(uint64_t h){cairo_restore(ctx(h));}
void sangui_shm_paint_round(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t ht,int32_t r2,uint32_t c){ui_fill(ctx(h),x,y,w,ht,r2/2.,c);}
void sangui_shm_paint_outline(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t ht,int32_t r2,int32_t l10,uint32_t c){ui_outline(ctx(h),x,y,w,ht,r2/2.,l10/10.,c);}
void sangui_shm_paint_fit(uint64_t h,const uint8_t*t,uint64_t n,int32_t x,int32_t y,int32_t w,int32_t ht,int32_t size,int32_t bold,uint32_t c){if(n>4095)return;char b[4096];memcpy(b,t,n);b[n]=0;ui_text_fit(ctx(h),b,x,y,w,ht,size,bold,c);}
void sangui_shm_paint_center(uint64_t h,const uint8_t*t,uint64_t n,int32_t x,int32_t y,int32_t w,int32_t ht,int32_t size,int32_t bold,uint32_t c){if(n>4095)return;char b[4096];memcpy(b,t,n);b[n]=0;ui_center(ctx(h),b,x,y,w,ht,size,bold,c);}
static void draw(const uint8_t*state,int n,int selection,int scale,int height,const char*path){
    cairo_surface_t*im=cairo_image_surface_create(CAIRO_FORMAT_RGB24,600*scale,height*scale);
    cairo_t*cr=cairo_create(im);cairo_scale(cr,scale,scale);
    ui_fill(cr,0,0,600,height,0,sangui_shm_color(0));
    // Native settings content area; fixture data only, no real configuration.
    ui_mark(cr,20,20,26,sangui_shm_color(3));ui_text(cr,"Sangui Settings",56,16,34,16,1,sangui_shm_color(4));
    ui_text(cr,"Workspace profiles · design preview",20,64,28,12,0,sangui_shm_color(5));
    sangui_shm_workspace_ui_paint((uintptr_t)cr,state,n,600,height,0,selection,-1,-1);
    assert(cairo_status(cr)==CAIRO_STATUS_SUCCESS);cairo_destroy(cr);
    cairo_surface_flush(im);
    const uint32_t*p=(const uint32_t*)cairo_image_surface_get_data(im);
    assert((p[0]&0xffffff)==sangui_shm_color(0));
    if(path)assert(cairo_surface_write_to_png(im,path)==CAIRO_STATUS_SUCCESS);
    cairo_surface_destroy(im);
}
int main(int argc,char**argv){
    uint8_t state[32768];int n=sangui_shm_workspace_ui_fixture(3,state,sizeof state);assert(n>0&&n<(int)sizeof state);
    assert(sangui_shm_workspace_ui_target(600,680,3,0,1,1,30,242)==102);
    assert(sangui_shm_workspace_ui_target(600,680,3,0,1,1,400,634)==0);
    assert(sangui_shm_workspace_ui_target(600,680,3,0,2,1,400,634)==1);
    assert(sangui_shm_workspace_ui_target(600,680,3,0,1,1,250,634)==3);
    assert(sangui_shm_workspace_ui_target(600,680,3,0,2,1,250,634)==3);
    draw(state,n,1,1,560,argc>1?argv[1]:NULL);
    draw(state,n,2,2,560,argc>2?argv[2]:NULL);
    draw(state,n,3,1,480,argc>3?argv[3]:NULL);
    n=sangui_shm_workspace_ui_fixture(0,state,sizeof state);assert(n>0);draw(state,n,0,1,560,argc>4?argv[4]:NULL);
    assert(sangui_shm_workspace_ui_target(600,680,0,0,0,0,30,150)==6);
    puts("workspace profiles native preview: actual Blood model, layout and action gating; no configuration changed");
}
