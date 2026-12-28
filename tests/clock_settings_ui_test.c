#include "../native/host.c"
#include <assert.h>
#include <glib/gstdio.h>
static void click(struct host*s,int x,int y){s->click_button=0x110;s->click_x=x;s->click_y=y;}
static void paint(uint64_t h){
 assert(sangui_shm_begin(h)==1);sangui_shm_fill(h,cfg_color(C_BG));sangui_shm_setting_begin(h);
 sangui_shm_setting_register(h,SET_CLOCK_TARGET,SETTING_SELECT,0,544,136,260,32);
 sangui_shm_setting_register(h,SET_CLOCK_TIME,SETTING_SELECT,2,544,248,260,32);
 sangui_shm_setting_register(h,SET_CLOCK_SECONDS,SETTING_TOGGLE,3,544,304,260,32);
 sangui_shm_setting_register(h,SET_CLOCK_LOCALE,SETTING_TEXT,4,544,360,260,32);
 sangui_shm_setting_register(h,SET_CLOCK_CUSTOM,SETTING_TEXT,5,544,416,260,32);
 sangui_shm_setting_register(h,SET_CLOCK_RESET,SETTING_ACTION,6,544,472,260,32);
 sangui_shm_setting_register(h,SET_AGENDA_ENABLED,SETTING_TOGGLE,7,544,528,260,32);
 assert(sangui_shm_present(h)==0);
}
int main(void){
 char*root=g_dir_make_tmp("sangui-clock-settings-XXXXXX",NULL);assert(root);
 g_setenv("XDG_CONFIG_HOME",root,1);cfg_load();
 int first=cfg_clock_target_id(1),second=cfg_add_instance(M_CLOCK,2,0);
 assert(first>=10000&&second>=10000&&first!=second);
 uint64_t h=sangui_shm_preview(900,680);assert(h);struct host*s=host(h);
 sangui_shm_mode(h,3);s->settings_tab=SG_CLOCK;s->inside=true;paint(h);
 click(s,650,152);assert(sangui_shm_settings_event(h,CLICK)==0&&s->setting_dropdown==SET_CLOCK_TARGET);
 assert(sangui_shm_begin(h)==1);sangui_shm_fill(h,cfg_color(C_BG));sangui_shm_setting_popup_register(h,544,172,260,92,(int32_t[5]){0},5);assert(sangui_shm_present(h)==0);
 click(s,650,172+4+2*28+10);assert(sangui_shm_settings_event(h,CLICK)==0&&clock_settings_target(s)==second);
 paint(h);click(s,650,320);
 assert(sangui_shm_settings_event(h,CLICK)==1&&cfg_clock_flag(second,1)==1&&!cfg_clock_flag(first,1));
 assert(sangui_shm_settings_event(h,CLICK)==1&&cfg_clock_flag(second,1)==0&&!cfg_clock_flag(first,1));
 click(s,650,264);assert(sangui_shm_settings_event(h,CLICK)==0&&s->setting_dropdown==SET_CLOCK_TIME);
 s->setting_dropdown_selected=1;s->keycode=1;assert(sangui_shm_settings_event(h,KEY)==1&&cfg_clock_flag(second,0)==1&&!cfg_clock_flag(first,0));
 click(s,650,376);assert(sangui_shm_settings_event(h,CLICK)==0&&s->setting_edit==SET_CLOCK_LOCALE);
 strcpy(s->edit_value,"ru");s->keycode=1;assert(sangui_shm_settings_event(h,KEY)==1);
 char*l=cfg_clock_text(second,0);assert(!strcmp(l,"ru"));g_free(l);s->setting_visual=false;
 click(s,650,432);assert(sangui_shm_settings_event(h,CLICK)==0&&s->setting_edit==SET_CLOCK_CUSTOM);
 strcpy(s->edit_value,"%n");s->keycode=1;assert(!sangui_shm_settings_event(h,KEY)&&s->setting_edit==SET_CLOCK_CUSTOM);
 strcpy(s->edit_value,"%A %d.%m.%Y");assert(sangui_shm_settings_event(h,KEY)==1);s->setting_visual=false;
 click(s,650,488);assert(sangui_shm_settings_event(h,CLICK)==1&&!cfg_clock_flag(second,0));
 l=cfg_clock_text(second,0);assert(!strcmp(l,"en"));g_free(l);
 assert(cfg_set_instance_option(second,1)==0);
 assert(setting_value(SET_CLOCK_SECONDS,second)==1&&!setting_enabled_at(s,SET_CLOCK_SECONDS));
 click(s,650,320);assert(sangui_shm_settings_event(h,CLICK)==0&&!cfg_clock_flag(second,1));
 assert(cfg_set_instance_option(second,3)==0&&cfg_set_clock_flag(second,1,1)==0);
 assert(setting_value(SET_CLOCK_SECONDS,second)==0&&!setting_enabled_at(s,SET_CLOCK_SECONDS)&&!setting_enabled_at(s,SET_CLOCK_TIME));
 click(s,650,320);assert(sangui_shm_settings_event(h,CLICK)==0&&cfg_clock_flag(second,1));
 assert(cfg_set_instance_option(second,4)==0&&setting_value(SET_CLOCK_SECONDS,second)==1&&setting_enabled_at(s,SET_CLOCK_SECONDS));
 assert(!setting_apply(s,SET_CLOCK_TARGET,0,1)&&clock_settings_target(s)==0&&!setting_enabled_at(s,SET_CLOCK_RESET));
 assert(cfg_agenda_enabled());paint(h);click(s,650,544);
 assert(sangui_shm_settings_event(h,CLICK)==1&&!cfg_agenda_enabled());
 cfg_close();cfg_load();assert(!cfg_agenda_enabled());
 paint(h);click(s,650,544);assert(sangui_shm_settings_event(h,CLICK)==1&&cfg_agenda_enabled());
 cfg_close();cfg_load();assert(cfg_agenda_enabled());
 sangui_shm_close(h);
 h=sangui_shm_preview(320,40);assert(h);s=host(h);
 assert(sangui_shm_begin(h)==1);sangui_shm_fill(h,cfg_color(C_BG));sangui_shm_module_reset(h);
 for(int i=0;i<cfg_nmodules();i++)if(cfg_instance(i)==first||cfg_instance(i)==second){
   assert(sangui_shm_module_begin(h,i,cfg_instance(i)==first?0:160,120)==1);sangui_shm_widget_unclip(h);
 }
 assert(sangui_shm_present(h)==0);
 click(s,60,20);assert(sangui_shm_panel_click(h)==74&&sangui_shm_clock_origin(h)==first);
 click(s,220,20);assert(sangui_shm_panel_click(h)==74&&sangui_shm_clock_origin(h)==second);
 sangui_shm_close(h);cfg_close();
 char*dir=g_build_filename(root,"sangui",NULL);char*file=g_build_filename(dir,"config.ini",NULL);g_remove(file);g_rmdir(dir);g_rmdir(root);g_free(file);g_free(dir);g_free(root);
 g_print("PASS: real clock settings pointer and keyboard target selection, toggle, locale/custom validation and reset\n");
}
