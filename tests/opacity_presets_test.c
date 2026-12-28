#include "../native/config.h"
#include "../native/settings_controls.h"
#include <assert.h>
#include <glib/gstdio.h>
#include <stdio.h>
#include <string.h>
int main(void){
 char*root=g_dir_make_tmp("sangui-opacity-XXXXXX",NULL);assert(root);g_setenv("XDG_CONFIG_HOME",root,1);cfg_load();
 assert(cfg_effect_preset()==0&&cfg_effect_choice()==0&&setting_value(SET_PRESET,0)==0&&cfg_surface_opacity(0)==96);
 assert(setting_options(SET_PRESET)==5);
 assert(!setting_write(SET_PRESET,0,1,1)&&cfg_effect_preset()==3&&cfg_surface_opacity(0)==88);
 assert(!setting_write(SET_PRESET,0,2,1)&&cfg_effect_preset()==4&&cfg_surface_opacity(1)==76);
 assert(cfg_surface_opacity(7)==100&&cfg_surface_opacity(9)==100);
 assert(!setting_write(SET_PRESET,0,3,1)&&cfg_effect_preset()==1&&cfg_surface_opacity(3)==100);
 assert(!cfg_set_surface_opacity(0,82,1)&&cfg_effect_choice()==4&&cfg_surface_opacity(0)==82&&cfg_surface_opacity(1)==100);
 assert(!setting_write(SET_PRESET,0,4,1)&&cfg_effect_preset()==5&&cfg_surface_opacity(0)==82&&cfg_surface_opacity(1)==100);
 cfg_close();cfg_load();assert(cfg_effect_choice()==4&&cfg_surface_opacity(0)==82&&cfg_surface_opacity(1)==100);
 assert(!setting_write(SET_PRESET,0,0,1)&&cfg_surface_opacity(0)==96&&cfg_effect_choice()==0);
 assert(setting_write(SET_PRESET,0,5,1)==-1);
 assert(!cfg_set_surface_opacity(2,70,1)&&cfg_effect_choice()==4);
 char*path=g_build_filename(root,"sangui","config.ini",NULL),*parent=g_path_get_dirname(path);
 assert(!g_remove(path)&&!g_mkdir(path,0700));assert(cfg_set_effect_choice(2)==-1&&cfg_surface_opacity(2)==70&&cfg_effect_choice()==4);
 assert(cfg_set_surface_opacity(2,80,1)==-1&&cfg_surface_opacity(2)==70);
 assert(!g_rmdir(path)&&g_file_set_contents(path,"[effects]\npreset=Glass\npanel=96\nstart=80\nrunner=invalid\n",-1,NULL));
 cfg_close();cfg_load();assert(cfg_effect_preset()==0&&cfg_surface_opacity(0)==96&&cfg_surface_opacity(1)==80&&cfg_surface_opacity(2)==96&&cfg_effect_choice()==4);
 cfg_close();g_remove(path);g_rmdir(parent);g_rmdir(root);g_free(path);g_free(parent);g_free(root);
 puts("PASS: named opacity levels, custom, legacy config and rollback");
}
