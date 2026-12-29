/* Offline host presentation guard; synthetic config/catalog only. No account or bus. */
#include "../native/host.c"
#include <assert.h>
#include <glib/gstdio.h>
static void paint(uint64_t h,int dropdown){
 assert(sangui_shm_begin(h)>0);sangui_shm_fill(h,cfg_color(C_BG));sangui_shm_settings(h);
 if(dropdown){int32_t state[6];assert(sangui_shm_setting_popup_register(h,500,250,220,116,state,6)&&state[0]==dropdown);}
 assert(!host(h)->display&&sangui_shm_present(h)==0);
}
int main(void){
 char*root=g_dir_make_tmp("sangui-google-present-XXXXXX",NULL);assert(root);g_setenv("HOME",root,1);g_setenv("XDG_CONFIG_HOME",root,1);g_unsetenv("DBUS_SESSION_BUS_ADDRESS");cfg_load();
 GoogleCalendarConfig config={.enabled=true,.connected=true,.scopes=3,.connection="00112233445566778899aabbccddeeff"};assert(!cfg_google_calendar_write(&config));
 uint64_t h=sangui_shm_preview(900,680);assert(h);struct host*s=host(h);sangui_shm_mode(h,3);sangui_shm_preview_settings_tab(h,SG_GOOGLE_CALENDAR,0);
 assert(!google_page_presented(s,true));paint(h,0);assert(google_page_presented(s,true));s->settings_press_active=true;s->pending|=CLICK|KEY;sangui_shm_preview_resize(h,800,680);sangui_shm_preview_resize(h,900,680);assert(!google_page_presented(s,false)&&!s->settings_press_active&&s->settings_press_cancelled&&!(s->pending&(CLICK|KEY)));paint(h,0);assert(google_page_presented(s,true));
 s->outputs[0].entered=true;s->outputs[0].scale=2;recompute_scale(s);s->outputs[0].scale=1;recompute_scale(s);assert(!google_page_presented(s,false));paint(h,0);assert(google_page_presented(s,true));
 settings_navigate(s,SG_CLOCK,0);settings_navigate(s,SG_GOOGLE_CALENDAR,0);assert(!google_page_presented(s,false));paint(h,0);s->settings_nav_frames=false;assert(google_page_presented(s,true));s->selected++;assert(!google_page_presented(s,true));paint(h,0);assert(google_page_presented(s,true));
 uint64_t before=s->google_presented_revision;assert(!google_settings_ui_action_current(s->google_settings,398,1,before));assert(!google_page_presented(s,false));uint64_t gen=google_settings_ui_demand(s->google_settings);assert(gen);
 static const uint8_t c[]="a\0Personal\0b\0Work",t[]="x\0Tasks";assert(!google_settings_ui_catalog_commit(s->google_settings,gen,1,c,sizeof c)&&!google_settings_ui_catalog_commit(s->google_settings,gen,2,t,sizeof t));google_settings_ui_catalog_finish(s->google_settings,gen,0);
 paint(h,0);assert(google_page_presented(s,false));setting_open_dropdown(s,396);assert(!google_dropdown_presented(s,0,true));paint(h,396);assert(google_dropdown_presented(s,0,true));
 s->setting_dropdown_selected=1;assert(!google_dropdown_presented(s,1,true));paint(h,396);assert(google_dropdown_presented(s,1,true));s->settings_pressed_page=SG_GOOGLE_CALENDAR;s->settings_pressed=21001;s->google_pressed_revision=s->google_presented_revision;s->google_pressed_scroll=s->google_presented_scroll;assert(google_dropdown_presented(s,1,false));
 before=s->google_presented_revision;assert(!google_settings_ui_action_current(s->google_settings,398,1,before));gen=google_settings_ui_demand(s->google_settings);static const uint8_t replacement[]="z\0Replacement";assert(!google_settings_ui_catalog_commit(s->google_settings,gen,1,replacement,sizeof replacement)&&!google_settings_ui_catalog_commit(s->google_settings,gen,2,t,sizeof t));google_settings_ui_catalog_finish(s->google_settings,gen,0);
 assert(!google_dropdown_presented(s,1,false)&&!google_dropdown_presented(s,1,true));assert(google_settings_ui_action_current(s->google_settings,396,1,before)<0);assert(!cfg_google_calendar_read(&config)&&!config.calendar[0]);
 paint(h,396);before=s->google_presented_revision;config.enabled=false;assert(!cfg_google_calendar_write(&config));assert(!google_page_presented(s,false)&&!google_dropdown_presented(s,1,true));assert(google_settings_ui_action_current(s->google_settings,396,1,before)<0);assert(!cfg_google_calendar_read(&config)&&!config.enabled&&!config.calendar[0]);
 sangui_shm_close(h);cfg_close();char*dir=g_build_filename(root,"sangui",NULL),*path=g_build_filename(dir,"config.ini",NULL);g_remove(path);g_rmdir(dir);g_rmdir(root);g_free(path);g_free(dir);g_free(root);
 puts("PASS: Google settings presented page, selection, dropdown and stale catalog identity guards");
}
