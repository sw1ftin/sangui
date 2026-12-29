#include "../native/host.c"
#include <assert.h>
#include <glib/gstdio.h>
static void press(struct host*s,uint32_t state){pointer_button(s,NULL,0,0,0x110,state);}
int main(void){
 char*root=g_dir_make_tmp("sangui-agent-scroll-XXXXXX",NULL);assert(root);g_setenv("XDG_CONFIG_HOME",root,1);cfg_load();
 uint64_t h=sangui_shm_preview(360,700);assert(h);struct host*s=host(h);sangui_shm_mode(h,71);s->inside=true;s->px=120;s->py=230;
 sangui_shm_agent_scroll_area(h,200,600);s->agent_pressed=true;
 pointer_axis(s,NULL,0,WL_POINTER_AXIS_VERTICAL_SCROLL,wl_fixed_from_double(12.5));uint64_t e=sangui_shm_editor_input(h);assert((e>>32)==29&&(int16_t)(e>>16)==13&&!s->agent_pressed);
 s->agent_axis=10;pointer_axis_source(s,NULL,WL_POINTER_AXIS_SOURCE_WHEEL);pointer_axis_frame(s,NULL);e=sangui_shm_editor_input(h);assert((e>>32)==28&&(int16_t)(e>>16)==30&&!s->agent_axis);
 s->agent_axis=15;pointer_axis_source(s,NULL,WL_POINTER_AXIS_SOURCE_FINGER);pointer_axis_frame(s,NULL);e=sangui_shm_editor_input(h);assert((e>>32)==29&&(int16_t)(e>>16)==15);
 s->py=190;pointer_axis(s,NULL,0,WL_POINTER_AXIS_VERTICAL_SCROLL,wl_fixed_from_int(20));assert(!sangui_shm_editor_input(h));s->py=230;
 sangui_shm_agent_scroll_area(h,0,0);pointer_axis(s,NULL,0,WL_POINTER_AXIS_VERTICAL_SCROLL,wl_fixed_from_int(20));assert(!sangui_shm_editor_input(h));
 assert(sangui_shm_begin(h)==1);sangui_shm_agent_fill(h,0,cfg_color(C_BG),42);sangui_shm_cursor_region(h,16,210,320,34,POINTER_HAND);assert(sangui_shm_present(h)==0);
 press(s,WL_POINTER_BUTTON_STATE_PRESSED);assert(s->agent_pressed&&s->agent_press_revision==42);
 assert(sangui_shm_begin(h)==1);sangui_shm_agent_fill(h,0,cfg_color(C_BG),43);sangui_shm_cursor_region(h,16,210,320,34,POINTER_HAND);assert(sangui_shm_present(h)==0);
 press(s,WL_POINTER_BUTTON_STATE_RELEASED);assert(!sangui_shm_editor_input(h));
 press(s,WL_POINTER_BUTTON_STATE_PRESSED);press(s,WL_POINTER_BUTTON_STATE_RELEASED);assert((sangui_shm_editor_input(h)>>32)==26);
 sangui_shm_agent_scroll_frames(h,1);assert(s->agent_scroll_frames);sangui_shm_agent_scroll_frames(h,0);assert(!s->agent_scroll_frames);
 sangui_shm_close(h);cfg_close();char*dir=g_build_filename(root,"sangui",NULL),*file=g_build_filename(dir,"config.ini",NULL);g_remove(file);g_rmdir(dir);g_rmdir(root);g_free(file);g_free(dir);g_free(root);
 puts("PASS: Agent Hub ordered wheel/finger pixel input, scroll-region clipping, no cross-paint click and no idle frame demand");
}
