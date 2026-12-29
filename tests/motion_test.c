#include "../native/host.c"
#include <assert.h>
#include <sys/resource.h>
#include <glib/gstdio.h>
static uint64_t cpu_ns(void){struct timespec t;clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&t);return (uint64_t)t.tv_sec*1000000000+t.tv_nsec;}
static void paint(uint64_t h,int age){sangui_shm_preview_open(h,age);assert(sangui_shm_begin(h)==1);sangui_shm_fill(h,cfg_color(C_BG));sangui_shm_rect(h,18,18,40,20,cfg_color(C_TEXT));assert(!sangui_shm_present(h));}
static int protocol_fixture(void){
 cfg_load();struct host parent={.width=1920,.height=40};parent.outputs[0]=(struct output){.wl=(struct wl_output*)1,.name=5,.entered=true,.scale=1,.logical_h=1080};
 uint64_t h=open_layer(380,1,&parent,720,480);assert(h);struct host*s=host(h);assert(wl_display_roundtrip(s->display)>=0&&s->configured);
 const int ages[]={0,55,110};for(int i=0;i<3;i++){paint(h,ages[i]);assert(wl_display_roundtrip(s->display)>=0);}
 assert(!s->open_animating&&!s->open_offset&&!s->frame_callback);sangui_shm_close(h);cfg_close();return 0;
}
static void live_paint(uint64_t h){assert(sangui_shm_begin(h)==1);sangui_shm_fill(h,cfg_color(C_BG));sangui_shm_rect(h,18,18,40,20,cfg_color(C_TEXT));assert(!sangui_shm_present(h));}
static void live_until_idle(uint64_t h){struct host*s=host(h);uint64_t t=millis();while(s->open_animating){assert(millis()-t<750);int e=sangui_shm_poll(h,500);assert(!(e&CLOSED));if(e&REDRAW)live_paint(h);}assert(!s->frame_callback);}
static int live_fixture(void){
 cfg_load();struct host parent={.width=1920,.height=40};parent.outputs[0]=(struct output){.wl=(struct wl_output*)1,.name=5,.entered=true,.scale=1,.logical_h=1080};
 uint64_t h=open_layer(380,1,&parent,720,480);assert(h);struct host*s=host(h);assert(wl_display_roundtrip(s->display)>=0&&s->configured);
 s->pending=0;live_paint(h);assert(s->open_offset==10&&s->open_animating);live_until_idle(h);assert(s->open_offset==0&&s->open_alpha==1);
 uint64_t cpu=cpu_ns(),idle=millis();while(millis()-idle<220){int e=sangui_shm_poll(h,40);assert(!(e&(CLOSED|REDRAW)));assert(!s->frame_callback);}
 printf("settled idle CPU %.3f ms / %lu ms\n",(cpu_ns()-cpu)/1000000.0,(unsigned long)(millis()-idle));
 assert(sangui_shm_launcher_dismiss(h)==1&&s->launcher_closing&&!s->focused&&!s->inside);
 live_until_idle(h);assert(sangui_shm_launcher_done(h)&&s->open_alpha==0);sangui_shm_close(h);cfg_close();return 0;
}
static int pulse_protocol_fixture(void){
 cfg_load();struct host parent={.width=1920,.height=40};parent.outputs[0]=(struct output){.wl=(struct wl_output*)1,.name=5,.entered=true,.scale=1,.logical_h=1080};
 uint64_t h=open_layer(160,83,&parent,720,324);assert(h);struct host*s=host(h);assert(wl_display_roundtrip(s->display)>=0&&s->configured);
 const int heights[]={160,240,320};
 for(int i=0;i<3;i++){
  assert(s->width==324&&s->height==heights[i]);sangui_shm_cc_motion_frames(h,i<2);live_paint(h);assert(s->configured);
  if(i<2){sangui_shm_resize_popup(h,324,heights[i+1],720);assert(!s->configured);}
  assert(wl_display_roundtrip(s->display)>=0&&s->configured);assert(!s->frame_callback);
 }
 assert(!s->cc_frames);sangui_shm_close(h);cfg_close();return 0;
}
static void group_motion_paint(uint64_t h){
 int offset=sangui_shm_group_scroll_sample(h,240);assert(sangui_shm_begin(h)==1);sangui_shm_fill(h,cfg_color(C_BG));sangui_shm_rect(h,10+offset,20,10,10,0xff00ff);assert(sangui_shm_present(h)==0);
}
static void group_motion_until(uint64_t h,double wanted){
 struct host*s=host(h);uint64_t deadline=millis()+1000;
 while(fabs(s->group_scroll-wanted)>.0001||s->group_scroll_active){assert(millis()<deadline);int events=sangui_shm_poll(h,250);assert(!(events&CLOSED));if(events&REDRAW)group_motion_paint(h);}
 if(s->pending&REDRAW){s->pending&=~REDRAW;group_motion_paint(h);}
 assert(!s->frame_callback);
}
static int group_scroll_protocol_fixture(void){
 cfg_load();assert(cfg_set_animation_scheme(0)==0&&cfg_set_animation_ms(MOTION_HOVER,140)==0);
 struct host parent={.width=1920,.height=40};parent.outputs[0]=(struct output){.wl=(struct wl_output*)1,.name=5,.entered=true,.scale=1,.logical_h=1080};
 uint64_t h=open_layer(132,82,&parent,720,332);assert(h);struct host*s=host(h);assert(wl_display_roundtrip(s->display)>=0&&s->configured&&s->pointer&&wl_proxy_get_version((struct wl_proxy*)s->pointer)>=5);
 s->pending=0;group_motion_paint(h);group_motion_until(h,30.);assert(wl_display_roundtrip(s->display)>=0);group_motion_until(h,31.25);assert(wl_display_roundtrip(s->display)>=0);group_motion_until(h,31.625);
 uint64_t idle=millis();while(millis()-idle<180){int events=sangui_shm_poll(h,30);assert(!(events&(CLOSED|REDRAW)));assert(!s->frame_callback);}
 assert(!s->group_scroll_active);puts("PASS: live task preview wheel easing, direct finger and fractional terminal, no idle callbacks");sangui_shm_close(h);cfg_close();return 0;
}
static double launcher_scroll_position(struct host*s,int kind){return kind==1?s->start_scroll:kind==2?s->home_scroll_position:s->runner_scroll;}
static bool launcher_scroll_active(struct host*s,int kind){return kind==1?s->start_scroll_active:kind==2?s->home_scroll_active:s->runner_scroll_active;}
static void launcher_scroll_paint(uint64_t h,int kind){
 struct host*s=host(h);assert(sangui_shm_begin(h)==1);if(kind==1){int32_t meta[6];sangui_shm_start_grid_meta(h,meta,6);}else if(kind==2)sangui_shm_home_scroll_sample(h,240);else runner_scroll_tick(s);
 int offset=(int)lround(launcher_scroll_position(s,kind));sangui_shm_fill(h,cfg_color(C_BG));sangui_shm_rect(h,10+offset,20,10,10,0xff00ff);assert(sangui_shm_present(h)==0);
}
static void launcher_scroll_until(uint64_t h,int kind,double wanted){
 struct host*s=host(h);uint64_t deadline=millis()+1000;
 while(fabs(launcher_scroll_position(s,kind)-wanted)>.0001||launcher_scroll_active(s,kind)){assert(millis()<deadline);int events=sangui_shm_poll(h,250);assert(!(events&CLOSED));if(events&REDRAW)launcher_scroll_paint(h,kind);}
 if(s->pending&REDRAW){s->pending&=~REDRAW;launcher_scroll_paint(h,kind);}assert(!s->frame_callback);
}
static int launcher_scroll_protocol_fixture(int kind,int scheme){
 assert(kind>=1&&kind<=5);cfg_load();assert(cfg_set_animation_scheme(scheme)==0&&cfg_set_animation_ms(MOTION_HOVER,140)==0);
 if(kind>=3)assert(cfg_set_runner_position(kind==4?RUNNER_BOTTOM:kind==5?RUNNER_TOP:RUNNER_CENTER)==0);
 struct host parent={.width=1920,.height=40};parent.outputs[0]=(struct output){.wl=(struct wl_output*)1,.name=5,.entered=true,.scale=1,.logical_h=1080};
 uint64_t h=open_layer(132,kind>=3?2:1,&parent,720,332);assert(h);struct host*s=host(h);
 if(kind>=3)assert(sangui_shm_runner_finish(h,kind==4?ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM:kind==5?ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP:0,0,0,0));
 assert(wl_display_roundtrip(s->display)>=0&&s->configured&&s->pointer&&wl_proxy_get_version((struct wl_proxy*)s->pointer)>=5);
 if(kind==1){s->home_view=-1;s->result_count=50;s->entry_focus=false;}
 else if(kind==2){s->home_view=0;s->home_scroll_limit=240;}
 else {g_strlcpy(s->query,"fixture",sizeof s->query);s->result_count=30;s->runner_capacity=7;s->runner_visual=s->height;}
 sangui_shm_preview_open(h,1000);s->pending=0;launcher_scroll_paint(h,kind);launcher_scroll_until(h,kind,30.);assert(wl_display_roundtrip(s->display)>=0);launcher_scroll_until(h,kind,31.25);assert(wl_display_roundtrip(s->display)>=0);launcher_scroll_until(h,kind,31.625);
 uint64_t idle=millis();while(millis()-idle<180){int events=sangui_shm_poll(h,30);assert(!(events&(CLOSED|REDRAW)));assert(!s->frame_callback);}assert(!launcher_scroll_active(s,kind));
 s->result_count=0;puts("PASS: live Start/Quick Run continuous wheel, direct finger, fractional terminal, no idle callbacks");sangui_shm_close(h);cfg_close();return 0;
}
int main(int argc,char**argv){
 if(argc==4&&!strcmp(argv[1],"launcher-scroll-protocol"))return launcher_scroll_protocol_fixture(atoi(argv[2]),atoi(argv[3]));
 if(argc==2&&!strcmp(argv[1],"group-scroll-protocol"))return group_scroll_protocol_fixture();
 if(argc==2&&!strcmp(argv[1],"pulse-protocol"))return pulse_protocol_fixture();
 if(argc==2&&!strcmp(argv[1],"protocol"))return protocol_fixture();
 if(argc==2&&!strcmp(argv[1],"protocol-live"))return live_fixture();
 char*root=g_dir_make_tmp("sangui-motion-XXXXXX",NULL);assert(root);g_setenv("XDG_CONFIG_HOME",root,1);cfg_load();
 assert(cfg_animation_style(MOTION_START)==1&&cfg_animation_ms(MOTION_START)==110&&cfg_animation_enabled(MOTION_RUNNER_OPEN));
 assert(cfg_animation_style(MOTION_RUNNER_RESULTS)==1&&cfg_animation_ms(MOTION_RUNNER_RESULTS)==120);
 assert(cfg_set_animation_style(MOTION_RUNNER_RESULTS,2)<0&&cfg_set_animation_style(-1,0)<0);
 assert(!cfg_set_animation_ms(MOTION_HOVER,999)&&cfg_animation_ms(MOTION_HOVER)==300);assert(!cfg_set_animation_ms(MOTION_HOVER,100));
 uint64_t h=sangui_shm_preview(480,380);assert(h);sangui_shm_mode(h,1);struct host*s=host(h);s->inside=true;s->px=30;s->py=30;
 paint(h,0);assert(s->open_offset==10&&s->py==20);paint(h,55);assert(s->open_offset>0&&s->open_offset<10&&s->py==30-s->open_offset);paint(h,110);assert(!s->open_offset&&s->py==30&&!s->open_animating);
 assert(!cfg_set_animation_style(MOTION_START,2));paint(h,0);assert(!s->open_offset&&s->open_alpha<.36);paint(h,110);assert(s->open_alpha==1);
 cfg_toggle_motion();paint(h,0);assert(!s->open_offset&&s->open_alpha==1&&!s->open_animating);cfg_toggle_motion();
 assert(!cfg_set_animation_style(MOTION_START,1));
 for(int style=0;style<3;style++){assert(!cfg_set_animation_style(MOTION_START,style));uint64_t start=cpu_ns();for(int i=0;i<120;i++)paint(h,(i%12)*10);struct rusage usage;getrusage(RUSAGE_SELF,&usage);printf("start style %d: %.3f ms CPU/frame, peak RSS %ld KiB (synthetic Cairo)\n",style,(cpu_ns()-start)/120000000.0,usage.ru_maxrss);}
 assert(!cfg_set_animation_style(MOTION_START,1)&&!cfg_set_animation_ms(MOTION_START,120));sangui_shm_close(h);cfg_close();cfg_load();assert(cfg_animation_style(MOTION_START)==1&&cfg_animation_ms(MOTION_START)==120);
 assert(cfg_set_animation_scheme(-1)<0&&cfg_set_animation_scheme(4)<0);
 assert(cfg_set_animation_scheme(3)==0&&cfg_animation_scheme()==3);
 for(int c=0;c<MOTION_COUNT;c++)assert(!cfg_animation_enabled(c));
 assert(cfg_animation_ms(MOTION_START)==120);
 cfg_close();cfg_load();assert(cfg_animation_scheme()==3&&!cfg_animation_enabled(MOTION_START));
 assert(cfg_set_animation_scheme(2)==0&&cfg_animation_scheme()==2&&cfg_animation_ms(MOTION_START)==120);
 assert(cfg_animation_effective_ms(MOTION_START)==70&&!cfg_animation_enabled(MOTION_DRAG)&&cfg_animation_enabled(MOTION_HOVER));
 assert(cfg_set_animation_scheme(0)==0&&cfg_animation_enabled(MOTION_START)&&cfg_animation_effective_ms(MOTION_START)==120);
 cfg_toggle_motion();assert(cfg_animation_scheme()==3);assert(cfg_set_animation_scheme(1)==0&&cfg_motion()&&cfg_animation_scheme()==1);
 cfg_close();char*p=g_build_filename(root,"sangui","config.ini",NULL);g_remove(p);g_free(p);p=g_build_filename(root,"sangui",NULL);g_rmdir(p);g_free(p);g_rmdir(root);g_free(root);
 puts("PASS: configurable styles, duration bounds, persisted motion and logical hit offset through Start frames");
}
