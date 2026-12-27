#define _GNU_SOURCE
#include "../native/config.h"
#include <assert.h>
#include <glib/gstdio.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
int main(void){
 char dir[]="/tmp/sangui-video-cfg-XXXXXX";assert(mkdtemp(dir));g_setenv("XDG_CONFIG_HOME",dir,TRUE);
 cfg_load();assert(!cfg_wallpaper_managed());assert(!strcmp(cfg_wallpaper_name(),"Pulse"));
 const char*names[]={"DP-1","HDMI-A-1","all","DP-1","DP-2"};
 assert(cfg_video_outputs(names,5)==1);assert(cfg_video_output_count()==3);
 assert(!strcmp(cfg_video_selected(),"DP-1"));assert(!cfg_video_enabled("DP-1"));
 char path[512];snprintf(path,sizeof path,"%s/a ' b; &.mp4",dir);assert(g_file_set_contents(path,"fake",4,NULL));
 assert(cfg_video_set_path("DP-1",0,"https://example.com/a.mp4")<0);
 assert(cfg_video_set_enabled("DP-1",1)<0);
 assert(!cfg_video_set_path("DP-1",0,path));assert(!cfg_video_enabled("DP-1"));
 uint64_t before=cfg_video_revision("DP-1");
 assert(!cfg_video_set_enabled("DP-1",1));assert(cfg_video_revision("DP-1")>before);
 assert(!cfg_video_enabled("HDMI-A-1"));assert(!cfg_wallpaper_managed());
 assert(!cfg_video_set_hwdec("DP-1",1));assert(cfg_video_hwdec("DP-1")==1);
 uint64_t rev=cfg_video_revision("DP-1");cfg_save();cfg_load();assert(cfg_video_revision("DP-1")==rev);
 assert(!cfg_video_retry("DP-1"));assert(cfg_video_revision("DP-1")>rev);
 assert(!cfg_video_set_path("DP-1",1,""));assert(cfg_video_enabled("DP-1"));
 char*file=cfg_video_path("DP-1",0);assert(!strcmp(file,path));g_free(file);
 assert(!cfg_video_select(1));assert(!strcmp(cfg_video_selected(),"HDMI-A-1"));
 const char*missing[]={"DP-1","DP-2"};assert(cfg_video_outputs(missing,2)==1);assert(!strcmp(cfg_video_selected(),"DP-1"));
 assert(!cfg_video_set_path("DP-1",0,""));assert(!cfg_video_enabled("DP-1"));
 cfg_close();g_remove(path);char*ini=g_build_filename(dir,"sangui","config.ini",NULL);g_remove(ini);g_free(ini);char*sub=g_build_filename(dir,"sangui",NULL);g_rmdir(sub);g_free(sub);g_rmdir(dir);
 puts("video config: default, exact outputs, validation, explicit enable, revision, retry and reload passed");return 0;
}
