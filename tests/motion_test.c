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
static void nav_live_paint(uint64_t h){
 struct host*s=host(h);int result=sangui_shm_begin(h);assert(result>=0);if(!result){assert(s->frame_callback||s->waiting);return;}
 sangui_shm_fill(h,cfg_color(C_BG));sangui_shm_settings(h);assert(!sangui_shm_present(h));
}
static int nav_protocol_fixture(int scheme){
 cfg_load();assert(!cfg_set_animation_scheme(scheme)&&!cfg_set_animation_ms(MOTION_HOVER,120));
 struct host parent={.width=1920,.height=40};parent.outputs[0]=(struct output){.wl=(struct wl_output*)1,.name=5,.entered=true,.scale=1,.logical_h=1080};
 uint64_t h=open_layer(680,83,&parent,540,900);assert(h);struct host*s=host(h);assert(wl_display_roundtrip(s->display)>=0&&s->configured);
 /* The private server models layer transport; same real Settings renderer and event gate. */
 s->mode=3;s->settings_tab=SG_THEMES;s->pending=0;nav_live_paint(h);assert(!s->settings_nav_frames&&s->settings_nav_values[8]==260);
 assert(wl_display_roundtrip(s->display)>=0);s->pending=0;
 int x=settings_origin(s)+20+2*(560/settings_group_page_count(SG_APPEARANCE_GROUP))+20;assert(settings_nav_hit(s,x,84)==20200+SG_TRANSPARENCY);
 s->click_button=0x110;s->click_x=x;s->click_y=84;assert(sangui_shm_settings_event(h,CLICK)==1&&s->settings_tab==SG_TRANSPARENCY);
 nav_live_paint(h);int target=x-20;
 if(scheme<2)assert(s->settings_nav_frames&&s->settings_nav_values[8]<target);
 else assert(!s->settings_nav_frames&&s->settings_nav_values[8]==target);
 uint64_t start=millis();while(s->settings_nav_frames||s->frame_callback||s->animating){assert(millis()-start<800);int e=sangui_shm_poll(h,400);assert(!(e&CLOSED));assert(settings_nav_hit(s,x,84)==20200+SG_TRANSPARENCY);if(e&REDRAW)nav_live_paint(h);}
 assert(s->settings_nav_values[8]==target&&!s->frame_callback);s->pending=0;
 assert(wl_display_roundtrip(s->display)>=0);uint64_t idle=millis();while(millis()-idle<180){int e=sangui_shm_poll(h,30);assert(!(e&(CLOSED|REDRAW)));assert(!s->frame_callback);}
 sangui_shm_close(h);cfg_close();return 0;
}
static void dropdown_live_paint(uint64_t h){
 struct host*s=host(h);int result=sangui_shm_begin(h);assert(result>=0);if(!result){assert(s->frame_callback||s->waiting);return;}sangui_shm_fill(h,cfg_color(C_BG));
 int32_t info[6];if(sangui_shm_setting_popup_register(h,40,10,180,148,info,6)){
  assert(info[0]==SET_PRESET&&info[5]==(s->setting_dropdown!=0));
  sangui_shm_paint_group(h,-1);sangui_shm_rect(h,40,10,180,148,cfg_color(C_TEXT));sangui_shm_paint_group(h,sangui_shm_setting_alpha(h));
 }
 assert(!sangui_shm_present(h));
}
static void dropdown_until_idle(uint64_t h){
 struct host*s=host(h);uint64_t t=millis();while(s->dropdown_motion.active||s->frame_callback){
  assert(millis()-t<750);int e=sangui_shm_poll(h,500);assert(!(e&CLOSED));if(e&REDRAW)dropdown_live_paint(h);
 }
}
static int dropdown_protocol_fixture(int scheme){
 cfg_load();assert(!cfg_set_animation_scheme(scheme));assert(!cfg_set_animation_ms(MOTION_HOVER,120));
 struct host parent={.width=1920,.height=40};parent.outputs[0]=(struct output){.wl=(struct wl_output*)1,.name=5,.entered=true,.scale=1,.logical_h=1080};
 uint64_t h=open_layer(160,83,&parent,720,324);assert(h);struct host*s=host(h);assert(wl_display_roundtrip(s->display)>=0&&s->configured);
 /* The private server models layer transport. Exercise the same Settings paint/event and frame callback path on the configured surface. */
 s->mode=3;s->pending=0;setting_open_dropdown(s,SET_PRESET);dropdown_live_paint(h);
 assert(s->setting_dropdown_painted==SET_PRESET&&s->setting_popup_w==180&&s->setting_popup_h==148);
 if(scheme==3)assert(s->dropdown_motion.alpha==1&&!s->frame_callback);else assert(s->dropdown_motion.alpha<1&&s->frame_callback);
 dropdown_until_idle(h);s->pending=0;assert(s->setting_dropdown==SET_PRESET&&s->dropdown_motion.alpha==1&&!s->frame_callback);
 uint64_t idle=millis();while(millis()-idle<180){int e=sangui_shm_poll(h,30);assert(!(e&(CLOSED|REDRAW)));assert(!s->frame_callback);}
 s->keycode=3;assert(sangui_shm_settings_event(h,KEY)==0);assert(s->setting_dropdown_selected==1);
 s->keycode=1;(void)sangui_shm_settings_event(h,KEY);assert(!s->setting_dropdown&&cfg_effect_preset()==3);
 if(scheme!=3){assert(setting_popup_closing_hit(s,50,50));s->click_button=0x110;s->click_x=50;s->click_y=50;assert(!sangui_shm_settings_event(h,CLICK));}
 dropdown_live_paint(h);dropdown_until_idle(h);assert(!s->setting_dropdown_visual&&!s->frame_callback);assert(wl_display_roundtrip(s->display)>=0);sangui_shm_close(h);cfg_close();return 0;
}
static int dropdown_scroll_protocol_fixture(int scheme){
 cfg_load();assert(!cfg_set_animation_scheme(scheme));assert(!cfg_set_animation_ms(MOTION_HOVER,120));
 struct host parent={.width=1920,.height=40};parent.outputs[0]=(struct output){.wl=(struct wl_output*)1,.name=5,.entered=true,.scale=1,.logical_h=1080};
 uint64_t h=open_layer(160,83,&parent,720,324);assert(h);struct host*s=host(h);assert(wl_display_roundtrip(s->display)>=0&&s->configured);
 s->mode=3;s->pending=0;s->setting_dropdown=s->setting_dropdown_visual=SET_APP_ICON_THEME;s->icon_theme_hit_count=20;
 assert(sangui_shm_begin(h)==1);sangui_shm_fill(h,cfg_color(C_BG));int32_t info[6];assert(sangui_shm_setting_popup_register(h,40,10,180,148,info,6));assert(!sangui_shm_present(h));
 while(s->frame_callback){int e=sangui_shm_poll(h,500);assert(!(e&CLOSED));if(e&REDRAW){assert(sangui_shm_begin(h)==1);sangui_shm_fill(h,cfg_color(C_BG));sangui_shm_setting_popup_register(h,40,10,180,148,info,6);assert(!sangui_shm_present(h));}}
 s->pending=0;pointer_axis(s,NULL,0,WL_POINTER_AXIS_VERTICAL_SCROLL,wl_fixed_from_int(9));
 assert(s->setting_dropdown_scroll_active==(scheme<2));int previous=0,frames=0;uint64_t t=millis();
 do{if(sangui_shm_begin(h)==1){sangui_shm_fill(h,cfg_color(C_BG));assert(sangui_shm_setting_popup_register(h,40,10,180,148,info,6));assert(info[2]>=previous&&info[2]<=27);previous=info[2];frames++;assert(!sangui_shm_present(h));}
 if(s->frame_callback){int e=sangui_shm_poll(h,500);assert(!(e&CLOSED));}assert(millis()-t<750);
 }while(s->setting_dropdown_scroll_active||s->frame_callback);
 assert(previous==27&&frames>=1);if(scheme<2)assert(frames>=2);else assert(frames==1);
 s->pending=0;uint64_t idle=millis();while(millis()-idle<180){assert(!(sangui_shm_poll(h,30)&(CLOSED|REDRAW)));assert(!s->frame_callback);}
 pointer_axis_source(s,NULL,WL_POINTER_AXIS_SOURCE_FINGER);pointer_axis(s,NULL,0,WL_POINTER_AXIS_VERTICAL_SCROLL,wl_fixed_from_double(2.5));pointer_axis_frame(s,NULL);
 assert(!s->setting_dropdown_scroll_active&&fabs(s->setting_dropdown_scroll-29.5)<.01);sangui_shm_close(h);cfg_close();return 0;
}
static void dropdown_pixel_fixture(void){
 cfg_load();uint64_t h=sangui_shm_preview(480,380);assert(h);struct host*s=host(h);s->mode=3;
 s->setting_dropdown=s->setting_dropdown_visual=SET_APP_ICON_THEME;s->icon_theme_hit_count=20;
 int32_t info[6];assert(sangui_shm_setting_popup_register(h,40,10,180,148,info,6));assert(info[2]==0);
 pointer_axis(s,NULL,0,WL_POINTER_AXIS_VERTICAL_SCROLL,wl_fixed_from_int(9));
 assert(sangui_shm_setting_popup_register(h,40,10,180,148,info,6));assert(info[2]==27);
 assert(setting_popup_pick(s,50,42)==0&&setting_popup_pick(s,50,43)==1);
 s->keycode=3;for(int i=0;i<8;i++)assert(!sangui_shm_settings_event(h,KEY));
 assert(sangui_shm_setting_popup_register(h,40,10,180,148,info,6)&&info[3]==8);
 assert(info[2]>=8*28-(148-8-28)+28&&info[2]<=8*28);
 setting_cancel_dropdown(s);assert(!s->setting_dropdown_scroll_active);sangui_shm_close(h);cfg_close();
}
static void shared_axis_fixture(void){
 cfg_load();assert(!cfg_set_animation_scheme(0)&&!cfg_set_animation_style(MOTION_DRAG,1));
 struct clip_history history={0};clip_enable(&history,true);for(int i=0;i<12;i++){char text[32];int n=snprintf(text,sizeof text,"Fixture entry %d",i);assert(clip_add(&history,CLIP_TEXT,text,(size_t)n,100+i));}
 uint64_t h=sangui_shm_preview(360,300);assert(h);struct host*s=host(h);s->mode=72;uint32_t roles[7];shell_clip_roles(roles);s->clip_panel=clip_panel_open(&history,NULL,roles);assert(s->clip_panel);
 cairo_surface_t*surface=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,360,300);cairo_t*cr=cairo_create(surface);uint64_t t=millis();clip_panel_frame(s->clip_panel,cr,t,false);sangui_clip_paint((uintptr_t)s->clip_panel,360);uint64_t chosen=clip_panel_selected_id(s->clip_panel);
 pointer_axis_source(s,NULL,WL_POINTER_AXIS_SOURCE_FINGER);s->scroll_axis_y=2.5;s->pending=0;pointer_axis_frame(s,NULL);assert((s->pending&REDRAW)&&!s->scroll_axis_y&&!s->scroll_axis_source_valid&&!s->axis_direct);assert(clip_panel_selected_id(s->clip_panel)==chosen&&!clip_panel_animating(s->clip_panel,millis()));
 clip_panel_frame(s->clip_panel,cr,millis(),false);sangui_clip_paint((uintptr_t)s->clip_panel,360);
 pointer_axis_source(s,NULL,WL_POINTER_AXIS_SOURCE_WHEEL);s->scroll_axis_y=10;s->pending=0;pointer_axis_frame(s,NULL);assert((s->pending&REDRAW)&&clip_panel_animating(s->clip_panel,millis()));
 clip_panel_close(s->clip_panel);s->clip_panel=NULL;clip_clear(&history);cairo_destroy(cr);cairo_surface_destroy(surface);
 s->mode=3;s->setting_dropdown=s->setting_dropdown_visual=SET_APP_ICON_THEME;s->icon_theme_hit_count=20;int32_t info[6];assert(sangui_shm_setting_popup_register(h,40,10,180,148,info,6));
 pointer_axis_source(s,NULL,WL_POINTER_AXIS_SOURCE_FINGER);s->scroll_axis_y=10;s->dropdown_axis_delta=2.5;pointer_axis_frame(s,NULL);assert(fabs(s->setting_dropdown_scroll-2.5)<.01&&!s->scroll_axis_y&&!s->dropdown_axis_delta&&!s->scroll_axis_source_valid&&!s->axis_direct);
 sangui_shm_close(h);cfg_close();puts("PASS: shared v5 axis frames isolate clipboard wheel/finger and Settings direct scroll");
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
static double launcher_scroll_position(struct host*s,int kind){return kind==1?s->start_scroll:kind==2?s->home_scroll_position:kind==6?s->widget_scroll_position:s->runner_scroll;}
static bool launcher_scroll_active(struct host*s,int kind){return kind==1?s->start_scroll_active:kind==2?s->home_scroll_active:kind==6?s->widget_scroll_active:s->runner_scroll_active;}
static void launcher_scroll_paint(uint64_t h,int kind){
 struct host*s=host(h);assert(sangui_shm_begin(h)==1);if(kind==1){int32_t meta[6];sangui_shm_start_grid_meta(h,meta,6);}else if(kind==2)sangui_shm_home_scroll_sample(h,240);else if(kind==6){int32_t meta[5];sangui_shm_designer_geometry(h,meta,5);}else runner_scroll_tick(s);
 int offset=(int)lround(launcher_scroll_position(s,kind));sangui_shm_fill(h,cfg_color(C_BG));sangui_shm_rect(h,10+offset,20,10,10,0xff00ff);assert(sangui_shm_present(h)==0);
}
static void launcher_scroll_until(uint64_t h,int kind,double wanted){
 struct host*s=host(h);uint64_t deadline=millis()+1000;
 while(fabs(launcher_scroll_position(s,kind)-wanted)>.0001||launcher_scroll_active(s,kind)){assert(millis()<deadline);int events=sangui_shm_poll(h,250);assert(!(events&CLOSED));if(events&REDRAW)launcher_scroll_paint(h,kind);}
 if(s->pending&REDRAW){s->pending&=~REDRAW;launcher_scroll_paint(h,kind);}assert(!s->frame_callback);
}
static int launcher_scroll_protocol_fixture(int kind,int scheme){
 assert(kind>=1&&kind<=6);cfg_load();assert(cfg_set_animation_scheme(scheme)==0&&cfg_set_animation_ms(MOTION_HOVER,140)==0);
 if(kind>=3&&kind<=5)assert(cfg_set_runner_position(kind==4?RUNNER_BOTTOM:kind==5?RUNNER_TOP:RUNNER_CENTER)==0);
 struct host parent={.width=1920,.height=40};parent.outputs[0]=(struct output){.wl=(struct wl_output*)1,.name=5,.entered=true,.scale=1,.logical_h=1080};
 uint64_t h=open_layer(kind==6?332:132,kind==6?83:kind>=3?2:1,&parent,720,kind==6?680:332);assert(h);struct host*s=host(h);
 if(kind>=3&&kind<=5)assert(sangui_shm_runner_finish(h,kind==4?ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM:kind==5?ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP:0,0,0,0));
 assert(wl_display_roundtrip(s->display)>=0&&s->configured&&s->pointer&&wl_proxy_get_version((struct wl_proxy*)s->pointer)>=5);
 if(kind==1){s->home_view=-1;s->result_count=50;s->entry_focus=false;}
 else if(kind==2){s->home_view=0;s->home_scroll_limit=240;}
 else if(kind==6){s->mode=3;s->settings_tab=SG_PANEL;}
 else {g_strlcpy(s->query,"fixture",sizeof s->query);s->result_count=30;s->runner_capacity=7;s->runner_visual=s->height;}
 sangui_shm_preview_open(h,1000);s->pending=0;launcher_scroll_paint(h,kind);launcher_scroll_until(h,kind,30.);assert(wl_display_roundtrip(s->display)>=0);launcher_scroll_until(h,kind,31.25);assert(wl_display_roundtrip(s->display)>=0);launcher_scroll_until(h,kind,31.625);
 uint64_t idle=millis();while(millis()-idle<180){int events=sangui_shm_poll(h,30);assert(!(events&(CLOSED|REDRAW)));assert(!s->frame_callback);}assert(!launcher_scroll_active(s,kind));
 s->result_count=0;puts("PASS: live Start/Quick Run continuous wheel, direct finger, fractional terminal, no idle callbacks");sangui_shm_close(h);cfg_close();return 0;
}
int main(int argc,char**argv){
 if(argc==2&&!strcmp(argv[1],"shared-axis")){shared_axis_fixture();return 0;}
 if(argc==3&&!strcmp(argv[1],"dropdown-scroll-protocol"))return dropdown_scroll_protocol_fixture(atoi(argv[2]));
 if(argc==2&&!strcmp(argv[1],"dropdown-pixels")){dropdown_pixel_fixture();return 0;}
 if(argc==3&&!strcmp(argv[1],"dropdown-protocol"))return dropdown_protocol_fixture(atoi(argv[2]));
 if(argc==3&&!strcmp(argv[1],"nav-protocol"))return nav_protocol_fixture(atoi(argv[2]));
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
