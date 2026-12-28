#include "../native/config.h"
#include "../native/settings_controls.h"
#include <assert.h>
#include <glib/gstdio.h>
#include <stdio.h>
#include <string.h>
int main(void){
 char*root=g_dir_make_tmp("sangui-night-settings-XXXXXX",NULL);assert(root);g_setenv("XDG_CONFIG_HOME",root,1);cfg_load();
 assert(cfg_night_value(0)==0&&cfg_night_value(1)==4200&&cfg_night_value(2)==1320&&cfg_night_value(3)==420);
 assert(cfg_night_parse_time("00:00")==0&&cfg_night_parse_time("23:59")==1439);
 assert(cfg_night_parse_time("24:00")==-1&&cfg_night_parse_time("23:60")==-1&&cfg_night_parse_time("7:00")==-1&&cfg_night_parse_time("12:00 ")==-1);
 assert(setting_options(SET_NIGHT_MODE)==3);
 assert(!setting_write(SET_NIGHT_MODE,0,2,1)&&!setting_write(SET_NIGHT_TEMP,0,4100,1)&&!setting_write(SET_NIGHT_START,0,1275,1)&&!setting_write(SET_NIGHT_END,0,435,1));
 assert(setting_write(SET_NIGHT_TEMP,0,2999,1)==-1&&setting_write(SET_NIGHT_END,0,1440,1)==-1&&setting_write(SET_NIGHT_MODE,0,3,1)==-1);
 cfg_close();cfg_load();assert(cfg_night_value(0)==2&&cfg_night_value(1)==4100&&cfg_night_value(2)==1275&&cfg_night_value(3)==435);
 char*path=g_build_filename(root,"sangui","config.ini",NULL),*parent=g_path_get_dirname(path);
 char*data=NULL;assert(g_file_get_contents(path,&data,NULL,NULL));assert(strstr(data,"mode=schedule")&&strstr(data,"temperature=4100")&&strstr(data,"start=21:15")&&strstr(data,"end=07:15"));g_free(data);
 assert(!g_remove(path)&&!g_mkdir(path,0700));assert(cfg_set_night_value(1,3700)==-1&&cfg_night_value(1)==4100);
 assert(!g_rmdir(path));assert(g_file_set_contents(path,"[night-light]\nmode=bogus\ntemperature=4000x\nstart=24:00\nend=xx:yy\n",-1,NULL));
 cfg_close();cfg_load();for(int i=0;i<4;i++)assert(cfg_night_value(i)==-1);
 cfg_close();g_remove(path);g_rmdir(parent);g_rmdir(root);g_free(path);g_free(parent);g_free(root);
 puts("PASS: night light settings persistence, malformed input, rollback");
}
