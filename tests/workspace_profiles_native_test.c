#include "config.h"
#include <assert.h>
#include <glib/gstdio.h>
#include <string.h>
#include <stdbool.h>
static bool reject_write;
gboolean __real_g_file_set_contents_full(const gchar*,const gchar*,gssize,GFileSetContentsFlags,int,GError**);
gboolean __wrap_g_file_set_contents_full(const gchar*path,const gchar*data,gssize n,GFileSetContentsFlags flags,int mode,GError**error){if(reject_write)return FALSE;return __real_g_file_set_contents_full(path,data,n,flags,mode,error);}
static char *read_file(const char *path){char *raw=NULL;assert(g_file_get_contents(path,&raw,NULL,NULL));return raw;}
static void key_write(const char *path,const char *group,const char *name,const char *value){GKeyFile*k=g_key_file_new();assert(g_key_file_load_from_file(k,path,G_KEY_FILE_KEEP_COMMENTS,NULL));g_key_file_set_string(k,group,name,value);assert(g_key_file_save_to_file(k,path,NULL));g_key_file_unref(k);}
int main(void){
 char *root=g_dir_make_tmp("sangui-workspaces-XXXXXX",NULL);assert(root);g_setenv("XDG_CONFIG_HOME",root,1);
 char *dir=g_build_filename(root,"sangui",NULL),*path=g_build_filename(dir,"config.ini",NULL);assert(!g_mkdir(dir,0700));
 assert(g_file_set_contents(path,"[wallpaper]\nmanaged=false\npalette-output=DP-2\nfit=contain\n[wallpaper:DP-2]\nfit=stretch\n[profile]\navatar_animated=false\n[notifications]\nenabled=false\n[agent-hub]\nprovider=custom\n[unrelated]\nkeep=original\n",-1,NULL));cfg_load();
 int out[2]={0};int pad=cfg_padding(),gap=cfg_gap();
 int resources=cfg_add_instance(M_RESOURCES,2,0);assert(resources>=10000&&cfg_instance_kind(resources)==M_RESOURCES&&!cfg_set_instance_option(resources,3));
 assert(cfg_workspace_action(5,0,0,out)==1&&out[0]==1&&out[1]==-1);assert(cfg_padding()==pad&&cfg_gap()==gap&&!strcmp(cfg_wallpaper_name(),"Pulse"));
 assert(cfg_workspace_action(7,0,0,out)==1&&out[0]==2&&out[1]==-1);assert(cfg_padding()==pad&&!strcmp(cfg_wallpaper_name(),"Pulse"));
 assert(cfg_workspace_action(3,2,0,out)==1&&out[0]==3&&out[1]==-1);assert(cfg_padding()==pad);
 char*raw=cfg_workspace_state();assert(strstr(raw,"Gaming")&&strstr(raw,"Gaming copy"));g_free(raw);
 char*before=read_file(path);reject_write=true;assert(cfg_workspace_action(1,2,0,out)<0);reject_write=false;char*failed=read_file(path);assert(!strcmp(before,failed)&&cfg_padding()==pad&&!strcmp(cfg_wallpaper_name(),"Pulse")&&out[1]==-1);g_free(before);g_free(failed);
 key_write(path,"unrelated","keep","manual change");
 assert(cfg_workspace_action(1,2,0,out)==2&&out[0]==2&&out[1]==1);assert(cfg_padding()==2&&cfg_gap()==2&&!strcmp(cfg_wallpaper_name(),"Pulse Angular"));
 raw=read_file(path);assert(strstr(raw,"keep=manual change")&&strstr(raw,"managed=false")&&strstr(raw,"enabled=false")&&strstr(raw,"provider=custom")&&strstr(raw,"palette-output=DP-2")&&strstr(raw,"fit=contain")&&strstr(raw,"fit=stretch")&&strstr(raw,"avatar_animated=false"));g_free(raw);
 assert(!cfg_set_padding(9));assert(cfg_workspace_action(1,1,1,out)==2&&out[0]==1&&out[1]==0);assert(cfg_padding()==pad&&cfg_instance_kind(resources)==M_RESOURCES&&cfg_instance_option(resources)==3);
 raw=cfg_workspace_state();assert(strstr(raw,"P\t2\t\"Gaming\"\t9\t2\t1\t"));g_free(raw);
 int weather=cfg_add_instance(M_WEATHER,2,0);assert(weather>=10000&&cfg_instance_kind(weather)==M_WEATHER);raw=read_file(path);assert(cfg_workspace_action(5,0,0,out)<0);char*weather_refused=read_file(path);assert(!strcmp(raw,weather_refused)&&cfg_instance_kind(weather)==M_WEATHER&&out[1]==-1);g_free(raw);g_free(weather_refused);assert(!cfg_remove_widget(weather));
 key_write(path,"panel","gap","11");raw=read_file(path);assert(cfg_workspace_action(1,3,0,out)<0);char*after=read_file(path);assert(!strcmp(raw,after)&&cfg_gap()==gap);g_free(raw);g_free(after);
 cfg_load();key_write(path,"workspace-profiles","state-v1","invalid");cfg_load();raw=read_file(path);assert(cfg_workspace_action(5,0,0,out)<0);after=read_file(path);assert(!strcmp(raw,after));g_free(raw);g_free(after);
 cfg_close();g_remove(path);g_rmdir(dir);g_rmdir(root);g_free(path);g_free(dir);g_free(root);
 g_print("PASS: native atomic manual workspace save/preset/clone/apply, live DND intent, prior presentation, unrelated manual changes preserved, failed write and stale/malformed state refused\n");
}
