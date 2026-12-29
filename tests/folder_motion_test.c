/* Private compositor fixture: production Cairo folder transform and callback state. */
#include "../native/host.c"
#include <assert.h>

static void folder_paint(uint64_t h){
 struct host*s=host(h);assert(sangui_shm_begin(h)==1);
 sangui_shm_fill(h,cfg_color(C_BG));
 sangui_shm_home_round(h,36,64,76,76,9,C_CARD,0);
 sangui_shm_home_round(h,36,64,76,76,9,C_LINE,1);
 if(s->home_view>=1000||sangui_shm_home_folder_anim(h)>=1000){
   sangui_shm_home_folder_dim(h);sangui_shm_home_folder_begin(h);
   sangui_shm_home_round(h,92,76,296,216,12,C_CARD,0);
   sangui_shm_home_round(h,92,76,296,216,12,C_LINE,1);
   /* Probe color inside the same transformed card; it is not shown in the UI. */
   sangui_shm_rect(h,145,116,60,40,0xff00ff);
   sangui_shm_home_round(h,245,116,60,40,6,C_SELECTED,0);
   sangui_shm_home_folder_end(h);
 }
 assert(!sangui_shm_present(h));
}
static void until_settled(uint64_t h){
 struct host*s=host(h);uint64_t deadline=millis()+1000;
 while(s->animating||s->frame_callback){
   assert(millis()<deadline);int events=sangui_shm_poll(h,250);assert(!(events&CLOSED));
   if(events&REDRAW)folder_paint(h);
 }
 if(s->pending&REDRAW){s->pending&=~REDRAW;folder_paint(h);}
 assert(!s->frame_callback&&!s->animating&&!sangui_shm_home_folder_anim(h));
}
static void verify_idle(uint64_t h){
 struct host*s=host(h);s->pending=0;assert(wl_display_roundtrip(s->display)>=0);
 uint64_t start=millis();while(millis()-start<180){int events=sangui_shm_poll(h,30);assert(!(events&(CLOSED|REDRAW)));assert(!s->frame_callback);}
}
int main(int argc,char**argv){
 assert(argc==2);int scheme=atoi(argv[1]);cfg_load();
 assert(!cfg_set_animation_scheme(scheme)&&!cfg_set_animation_ms(MOTION_FOLDER,180));
 struct host parent={.width=1920,.height=40};parent.outputs[0]=(struct output){.wl=(struct wl_output*)1,.name=5,.entered=true,.scale=1,.logical_h=1080};
 uint64_t h=open_layer(380,1,&parent,720,480);assert(h);struct host*s=host(h);
 assert(wl_display_roundtrip(s->display)>=0&&s->configured);
 s->home_view=0;s->entry_focus=false;sangui_shm_preview_open(h,1000);s->pending=0;folder_paint(h);verify_idle(h);
 sangui_shm_home_folder_open(h,1000,74,102,1);assert(s->home_view==1000);
 assert((sangui_shm_home_folder_anim(h)>=1000)==(scheme<2));s->pending=0;folder_paint(h);until_settled(h);verify_idle(h);
 assert(s->home_view==1000);
 home_view_set(s,0);assert((sangui_shm_home_folder_anim(h)>=1000)==(scheme<2));s->pending=0;folder_paint(h);until_settled(h);verify_idle(h);
 assert(s->home_view==0&&s->home_focus==1);sangui_shm_close(h);cfg_close();
 puts("PASS: actual folder state opens/closes, focus restored, no idle frame demand");return 0;
}
