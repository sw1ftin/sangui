#include "config.h"
#include "settings_controls.h"
#include <assert.h>
#include <glib.h>
#include <glib/gstdio.h>
#include <string.h>
int main(void){
 char*root=g_dir_make_tmp("sangui-mixer-settings-XXXXXX",NULL);assert(root);
 g_setenv("XDG_CONFIG_HOME",root,1);cfg_load();
 char*dir=g_build_filename(root,"sangui",NULL);char*path=g_build_filename(dir,"config.ini",NULL);
 assert(setting_value(SET_CONTROL_MIXER_LAYOUT,0)==0&&setting_options(SET_CONTROL_MIXER_LAYOUT)==2);
 char*label=setting_option_label(SET_CONTROL_MIXER_LAYOUT,1);assert(!strcmp(label,"Channel rack"));g_free(label);
 assert(setting_write(SET_CONTROL_MIXER_LAYOUT,0,1,1)==0);
 assert(setting_write(SET_CONTROL_MIXER_LAYOUT,0,2,1)!=0);
 cfg_close();cfg_load();assert(setting_value(SET_CONTROL_MIXER_LAYOUT,0)==1);
 assert(g_remove(path)==0&&g_rmdir(dir)==0&&g_file_set_contents(dir,"blocked",-1,NULL));
 assert(setting_write(SET_CONTROL_MIXER_LAYOUT,0,0,1)!=0&&setting_value(SET_CONTROL_MIXER_LAYOUT,0)==1);
 cfg_close();assert(g_remove(dir)==0&&g_mkdir(dir,0700)==0);
 const char*invalid="[controls]\nmixer_layout=unknown\n";
 assert(g_file_set_contents(path,invalid,-1,NULL));cfg_load();
 assert(cfg_cc_mixer_layout()==0);cfg_close();
 char*contents=NULL;assert(g_file_get_contents(path,&contents,NULL,NULL)&&!strcmp(contents,invalid));g_free(contents);
 g_remove(path);g_rmdir(dir);g_rmdir(root);g_free(path);g_free(dir);g_free(root);
}
