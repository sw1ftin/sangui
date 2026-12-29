#include "../native/host.c"
#include <assert.h>
#include <glib/gstdio.h>
int main(void){
 char*root=g_dir_make_tmp("sangui-tray-scroll-XXXXXX",NULL);assert(root);g_setenv("XDG_CONFIG_HOME",root,1);cfg_load();
 uint64_t h=sangui_shm_preview(220,176);assert(h);struct host*s=host(h);sangui_shm_mode(h,4);tray_menu_preview_count(32);s->inside=true;s->px=44;s->py=7;
 int32_t state[8];sangui_shm_popup_state(h,4,state,8);assert(state[0]==32&&state[1]==0&&s->tray_scroll_valid&&tray_menu_pick(s,44,7)==0);
 tray_scroll_move(s,31,100,100,true);assert(!s->tray_scroll_valid&&s->tray_scroll==31);
 sangui_shm_popup_state(h,4,state,8);assert(state[1]==31&&tray_menu_pick(s,44,7)==1&&tray_menu_pick(s,44,5)<0);
 tray_scroll_move(s,37,110,100,false);assert(s->tray_scroll_active);tray_scroll_tick(s,160,100);assert(s->tray_scroll>31&&s->tray_scroll<68);
 tray_scroll_tick(s,210,100);assert(!s->tray_scroll_active&&s->tray_scroll==68);
 tray_scroll_move(s,9999,220,100,true);sangui_shm_popup_state(h,4,state,8);assert(s->tray_scroll==tray_scroll_content(s)-tray_scroll_viewport(s)&&state[1]>300);
 s->selected=0;s->keycode=3;sangui_shm_tray_menu_event(h,KEY);assert(s->selected==1&&s->tray_scroll==26);
 sangui_shm_popup_state(h,4,state,8);assert(tray_menu_pick(s,44,7)==1);
 s->px=44;s->py=7;pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_PRESSED);assert(s->tray_menu_pressed);
 pointer_axis(s,NULL,0,WL_POINTER_AXIS_VERTICAL_SCROLL,wl_fixed_from_int(18));assert(s->tray_scroll==44&&!s->tray_menu_pressed&&!s->tray_scroll_valid);
 pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_RELEASED);assert(!(s->pending&CLICK));
 sangui_shm_popup_state(h,4,state,8);pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_PRESSED);pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_RELEASED);assert(s->pending&CLICK);s->pending&=~CLICK;
 s->tray_axis=10;pointer_axis_source(s,NULL,WL_POINTER_AXIS_SOURCE_WHEEL);pointer_axis_frame(s,NULL);assert(s->tray_scroll==74);
 s->tray_axis=15;pointer_axis_source(s,NULL,WL_POINTER_AXIS_SOURCE_FINGER);pointer_axis_frame(s,NULL);assert(s->tray_scroll==89);
 tray_overflow_preview_count(22);sangui_shm_mode(h,6);s->width=80;s->height=112;sangui_shm_popup_state(h,6,state,8);assert(state[0]==22&&state[3]==0&&overflow_slot(s,8,8)==0);
 tray_scroll_move(s,45,300,100,true);sangui_shm_popup_state(h,6,state,8);assert(state[3]==45&&overflow_slot(s,8,8)==2&&overflow_slot(s,40,40)==5&&overflow_slot(s,40,104)<0);
 s->selected=20;s->keycode=3;sangui_shm_tray_overflow_event(h,KEY);sangui_shm_popup_state(h,6,state,8);assert(state[3]==256&&s->selected==21&&overflow_slot(s,40,96)==21);
 tray_close();sangui_shm_close(h);cfg_close();char*dir=g_build_filename(root,"sangui",NULL),*file=g_build_filename(dir,"config.ini",NULL);g_remove(file);g_rmdir(dir);g_rmdir(root);g_free(file);g_free(dir);g_free(root);
 puts("PASS: variable-height tray menu and hidden icon grid continuous pixels, clipping, eased wheel/direct touch, keyboard reveal and bounded end");
}
