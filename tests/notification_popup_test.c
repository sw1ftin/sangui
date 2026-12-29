#include "../native/host.c"
#include <assert.h>
#include <glib/gstdio.h>
int main(void){
 char*root=g_dir_make_tmp("sangui-notice-popup-XXXXXX",NULL);assert(root);g_setenv("XDG_CONFIG_HOME",root,1);cfg_load();assert(cfg_notification_bell_left());
 uint64_t bar=sangui_shm_preview(1280,40);assert(bar);struct host*p=host(bar);p->mode=0;p->module_count=1;p->module_id[0]=M_CLOCK;p->module_x[0]=1040;p->module_w[0]=108;p->click_button=0x110;p->click_x=1058;p->click_y=20;
 assert(sangui_shm_panel_click(bar)==80&&p->popup_x==1058);p->click_x=1112;assert(sangui_shm_panel_click(bar)==74&&p->popup_x==1112);
 uint64_t center=sangui_shm_preview(400,526);assert(center);struct host*s=host(center);s->mode=80;s->menu=true;s->inside=s->focused=true;s->hover_zone=-1;
 sangui_shm_cursor_region(center,20,20,80,32,POINTER_HAND);
 pointer_leave(p,NULL,0,NULL);key_leave(s,NULL,0,NULL);assert(!(s->pending&CLOSED));
 pointer_enter(s,NULL,25,NULL,wl_fixed_from_int(40),wl_fixed_from_int(30));assert(s->inside&&!(s->pending&CLOSED));
 pointer_motion(s,NULL,0,wl_fixed_from_int(42),wl_fixed_from_int(30));s->pending=0;
 pointer_motion(s,NULL,0,wl_fixed_from_int(43),wl_fixed_from_int(30));assert(!s->pending);
 pointer_leave(s,NULL,0,NULL);assert(!(s->pending&CLOSED));grab_cleared(s,NULL);assert(s->pending&CLOSED);
 /* Ordered wheel and finger source; clipped previous control cannot intercept header. */
 s->inside=true;s->px=200;s->py=100;s->notice_head=s->notice_tail=0;s->pointer_pressed=true;
 pointer_axis(s,NULL,0,WL_POINTER_AXIS_VERTICAL_SCROLL,wl_fixed_from_double(12.5));int32_t e[3];assert(sangui_shm_notice_pointer(center,e,3)&&e[0]==7&&!s->pointer_pressed);assert(sangui_shm_notice_pointer(center,e,3)&&e[0]==9&&e[1]==13);
 s->notice_axis=10;pointer_axis_source(s,NULL,WL_POINTER_AXIS_SOURCE_WHEEL);pointer_axis_frame(s,NULL);assert(sangui_shm_notice_pointer(center,e,3)&&e[0]==8&&e[1]==30);assert(!s->notice_axis);
 s->notice_axis=15;pointer_axis_source(s,NULL,WL_POINTER_AXIS_SOURCE_FINGER);pointer_axis_frame(s,NULL);assert(sangui_shm_notice_pointer(center,e,3)&&e[0]==9&&e[1]==15);
 s->py=32;pointer_axis(s,NULL,0,WL_POINTER_AXIS_VERTICAL_SCROLL,wl_fixed_from_int(20));assert(!sangui_shm_notice_pointer(center,e,3));
 s->cursor_hit_count=0;sangui_shm_cc_cursor_clip_rect(center,0,68,400,400);sangui_shm_cursor_region(center,20,45,80,30,POINTER_HAND);assert(s->cursor_hit_count==1&&s->cursor_hits[0].y==68&&s->cursor_hits[0].h==7);sangui_shm_cc_cursor_clip(center,0,0);
 s->pending=0;s->xkb=xkb_context_new(XKB_CONTEXT_NO_FLAGS);struct xkb_rule_names rules={.layout="us"};s->keymap=xkb_keymap_new_from_names(s->xkb,&rules,XKB_KEYMAP_COMPILE_NO_FLAGS);s->keys=xkb_state_new(s->keymap);key_event(s,NULL,0,0,1,WL_KEYBOARD_KEY_STATE_PRESSED);assert(s->pending&CLOSED);
 sangui_shm_close(center);sangui_shm_close(bar);cfg_close();
 char*dir=g_build_filename(root,"sangui",NULL),*file=g_build_filename(dir,"config.ini",NULL);assert(g_mkdir_with_parents(dir,0700)==0&&g_file_set_contents(file,"[notifications]\nbell-side=right\n",-1,NULL));cfg_load();assert(!cfg_notification_bell_left());cfg_close();g_remove(file);g_rmdir(dir);g_rmdir(root);g_free(file);g_free(dir);g_free(root);
 puts("PASS: default left bell and separate clock hit, pointer transfer/no idle hover redraw, outside focus-grab and Esc dismissal, explicit right-side preference");
}
