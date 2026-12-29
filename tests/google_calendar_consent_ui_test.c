#include "../native/host.c"
#include <assert.h>
#include <glib/gstdio.h>
static void press(struct host*s,uint32_t phase){pointer_button(s,NULL,0,0,0x110,phase);}
int main(void){
 char*root=g_dir_make_tmp("sangui-google-consent-XXXXXX",NULL);assert(root);g_setenv("HOME",root,1);g_setenv("XDG_CONFIG_HOME",root,1);cfg_load();
 uint64_t h=sangui_shm_preview(300,220);assert(h);struct host*s=host(h);sangui_shm_mode(h,74);s->inside=true;s->px=224;s->py=190;
 sangui_shm_agenda_edit_active(h,1);sangui_shm_agenda_remote_phase(h,3);uint64_t generation=s->agenda_remote_generation;
 editor_event(s,8);assert(sangui_shm_editor_input(h)==0);
 press(s,WL_POINTER_BUTTON_STATE_PRESSED);press(s,WL_POINTER_BUTTON_STATE_RELEASED);assert(!(s->pending&CLICK));
 assert(sangui_shm_begin(h)==1);sangui_shm_fill(h,cfg_color(C_BG));sangui_shm_cursor_region(h,160,176,128,32,POINTER_HAND);assert(sangui_shm_present(h)==0);assert(sangui_shm_agenda_remote_presented(h,3)&&sangui_shm_agenda_remote_ready(h,3));assert(s->agenda_remote_presented==generation);
 editor_event(s,8);assert((sangui_shm_editor_input(h)>>32)==8);
 press(s,WL_POINTER_BUTTON_STATE_PRESSED);press(s,WL_POINTER_BUTTON_STATE_RELEASED);assert(s->pending&CLICK);s->pending&=~CLICK;
 // A compositor resize cannot leave an invisible or reflowed confirmation armed.
 editor_event(s,8);assert(s->editor_head!=s->editor_tail);press(s,WL_POINTER_BUTTON_STATE_PRESSED);
 s->width=280;agenda_remote_geometry_changed(s);assert(!sangui_shm_agenda_remote_ready(h,3)&&!sangui_shm_editor_input(h)&&!(s->pending&CLICK));
 assert(!sangui_shm_agenda_remote_presented(h,3));editor_event(s,8);assert(!sangui_shm_editor_input(h));press(s,WL_POINTER_BUTTON_STATE_RELEASED);assert(!(s->pending&CLICK));
 s->width=300;agenda_remote_geometry_changed(s);assert(!sangui_shm_agenda_remote_ready(h,3));
 assert(sangui_shm_begin(h)==1);sangui_shm_fill(h,cfg_color(C_BG));sangui_shm_cursor_region(h,160,176,128,32,POINTER_HAND);assert(sangui_shm_present(h)==0);assert(sangui_shm_agenda_remote_presented(h,3));
 s->height=240;assert(!sangui_shm_agenda_remote_ready(h,3));editor_event(s,8);assert(!sangui_shm_editor_input(h));s->height=220;agenda_remote_geometry_changed(s);
 assert(sangui_shm_begin(h)==1);sangui_shm_fill(h,cfg_color(C_BG));sangui_shm_cursor_region(h,160,176,128,32,POINTER_HAND);assert(sangui_shm_present(h)==0);assert(sangui_shm_agenda_remote_presented(h,3));
 press(s,WL_POINTER_BUTTON_STATE_PRESSED);assert(s->agenda_remote_pressed==generation);
 sangui_shm_agenda_remote_phase(h,3);assert(s->agenda_remote_generation!=generation&&!s->agenda_remote_presented);press(s,WL_POINTER_BUTTON_STATE_RELEASED);assert(!(s->pending&CLICK));
 assert(!sangui_shm_agenda_remote_presented(h,2)&&!sangui_shm_agenda_remote_ready(h,3));assert(!s->agenda_remote_presented);editor_event(s,8);assert(sangui_shm_editor_input(h)==0);
 sangui_shm_agenda_edit_active(h,0);assert(!s->agenda_remote_phase&&!s->agenda_remote_presented&&!s->agenda_remote_pressed&&s->query[0]==0&&s->edit_value[0]==0);
 sangui_shm_close(h);cfg_close();char*config=g_build_filename(root,"sangui","config.ini",NULL),*dir=g_build_filename(root,"sangui",NULL);g_remove(config);g_rmdir(dir);g_rmdir(root);g_free(config);g_free(dir);g_free(root);
 puts("PASS: native Google confirmation ignores unpresented Enter/click, wrong phase and cross-generation release; local buffer clears");
}
