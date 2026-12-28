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
static double folder_paint(uint64_t h){
 struct host*s=host(h);int ready=sangui_shm_begin(h);for(int i=0;ready==0&&i<3;i++){assert(wl_display_roundtrip(s->display)>=0);ready=sangui_shm_begin(h);}assert(ready==1);sangui_shm_fill(h,cfg_color(C_BG));
 double scale=.22;
 if(s->home_view>=1000||s->home_folder_anim_view>=1000){
   sangui_shm_home_folder_dim(h);sangui_shm_home_folder_begin(h);
   cairo_matrix_t m;cairo_get_matrix(s->cr,&m);scale=m.xx/s->scale;
   s->inside=true;s->px=(int)round(90+(190-90)*scale);s->py=(int)round(120+(155-120)*scale);
   sangui_shm_cursor_region(h,160,140,60,30,POINTER_HAND);
   if(s->home_view>=1000){
     assert(s->cursor_hit_count==1&&in_rect(s->px,s->py,s->cursor_hits[0].x,s->cursor_hits[0].y,s->cursor_hits[0].w,s->cursor_hits[0].h));
     assert(sangui_shm_home_hover(h,160,140,60,30)==1);

   }else assert(!s->cursor_hit_count&&!sangui_shm_home_hover(h,160,140,60,30));
   sangui_shm_rect(h,160,140,60,30,cfg_color(C_TEXT));sangui_shm_home_folder_end(h);
 }
 assert(!sangui_shm_present(h));
 if(s->home_view>=1000){assert(sangui_shm_home_folder_input_ready(h));s->click_x=s->px;s->click_y=s->py;assert(sangui_shm_home_folder_click(h,0)>=160&&sangui_shm_home_folder_click(h,0)<220);assert(sangui_shm_home_folder_click(h,1)>=140&&sangui_shm_home_folder_click(h,1)<170);}
 return scale;
}
static int folder_fixture(void){
 cfg_load();assert(!cfg_set_animation_style(MOTION_START,0));assert(!cfg_set_animation_style(MOTION_FOLDER,1));assert(!cfg_set_animation_ms(MOTION_FOLDER,220));
 struct host parent={.width=1920,.height=40};parent.outputs[0]=(struct output){.wl=(struct wl_output*)1,.name=5,.entered=true,.scale=1,.logical_h=1080};
 uint64_t h=open_layer(380,1,&parent,720,480);assert(h);struct host*s=host(h);assert(wl_display_roundtrip(s->display)>=0&&s->configured);
 s->pending=0;sangui_shm_home_folder_open(h,1000,90,120,1);assert(!sangui_shm_home_folder_input_ready(h));double initial=folder_paint(h);assert(initial>=.20&&initial<.5);
 assert(wl_display_roundtrip(s->display)>=0);double before=folder_paint(h);assert(before>=.20&&before<.9);
 home_view_set(s,0);double reversed=folder_paint(h);
 assert(fabs(reversed-before)<.20);
 assert(wl_display_roundtrip(s->display)>=0);
 double before_reopen=folder_paint(h);sangui_shm_home_folder_open(h,1000,90,120,1);double reopened=folder_paint(h);
 assert(fabs(reopened-before_reopen)<.20);
 uint64_t start=millis();while(s->home_folder_anim_view){assert(millis()-start<1000);int e=sangui_shm_poll(h,500);assert(!(e&CLOSED));if(e&REDRAW)folder_paint(h);}
 assert(!s->frame_callback&&s->home_view==1000);
 home_view_set(s,0);folder_paint(h);start=millis();
 while(s->home_folder_anim_view){assert(millis()-start<1000);int e=sangui_shm_poll(h,500);assert(!(e&CLOSED));if(e&REDRAW)folder_paint(h);}
 assert(!s->frame_callback&&s->home_view==0);
 uint64_t cpu=cpu_ns();start=millis();while(millis()-start<220){int e=sangui_shm_poll(h,40);assert(!(e&(CLOSED|REDRAW)));assert(!s->frame_callback);}
 printf("folder opening/close/reopen, cursor and hit mapping; settled idle CPU %.3f ms / %lu ms\n",(cpu_ns()-cpu)/1000000.0,(unsigned long)(millis()-start));
 assert(!cfg_set_animation_scheme(2));sangui_shm_home_folder_open(h,1000,90,120,1);assert(!s->home_folder_anim_view&&folder_paint(h)==1.0);home_view_set(s,0);assert(!s->home_folder_anim_view);
 assert(!cfg_set_animation_scheme(3));sangui_shm_home_folder_open(h,1000,90,120,1);assert(!s->home_folder_anim_view&&folder_paint(h)==1.0);home_view_set(s,0);assert(!s->home_folder_anim_view);
 sangui_shm_close(h);cfg_close();return 0;
}
int main(int argc,char**argv){
 if(argc==2&&!strcmp(argv[1],"pulse-protocol"))return pulse_protocol_fixture();
 if(argc==2&&!strcmp(argv[1],"protocol"))return protocol_fixture();
 if(argc==2&&!strcmp(argv[1],"protocol-live"))return live_fixture();
 if(argc==2&&!strcmp(argv[1],"protocol-folder"))return folder_fixture();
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
