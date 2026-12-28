#define _GNU_SOURCE
#include "config.h"
#include <glib/gstdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
static char *root,*media;
int fixture_open(void){
 if(root)return -1;root=g_dir_make_tmp("sangui-blood-config-XXXXXX",NULL);if(!root)return -1;
 if(!g_setenv("XDG_CONFIG_HOME",root,TRUE)||g_strcmp0(g_get_user_config_dir(),root))return -1;cfg_load();return 0;
}
int fixture_close(void){
 if(!root)return 0;cfg_close();char*dir=g_build_filename(root,"sangui",NULL),*path=g_build_filename(dir,"config.ini",NULL);
 int ok=!media||g_remove(media)==0;g_clear_pointer(&media,g_free);ok=(g_unlink(path)==0)&&ok;ok=(g_rmdir(dir)==0)&&ok;ok=g_rmdir(root)==0&&ok;g_free(path);g_free(dir);g_clear_pointer(&root,g_free);return ok?0:-1;
}
int fixture_notification_output_none(void){char*p=cfg_notification_output();int none=p==NULL;g_free(p);return none;}

static int32_t copy(const char*value,uint8_t*out,size_t cap){size_t n=value?strlen(value):0;if(!value||n>cap||n>INT32_MAX)return -1;if(n)memcpy(out,value,n);return (int32_t)n;}
int32_t fixture_wallpaper_name(uint8_t*out,size_t cap){return copy(cfg_wallpaper_name(),out,cap);}
int32_t fixture_video_selected(uint8_t*out,size_t cap){return copy(cfg_video_selected(),out,cap);}
int32_t fixture_video_path(const char*name,int32_t poster,uint8_t*out,size_t cap){char*p=cfg_video_path(name,poster);int32_t n=copy(p,out,cap);g_free(p);return n;}
int32_t fixture_video_outputs(const uint8_t*text,size_t n){if(n>512||memchr(text,0,n))return -1;char*s=g_strndup((const char*)text,n);char**names=g_strsplit(s,"\n",-1);int32_t rc=cfg_video_outputs((const char*const*)names,g_strv_length(names));g_strfreev(names);g_free(s);return rc;}
int32_t fixture_video_set_path(const char*name,int32_t poster,const uint8_t*text,size_t n){if(n>4095||(n&&memchr(text,0,n)))return -1;char*p=n?g_strndup((const char*)text,n):g_strdup("");int32_t rc=cfg_video_set_path(name,poster,p);g_free(p);return rc;}
int32_t fixture_create_media(uint8_t*out,size_t cap){if(!root||media)return -1;media=g_build_filename(root,"a ' b; &.mp4",NULL);if(!g_file_set_contents(media,"fake",4,NULL))return -1;return copy(media,out,cap);}
int32_t fixture_seed_ini(const uint8_t*text,size_t n){
 if(!root||n>4096||(n&&memchr(text,0,n)))return -1;cfg_close();
 char*dir=g_build_filename(root,"sangui",NULL),*path=g_build_filename(dir,"config.ini",NULL);
 int ok=g_mkdir_with_parents(dir,0700)==0&&g_file_set_contents(path,(const char*)text,n,NULL);
 g_free(path);g_free(dir);if(ok)cfg_load();return ok?0:-1;
}
int32_t fixture_root(uint8_t*out,size_t cap){return copy(root,out,cap);}
int32_t fixture_module_name(int id,uint8_t*out,size_t cap){return copy(cfg_module_name(id),out,cap);}
int32_t fixture_plugin_text(int id,uint8_t*out,size_t cap){return copy(cfg_sdk_plugin_text(id),out,cap);}
int32_t fixture_place_set(const char*id,const char*label,const uint8_t*text,size_t n,const char*icon){
 if(n>4095||(n&&memchr(text,0,n)))return -1;
 char*p=g_strndup((const char*)text,n);int rc=cfg_start_place_set(id,label,p,icon);g_free(p);return rc;
}
int32_t fixture_place_path(const char*id,uint8_t*out,size_t cap){char*p=cfg_start_place_path(id);int32_t rc=copy(p,out,cap);g_free(p);return rc;}
int32_t fixture_place_count(void){char**v=cfg_start_places_ids();int n=v?(int)g_strv_length(v):-1;g_strfreev(v);return n;}
int32_t fixture_place_id(int i,uint8_t*out,size_t cap){char**v=cfg_start_places_ids();int32_t rc=v&&i>=0&&(gsize)i<g_strv_length(v)?copy(v[i],out,cap):-1;g_strfreev(v);return rc;}
int32_t fixture_place_order(const uint8_t*text,size_t n){
 if(n>1024||(n&&memchr(text,0,n)))return -1;
 char*s=g_strndup((const char*)text,n);char**v=g_strsplit(s,"\n",-1);
 int rc=cfg_start_places_set_ids((const char*const*)v,g_strv_length(v));g_strfreev(v);g_free(s);return rc;
}
