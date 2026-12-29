#include "../native/host.c"
#include <assert.h>
#include <glib/gstdio.h>
int main(void){
 char*root=g_dir_make_tmp("sangui-quick-settings-XXXXXX",NULL);assert(root);g_setenv("XDG_CONFIG_HOME",root,TRUE);cfg_load();
 int a=cfg_add_instance(M_CONTROLS,2,0),b=cfg_add_instance(M_CONTROLS,2,0);assert(a>=10000&&b>=10000&&a!=b);
 assert(setting_options(SET_WIDGET_CONTROLS)==3&&cfg_instance_option(a)==0&&cfg_instance_option(b)==0);
 assert(!setting_write(SET_WIDGET_CONTROLS,a,1,1)&&!setting_write(SET_WIDGET_CONTROLS,b,2,1));assert(setting_write(SET_WIDGET_CONTROLS,a,3,1)<0);cfg_close();cfg_load();
 assert(cfg_instance_option(a)==1&&cfg_instance_option(b)==2);
 uint64_t h=sangui_shm_preview(480,40);assert(h);struct host*s=host(h);s->mode=0;
 s->module_count=2;s->module_id[0]=s->module_id[1]=M_CONTROLS;s->module_instance[0]=a;s->module_instance[1]=b;s->module_x[0]=10;s->module_w[0]=214;s->module_x[1]=240;s->module_w[1]=110;
 s->press_y=s->click_y=20;s->click_button=0x110;s->press_x=s->click_x=20;uint64_t hit=sangui_shm_cc_panel_hit(h);assert((hit>>48)==1&&((hit>>32)&65535)==214&&(uint32_t)hit==10);
 s->press_x=s->click_x=250;hit=sangui_shm_cc_panel_hit(h);assert((hit>>48)==2&&((hit>>32)&65535)==110);
 s->press_x=20;assert(!sangui_shm_cc_panel_hit(h));sangui_shm_close(h);
 h=sangui_shm_preview(324,286);assert(h);s=host(h);sangui_shm_mode(h,83);sangui_shm_cc_render_token(h,1);sangui_shm_cc_back_set(h,1);sangui_shm_cursor_region(h,10,5,32,38,POINTER_HAND);
 sangui_shm_cc_cursor_clip(h,48,230);sangui_shm_cursor_region(h,10,24,80,40,POINTER_HAND);sangui_shm_cc_cursor_clip(h,0,0);assert(s->cursor_hits[1].y==48&&s->cursor_hits[1].h==16);
 sangui_shm_cc_cursor_clip_rect(h,14,48,296,180);sangui_shm_cursor_region(h,4,50,30,30,POINTER_HAND);sangui_shm_cc_cursor_clip(h,0,0);assert(s->cursor_hits[2].x==14&&s->cursor_hits[2].w==20);
 sangui_shm_cc_gesture_fixture(h,1,20,20);sangui_shm_cc_gesture_fixture(h,2,20,20);assert(sangui_shm_cc_back_hit(h)==1&&!sangui_shm_cc_back_hit(h));
 sangui_shm_cc_gesture_fixture(h,1,20,20);sangui_shm_cc_gesture_fixture(h,2,60,20);assert(!sangui_shm_cc_back_hit(h));
 pointer_axis(s,NULL,0,WL_POINTER_AXIS_VERTICAL_SCROLL,wl_fixed_from_int(9));assert(sangui_shm_cc_scroll_pixels(h)==27&&sangui_shm_cc_scroll_pixels(h)==0);
 pointer_axis(s,NULL,0,WL_POINTER_AXIS_HORIZONTAL_SCROLL,wl_fixed_from_int(9));assert(sangui_shm_cc_scroll_desk(h)==27&&sangui_shm_cc_scroll_desk(h)==0);
 pointer_axis(s,NULL,0,WL_POINTER_AXIS_HORIZONTAL_SCROLL,wl_fixed_from_int(9));assert(sangui_shm_cc_scroll_pixels(h)==0&&sangui_shm_cc_scroll_desk(h)==0);
 assert(sangui_shm_cc_night_state()==-1);sangui_shm_close(h);cfg_close();
 char*dir=g_build_filename(root,"sangui",NULL),*path=g_build_filename(dir,"config.ini",NULL);g_remove(path);g_rmdir(dir);g_rmdir(root);g_free(path);g_free(dir);g_free(root);
 g_print("PASS: native per-instance quick controls mode persistence, exact module and Back input, pixel scroll, unavailable gamma\n");
}
