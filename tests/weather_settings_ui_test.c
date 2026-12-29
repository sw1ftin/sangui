#include "../native/host.c"
#include <assert.h>
#include <glib/gstdio.h>
static void click(struct host*s,int y){s->click_button=0x110;s->click_x=650;s->click_y=y;}
static void paint(uint64_t h){
 assert(sangui_shm_begin(h)==1);sangui_shm_fill(h,cfg_color(C_BG));sangui_shm_setting_begin(h);
 static const int kinds[]={SETTING_TOGGLE,SETTING_TOGGLE,SETTING_ACTION,SETTING_SELECT,SETTING_SELECT,SETTING_ACTION};
 for(int i=0;i<6;i++){
   int code=SET_WEATHER_WIDGET+i;assert(settings_picker_kind(code)==0);
   assert(sangui_shm_setting_register(h,code,kinds[i],i,544,136+i*56,260,32)==260);
 }
 assert(host(h)->setting_hit_count==6);assert(sangui_shm_present(h)==0);
}
static void select_option(uint64_t h,int value){
 struct host*s=host(h);s->setting_dropdown_selected=value;s->keycode=1;
 assert(sangui_shm_settings_event(h,KEY)==1&&!s->setting_dropdown);
}
int main(void){
 char*root=g_dir_make_tmp("sangui-weather-settings-XXXXXX",NULL);assert(root);
 g_setenv("XDG_CONFIG_HOME",root,1);cfg_load();
 uint64_t h=sangui_shm_preview(900,680);assert(h);struct host*s=host(h);
 sangui_shm_mode(h,3);s->settings_tab=SG_WEATHER;s->inside=true;paint(h);
 assert(!cfg_weather_installed()&&!cfg_weather_flag(0)&&!cfg_weather_confirmed());
 assert(!setting_enabled_at(s,SET_WEATHER_NETWORK)&&!setting_enabled_at(s,SET_WEATHER_CITY)&&!setting_enabled_at(s,SET_WEATHER_CLEAR));
 click(s,208);assert(sangui_shm_settings_event(h,CLICK)==0&&!cfg_weather_flag(0));
 click(s,264);assert(sangui_shm_settings_event(h,CLICK)==0&&!sangui_shm_weather_picker_take(h));
 click(s,152);assert(sangui_shm_settings_event(h,CLICK)==1&&cfg_weather_installed());
 paint(h);click(s,208);assert(sangui_shm_settings_event(h,CLICK)==1&&cfg_weather_flag(0));
 paint(h);click(s,264);
 if(sangui_shm_weather_fetch_available()){
   assert(sangui_shm_settings_event(h,CLICK)==1&&sangui_shm_weather_picker_take(h)==1);
   assert(!sangui_shm_weather_picker_take(h)&&!s->settings_chooser&&!cfg_weather_confirmed());
 }else assert(sangui_shm_settings_event(h,CLICK)==0&&!sangui_shm_weather_picker_take(h));
 assert(!sangui_shm_weather_fetch_busy()&&!sangui_shm_weather_fetch_token());
 assert(!sangui_shm_weather_attribution(h,0));
 // Even Ctrl+O on the City action must not launch a semantic-icon or file picker.
 s->selected=2;s->keycode=10;assert(sangui_shm_settings_event(h,KEY)==0&&!s->settings_chooser);
 click(s,320);assert(sangui_shm_settings_event(h,CLICK)==0&&s->setting_dropdown==SET_WEATHER_UNITS);select_option(h,1);
 assert(cfg_weather_flag(1));click(s,376);assert(sangui_shm_settings_event(h,CLICK)==0&&s->setting_dropdown==SET_WEATHER_DAYS);select_option(h,0);
 assert(cfg_weather_flag(2)==3);
 assert(cfg_set_weather_location("Berlin, Germany",52520000,13405000)==0);
 paint(h);click(s,432);assert(sangui_shm_settings_event(h,CLICK)==1&&!cfg_weather_confirmed());
 assert(!sangui_shm_weather_fetch_busy()&&!s->settings_chooser);
 uint64_t panel=sangui_shm_preview(320,40);assert(panel);struct host*ps=host(panel);
 int weather=-1;for(int i=0;i<cfg_nmodules();i++)if(cfg_module(i)==M_WEATHER)weather=i;
 assert(weather>=0);assert(sangui_shm_begin(panel)==1);sangui_shm_fill(panel,cfg_color(C_BG));sangui_shm_module_reset(panel);
 assert(sangui_shm_module_begin(panel,weather,0,20)==1);sangui_shm_widget_unclip(panel);assert(sangui_shm_present(panel)==0);
 ps->click_button=0x110;ps->click_x=10;ps->click_y=20;assert(sangui_shm_panel_click(panel)==0);
 assert(sangui_shm_begin(panel)==1);sangui_shm_fill(panel,cfg_color(C_BG));sangui_shm_module_reset(panel);
 assert(sangui_shm_module_begin(panel,weather,0,72)==1);sangui_shm_widget_unclip(panel);assert(sangui_shm_present(panel)==0);
 ps->click_x=36;assert(sangui_shm_panel_click(panel)==77);sangui_shm_close(panel);

 click(s,152);assert(sangui_shm_settings_event(h,CLICK)==1&&!cfg_weather_installed()&&cfg_weather_flag(0));
 cfg_close();cfg_load();assert(!cfg_weather_installed()&&cfg_weather_flag(0)&&cfg_weather_flag(1)&&cfg_weather_flag(2)==3);
 sangui_shm_close(h);cfg_close();
 char*dir=g_build_filename(root,"sangui",NULL);char*file=g_build_filename(dir,"config.ini",NULL);
 g_remove(file);g_rmdir(dir);g_rmdir(root);g_free(file);g_free(dir);g_free(root);
 g_print("PASS: real Weather settings controls, independent network permission, no icon/file picker collision, explicit city action and saved units/days, zero provider requests\n");
}
