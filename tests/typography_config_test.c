#include "config.h"
#include <assert.h>
#include <glib/gstdio.h>
#include <string.h>
static void family(const char *want){char *value=cfg_font_family();assert(value&&!strcmp(value,want));g_free(value);}
int main(void){
 char *root=g_dir_make_tmp("sangui-typography-XXXXXX",NULL);assert(root);
 g_setenv("XDG_CONFIG_HOME",root,1);cfg_load();family("Geist");assert(cfg_font_scale()==100);
 assert(cfg_set_font_family("DejaVu Sans")==0);family("DejaVu Sans");
 assert(cfg_set_font_scale(115)==0);assert(cfg_font_scale()==115);
 assert(cfg_set_font_family("bad\nname")!=0);family("DejaVu Sans");
 assert(cfg_set_font_family("")!=0);assert(cfg_set_font_scale(116)!=0);
 cfg_close();cfg_load();family("DejaVu Sans");assert(cfg_font_scale()==115);
 assert(cfg_set_font_family("System")==0);assert(cfg_set_font_scale(90)==0);
 cfg_close();cfg_load();family("System");assert(cfg_font_scale()==90);
 cfg_close();char*dir=g_build_filename(root,"sangui",NULL);char*path=g_build_filename(dir,"config.ini",NULL);
 assert(g_remove(path)==0);assert(g_rmdir(dir)==0);assert(g_rmdir(root)==0);g_free(path);g_free(dir);g_free(root);
}
