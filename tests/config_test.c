#include "../native/config.h"
#include <assert.h>
#include <glib/gstdio.h>
#include <string.h>
int main(void){
  GError*err=NULL;char*dir=g_dir_make_tmp("sangui-config-XXXXXX",&err);assert(dir);g_setenv("XDG_CONFIG_HOME",dir,TRUE);
  cfg_load();assert(!cfg_clipboard_enabled());assert(cfg_set_clipboard_enabled(1)==0);assert(cfg_clipboard_enabled());cfg_load();assert(cfg_clipboard_enabled());assert(cfg_set_clipboard_enabled(0)==0);assert(!cfg_clipboard_enabled());assert(cfg_nmodules()==8);assert(cfg_module(0)==M_WORKSPACES);assert(!cfg_runner_bottom());
  assert(cfg_bg_count()>=4&&cfg_bg_index()==0);assert(cfg_set_background(1)==0&&!strcmp(cfg_background(),"Wallpaper"));char*bg=cfg_background_path();assert(bg);g_free(bg);
 cfg_toggle_runner_position();assert(cfg_runner_bottom());cfg_cycle_padding();assert(cfg_padding()==6);cfg_cycle_gap();assert(cfg_gap()==4);
 assert(cfg_swap_zones(0,1)==0&&cfg_zone(M_WORKSPACES)==1&&cfg_zone(M_START)==0);
 assert(cfg_swap_zones(0,1)==0&&cfg_zone(M_WORKSPACES)==0&&cfg_zone(M_START)==1);
  assert(cfg_move(M_START,1)==0 && cfg_module(2)==M_START);assert(cfg_set_zone(M_START,2)==0);assert(cfg_zone(M_START)==2);
  assert(cfg_toggle(M_TRAY)==0 && cfg_nmodules()==7);
  assert(cfg_set_color_source(1)==0&&cfg_auto_palette());assert(cfg_set_theme(1)==0 && !strcmp(cfg_theme(),"Tundra")&&!cfg_auto_palette());
  assert(cfg_lang_mode()==1 && !cfg_labels() && cfg_motion());cfg_cycle_lang();assert(cfg_lang_mode()==2);cfg_toggle_motion();
  assert(cfg_toggle_pin("org.example.App.desktop")==0);
  cfg_close();cfg_load();
  assert(cfg_runner_bottom()&&cfg_padding()==6&&cfg_gap()==4&&cfg_bg_index()==1);
  cfg_toggle_runner_position();assert(cfg_runner_position()==RUNNER_TOP);cfg_toggle_runner_position();assert(cfg_runner_position()==RUNNER_CENTER);
  assert(cfg_module(2)==M_START && cfg_zone(M_START)==2 && cfg_nmodules()==7 && !strcmp(cfg_theme(),"Tundra") && cfg_lang_mode()==2 && !cfg_motion());
  char**pins=cfg_pins();assert(pins && !strcmp(pins[0],"org.example.App.desktop") && !pins[1]);g_strfreev(pins);
  assert(cfg_toggle_pin("org.example.App.desktop")==0);
  assert(cfg_shortcut_set("org.example.App.desktop",0,"Custom name")==0);
  assert(cfg_shortcut_set("org.example.App.desktop",3,"телега, ТЕЛЕГА, тг, messenger")==0);
  assert(cfg_shortcut_set("org.example.Other.desktop",3,"chat, другой")==0);
  assert(!strcmp(cfg_module_name(M_AGENT_HUB),"agent-hub"));int hub_seen=0;for(int i=0;i<cfg_nmodules();i++)if(cfg_module(i)==M_AGENT_HUB)hub_seen++;assert(hub_seen==0);
  assert(!cfg_runner_provider_enabled("google")&&!cfg_runner_provider_enabled("chatgpt"));
  assert(cfg_set_runner_provider_enabled("chatgpt",1)==-1&&!cfg_runner_provider_enabled("chatgpt"));
  assert(cfg_set_runner_provider_enabled("google",0)==0&&!cfg_runner_provider_enabled("google"));
  assert(cfg_shortcut_set("org.example.App.desktop",2,"\"unfinished")==-1);
  assert(cfg_shortcut_hide("org.example.App.desktop",1)==0);
  cfg_close();cfg_load();
  char*custom=cfg_shortcut_field("org.example.App.desktop",0);assert(custom&&!strcmp(custom,"Custom name"));g_free(custom);
  char**aliases=cfg_shortcut_aliases("org.example.App.desktop");assert(aliases&&g_strv_length(aliases)==3&&!strcmp(aliases[0],"телега")&&!strcmp(aliases[1],"тг"));g_strfreev(aliases);
  assert(cfg_shortcut_remove_alias("org.example.App.desktop",1)==0);custom=cfg_shortcut_field("org.example.App.desktop",3);assert(custom&&!strcmp(custom,"телега, messenger"));g_free(custom);
  aliases=cfg_shortcut_aliases("org.example.Other.desktop");assert(aliases&&g_strv_length(aliases)==2);g_strfreev(aliases);
  assert(!cfg_runner_provider_enabled("google")&&!cfg_runner_provider_enabled("chatgpt"));
  assert(cfg_shortcut_hidden("org.example.App.desktop"));assert(cfg_shortcut_hide("org.example.App.desktop",0)==0);
  assert(cfg_place_widget(M_SETTINGS,1,M_START)==0&&cfg_zone(M_SETTINGS)==1&&cfg_panel_undo_available());assert(cfg_panel_undo()==0);
  assert(cfg_place_widget(M_SPACER,1,0)==0&&cfg_zone(M_SPACER)==1);assert(cfg_remove_widget(M_SPACER)==0);assert(cfg_panel_undo()==0);
  cfg_cycle_widget_width(M_START);assert(cfg_widget_width(M_START)==48);
  assert(cfg_lock_setting(0)&&cfg_lock_setting(1)&&cfg_lock_setting(4)==60&&!cfg_lock_setting(8));cfg_lock_cycle(4);assert(cfg_lock_setting(4)==64);cfg_lock_cycle(2);assert(cfg_lock_setting(2)==1);assert(!cfg_lock_setting(9)&&cfg_set_lock_setting(9,1)==0&&cfg_lock_setting(9));
  assert(cfg_set_padding(100)==0&&cfg_padding()==24&&cfg_set_gap(-5)==0&&cfg_gap()==0);
  assert(cfg_set_preview_delay(900)==0&&cfg_preview_delay()==900);
  assert(!cfg_screenshot_option(0)&&!cfg_screenshot_option(1)&&!cfg_screenshot_option(2));
  assert(cfg_set_screenshot_option(0,1)==0&&cfg_screenshot_option(0));assert(cfg_set_screenshot_directory("relative")==-1&&cfg_set_screenshot_directory("/tmp/screens")==0);
  cfg_close();cfg_load();assert(cfg_screenshot_option(0)&&cfg_preview_delay()==900);char*destination=cfg_screenshot_directory();assert(destination&&!strcmp(destination,"/tmp/screens"));g_free(destination);cfg_close();
  char*base=g_build_filename(dir,"sangui",NULL),*config=g_build_filename(base,"config.ini",NULL);
  assert(g_file_set_contents(config,"[panel]\nmodules=workspaces;spacer;start;tasks;wm-layout;language;tray;clock;screenshot;settings;\n",-1,NULL));
  cfg_load();assert(cfg_nmodules()==8);for(int i=0;i<cfg_nmodules();i++)assert(cfg_module(i)!=M_SETTINGS);cfg_close();
  assert(g_file_set_contents(config,"[panel]\nmodules=start;settings;clock;\n",-1,NULL));
  cfg_load();assert(cfg_nmodules()==3&&cfg_module(1)==M_SETTINGS);cfg_close();
  assert(g_file_set_contents(config,"[panel]\nmodules=start;screenshot;tray;clock;\n",-1,NULL));
  cfg_load();assert(cfg_nmodules()==3);assert(cfg_module(0)==M_START && cfg_module(1)==M_TRAY && cfg_module(2)==M_CLOCK);
  assert(cfg_toggle(M_SCREENSHOT)==-1);assert(cfg_save()==0);
  cfg_close();cfg_load();assert(cfg_nmodules()==3);cfg_close();
  char*plugins=g_build_filename(base,"plugins",NULL);assert(g_mkdir(plugins,0700)==0);
  char*plugin=g_build_filename(plugins,"hello.ini",NULL);assert(g_file_set_contents(plugin,"[plugin]\napi=1\nlabel=Hello\ncommand=/bin/true\n",-1,NULL));
  cfg_load();assert(cfg_plugin_count()==0 && cfg_plugin_command(M_PLUGIN)==NULL);assert(cfg_toggle(M_PLUGIN)==-1);
  cfg_close();cfg_load();assert(cfg_plugin_count()==0);
  cfg_close();g_remove(plugin);g_rmdir(plugins);g_remove(config);g_rmdir(base);g_rmdir(dir);
  g_free(plugin);g_free(plugins);g_free(config);g_free(base);g_free(dir);
  g_print("PASS: module order, theme/language persistence, pinned apps and disabled legacy command plugins\n");
}
