#include "../native/host.c"
#include <assert.h>
#include <glib/gstdio.h>
static void press(struct host*s,int x,int y,uint32_t button,bool down){
 s->inside=true;s->px=x;s->py=y;pointer_button(s,NULL,0,0,button,down?WL_POINTER_BUTTON_STATE_PRESSED:WL_POINTER_BUTTON_STATE_RELEASED);
}
static struct host*panel_fixture(uint64_t h,int id){
 struct host*s=host(h);sangui_shm_mode(h,0);s->inside=true;s->module_count=2;
 s->module_id[0]=M_LANGUAGE;s->module_instance[0]=id;s->module_x[0]=100;s->module_w[0]=44;
 s->module_id[1]=M_LANGUAGE;s->module_instance[1]=id+1;s->module_x[1]=200;s->module_w[1]=44;
 return s;
}
int main(void){
 char*root=g_dir_make_tmp("sangui-language-panel-XXXXXX",NULL);assert(root);g_setenv("XDG_CONFIG_HOME",root,1);cfg_load();
 uint64_t a=sangui_shm_preview(600,40),b=sangui_shm_preview(600,40);assert(a&&b);
 struct host*s=panel_fixture(a,17),*other=panel_fixture(b,27);
 press(s,120,20,0x110,false);assert(!s->language_click_instance);
 press(s,120,20,0x111,true);press(s,120,20,0x111,false);assert(!s->language_click_instance);
 press(s,120,20,0x110,true);press(s,120,20,0x110,false);assert(s->language_click_instance==17);
 assert(!sangui_shm_panel_click(a)&&!s->language_click_instance); // headless: never sends command.
 press(s,120,20,0x110,true);press(other,120,20,0x110,false);assert(!other->language_click_instance);
 pointer_leave(s,NULL,0,NULL);press(s,120,20,0x110,false);assert(!s->language_click_instance);
 press(s,120,20,0x110,true);pointer_motion(s,NULL,0,wl_fixed_from_int(140),wl_fixed_from_int(20));press(s,120,20,0x110,false);assert(!s->language_click_instance);
 press(s,120,20,0x110,true);press(s,220,20,0x110,false);assert(!s->language_click_instance);
 press(other,220,20,0x110,true);press(other,220,20,0x110,false);assert(other->language_click_instance==28&&!s->language_click_instance);
 sangui_shm_close(a);sangui_shm_close(b);cfg_close();char*config=g_build_filename(root,"sangui","config.ini",NULL);g_remove(config);g_free(config);char*dir=g_build_filename(root,"sangui",NULL);g_rmdir(dir);g_free(dir);g_rmdir(root);g_free(root);
 puts("PASS: native left press/release same language widget, no drag/right/no press/cross-output action, one-time consumption");
}
