#define _GNU_SOURCE
#include "config.h"
#include "icons.h"
#include "settings_controls.h"
#include <assert.h>
#include <glib/gstdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static void put(const char*path,const char*data){char*d=g_path_get_dirname(path);assert(!g_mkdir_with_parents(d,0700));g_free(d);assert(g_file_set_contents(path,data,-1,NULL));}
static int find(const char*id){for(int i=0;i<cfg_icon_theme_count();i++)if(!strcmp(cfg_icon_theme_at(i),id))return i;return -1;}
int main(int argc,char**argv){
 (void)argv;
 char*tmp=g_dir_make_tmp("sangui-icons-XXXXXX",NULL);assert(tmp);char*user=g_build_filename(tmp,"user",NULL),*sys=g_build_filename(tmp,"sys",NULL),*conf=g_build_filename(tmp,"config",NULL);g_setenv("HOME",tmp,TRUE);g_setenv("XDG_DATA_HOME",user,TRUE);g_setenv("XDG_DATA_DIRS",sys,TRUE);g_setenv("XDG_CONFIG_HOME",conf,TRUE);
 assert(!g_mkdir_with_parents(sys,0700));char*mime=g_build_filename(sys,"mime",NULL);if(argc==1)assert(!symlink("/usr/share/mime",mime));g_free(mime);
 const char*manifest="[Icon Theme]\nName=Papirus Dark\nDirectories=48x48/apps\nInherits=Parent\n[48x48/apps]\nSize=48\n";
 char*p=g_build_filename(user,"icons/Papirus-Dark/index.theme",NULL);put(p,manifest);g_free(p);
 p=g_build_filename(sys,"icons/Papirus-Dark/index.theme",NULL);put(p,manifest);g_free(p);
 p=g_build_filename(sys,"icons/Parent/index.theme",NULL);put(p,"[Icon Theme]\nName=Parent\nDirectories=48x48/apps\n[48x48/apps]\nSize=48\n");g_free(p);
 p=g_build_filename(sys,"icons/Parent/48x48/apps/sangui-test.png",NULL);put(p,"");cairo_surface_t*red=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,48,48);cairo_t*paint=cairo_create(red);cairo_set_source_rgb(paint,1,0,0);cairo_paint(paint);assert(cairo_surface_write_to_png(red,p)==CAIRO_STATUS_SUCCESS);cairo_destroy(paint);cairo_surface_destroy(red);g_free(p);
 p=g_build_filename(sys,"icons/Parent/48x48/apps/sangui-corrupt.png",NULL);put(p,"invalid PNG data");g_free(p);
 p=g_build_filename(user,"icons/Hidden/index.theme",NULL);put(p,"[Icon Theme]\nName=Hidden\nHidden=true\nDirectories=apps\n");g_free(p);
 p=g_build_filename(user,"icons/Invalid/index.theme",NULL);put(p,"[other]\nName=Invalid\n");g_free(p);
 cfg_load();cfg_icon_themes_refresh();assert(!strcmp(cfg_icon_theme(),"hicolor"));assert(find("hicolor")==0&&find("Papirus-Dark")>0&&find("Parent")>0&&find("Hidden")<0&&find("Invalid")<0);assert(cfg_icon_theme_count()==3);
 assert(cfg_icon_theme_matches(find("Papirus-Dark"),"papirus dark"));assert(!cfg_icon_theme_matches(find("Parent"),"papirus"));
 assert(!setting_write(SET_APP_ICON_THEME,0,find("Papirus-Dark"),1));assert(!setting_write(SET_NOTICE_BELL,0,1,1));assert(!setting_write(SET_NOTICE_MARGIN_TOP,0,32,1));assert(!setting_write(SET_NOTICE_MARGIN_RIGHT,0,48,1));assert(cfg_set_notification_margin(0,97)<0);const char*names[]={"DP-1","DP-2"};cfg_video_outputs(names,2);assert(!setting_write(SET_NOTICE_OUTPUT,0,2,1));assert(cfg_notification_output_index()==2);assert(!cfg_set_theme_border("#112233"));assert(cfg_theme_border()==0x112233);assert(cfg_set_theme_border("invalid")<0);
 cfg_load();assert(cfg_theme_border()==0x112233);assert(!cfg_set_theme_border(""));cfg_video_outputs(names,2);assert(!strcmp(cfg_icon_theme(),"Papirus-Dark")&&!cfg_notification_bell_left()&&cfg_notification_margin(0)==32&&cfg_notification_margin(1)==48&&cfg_notification_output_index()==2);
 cairo_surface_t*s=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,48,48);cairo_t*cr=cairo_create(s);GIcon*i=g_themed_icon_new("sangui-test");assert(icon_draw(cr,i,0,0,48));g_object_unref(i);cairo_surface_flush(s);assert((*(uint32_t*)cairo_image_surface_get_data(s)&0xffffff)==0xff0000);i=g_themed_icon_new("sangui-corrupt");assert(!icon_draw(cr,i,0,0,48));g_object_unref(i);cairo_surface_flush(s);assert((*(uint32_t*)cairo_image_surface_get_data(s)&0xffffff)==0xff0000);cairo_destroy(cr);cairo_surface_destroy(s);
 p=g_build_filename(conf,"sangui/config.ini",NULL);put(p,"[appearance]\nicons=MissingTheme\n");cfg_load();cfg_icon_themes_refresh();assert(!strcmp(cfg_icon_theme(),"MissingTheme")&&find("MissingTheme")>0);assert(cfg_set_icon_theme("../escape")<0);g_free(p);icons_clear();cfg_close();g_free(user);g_free(sys);g_free(conf);g_free(tmp);return 0;
}
