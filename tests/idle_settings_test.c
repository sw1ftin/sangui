#include "config.h"
#include "settings_controls.h"
#include <assert.h>
#include <glib.h>
#include <glib/gstdio.h>
#include <string.h>
int main(void){
 char*root=g_dir_make_tmp("sangui-idle-settings-XXXXXX",NULL);assert(root);
 g_setenv("XDG_CONFIG_HOME",root,1);cfg_load();
 char*dir=g_build_filename(root,"sangui",NULL);char*path=g_build_filename(dir,"config.ini",NULL);
 assert(setting_value(SET_IDLE_ENABLED,0)==0);
 assert(setting_value(SET_LOCK_OUTPUT_MODE,0)==0&&setting_value(SET_LOCK_SECONDARY_OUTPUT,0)==0);
 assert(setting_options(SET_LOCK_OUTPUT_MODE)==2&&setting_options(SET_LOCK_SECONDARY_OUTPUT)==2);
 assert(!setting_write(SET_LOCK_OUTPUT_MODE,0,1,1)&&!setting_write(SET_LOCK_SECONDARY_OUTPUT,0,1,1));
 assert(setting_write(SET_LOCK_OUTPUT_MODE,0,2,1)!=0);
 assert(setting_value(SET_IDLE_AC_LOCK,0)==300&&setting_value(SET_IDLE_AC_DISPLAY,0)==600);
 assert(setting_value(SET_IDLE_BATTERY_LOCK,0)==180&&setting_value(SET_IDLE_BATTERY_DISPLAY,0)==300);
 assert(setting_value(SET_IDLE_AC_SUSPEND,0)==0&&setting_value(SET_IDLE_BATTERY_SUSPEND,0)==0);
 assert(!strcmp(setting_unit(SET_IDLE_AC_LOCK),"s"));
 assert(setting_step(SET_IDLE_AC_LOCK,300,1)==330&&setting_step(SET_IDLE_AC_LOCK,0,-1)==0);
 assert(setting_step(SET_IDLE_AC_LOCK,86400,1)==86400);
 assert(setting_write(SET_IDLE_ENABLED,0,1,1)==0);
 assert(setting_write(SET_IDLE_AC_LOCK,0,45,1)==0);
 assert(setting_write(SET_IDLE_BATTERY_DISPLAY,0,0,1)==0);
 assert(setting_write(SET_IDLE_AC_LOCK,0,86401,1)!=0);
 cfg_close();cfg_load();assert(setting_value(SET_LOCK_OUTPUT_MODE,0)==1&&setting_value(SET_LOCK_SECONDARY_OUTPUT,0)==1);assert(setting_value(SET_IDLE_ENABLED,0)==1&&setting_value(SET_IDLE_AC_LOCK,0)==45&&setting_value(SET_IDLE_BATTERY_DISPLAY,0)==0);
 cfg_close();
 const char*invalid="[idle]\nenabled=invalid\nac_lock=-1\nac_display=broken\nac_suspend=86401\n";
 assert(g_file_set_contents(path,invalid,-1,NULL));cfg_load();
 assert(cfg_idle_setting(0)==0&&cfg_idle_setting(1)==0&&cfg_idle_setting(2)==0&&cfg_idle_setting(3)==0);
 cfg_close();char*contents=NULL;assert(g_file_get_contents(path,&contents,NULL,NULL)&&!strcmp(contents,invalid));g_free(contents);
 g_remove(path);g_rmdir(dir);g_rmdir(root);g_free(path);g_free(dir);g_free(root);
}
