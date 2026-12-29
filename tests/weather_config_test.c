#include "config.h"
#include <assert.h>
#include <glib.h>
#include <glib/gstdio.h>
#include <string.h>
int main(void){
 char*root=g_dir_make_tmp("sangui-weather-config-XXXXXX",NULL);assert(root);g_setenv("XDG_CONFIG_HOME",root,1);cfg_load();
 assert(!cfg_weather_installed()&&!cfg_weather_flag(0)&&!cfg_weather_flag(1)&&cfg_weather_flag(2)==5&&!cfg_weather_confirmed());
 char*city=cfg_weather_city();assert(city&&!*city);g_free(city);
 assert(cfg_set_weather_widget(1)==0&&cfg_weather_installed());
 assert(!strcmp(cfg_module_name(M_WEATHER),"weather"));int count=0;for(int i=0;i<cfg_nmodules();i++)if(cfg_module(i)==M_WEATHER)count++;
 assert(count==1&&cfg_add_instance(M_WEATHER,0,0)==0);
 assert(cfg_set_weather_flag(0,1)==0&&cfg_weather_flag(0));assert(cfg_set_weather_flag(1,1)==0&&cfg_set_weather_flag(2,3)==0);
 assert(cfg_set_weather_flag(2,4)!=0&&cfg_weather_flag(2)==3);
 assert(cfg_set_weather_location("Berlin, Germany",52520000,13405000)==0&&cfg_weather_confirmed());
 assert(cfg_weather_coord(0)==52520000&&cfg_weather_coord(1)==13405000);
 assert(cfg_set_weather_location("bad\ncity",0,0)!=0&&cfg_set_weather_location("city",90000001,0)!=0);
 city=cfg_weather_city();assert(!strcmp(city,"Berlin, Germany"));g_free(city);
 cfg_close();cfg_load();assert(cfg_weather_installed()&&cfg_weather_confirmed()&&cfg_weather_flag(0)&&cfg_weather_flag(1)&&cfg_weather_flag(2)==3);
 assert(cfg_set_weather_widget(0)==0&&!cfg_weather_installed()&&cfg_weather_confirmed()&&cfg_weather_flag(0));
 assert(cfg_set_weather_widget(0)==0);assert(cfg_set_weather_widget(1)==0&&cfg_weather_installed());
 assert(cfg_clear_weather_location()==0&&!cfg_weather_confirmed());city=cfg_weather_city();assert(!*city);g_free(city);
 cfg_close();cfg_load();assert(!cfg_weather_confirmed()&&cfg_weather_installed());cfg_close();
 char*dir=g_build_filename(root,"sangui",NULL);char*file=g_build_filename(dir,"config.ini",NULL);
 GKeyFile*k=g_key_file_new();assert(g_key_file_load_from_file(k,file,G_KEY_FILE_NONE,NULL));g_key_file_set_boolean(k,"weather","confirmed",TRUE);g_key_file_set_string(k,"weather","city","Invalid");g_key_file_set_integer(k,"weather","latitude-e6",90000001);g_key_file_set_integer(k,"weather","longitude-e6",0);assert(g_key_file_save_to_file(k,file,NULL));g_key_file_unref(k);
 cfg_load();assert(!cfg_weather_confirmed());city=cfg_weather_city();assert(!*city);g_free(city);cfg_close();
 g_remove(file);g_rmdir(dir);g_rmdir(root);g_free(file);g_free(dir);g_free(root);
 g_print("PASS: native weather module opt-in, singleton, independent network permission, explicit city/coordinates, units/days, persistence and malformed config rejection\n");
}
