#define _GNU_SOURCE
#include "config.h"
#include "config_policy_abi.h"
#include <stddef.h>
#include <glib/gstdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
static GKeyFile *key;
static char *profile_valid_path;static struct stat profile_valid_stamp;static bool profile_valid_result;
static char *root,*file,*theme_dir,*bg_dir;
static GPtrArray *themes,*backgrounds,*wallpapers;
static GPtrArray*icon_themes;
static char *wallpaper;static unsigned wallpaper_rev,palette_rev;
static void video_reload(void);
static void video_clear(void);
static int modules[32], nm, language, labels, motion;
static int undo_nm=-1;
static char *theme,*icons,*background,*runner_manifest;
static uint32_t display_colors[11];static bool display_palette;
static uint32_t colors[7],on_accent,focus_color,focus_override;static bool on_accent_valid,focus_override_valid;
static const char*names[]={NULL,"workspaces","start","tasks","wm-layout","language","clock","settings","tray","spacer","screenshot","runner",[M_AGENT_HUB]="agent-hub",[M_CLIPBOARD]="clipboard",[M_CPU]="cpu",[M_MEMORY]="memory",[M_GPU]="gpu",[M_DISK]="disk",[M_NETWORK]="network",[M_MEDIA]="media",[M_RESOURCES]="resources"};
static const char*color_names[]={"background","panel","card","accent","text","muted","line"};
static char**tray_lists[2],**tray_forced;
static const char*builtin[]={"Sangui","Tundra","Paper"};
static struct {char*id,*label,*command;char text[257];bool active;} plugins[16];static int np;
static bool name_policy(const char*s,int kind){return s&&sangui_shm_cfg_name_allowed((const uint8_t*)s,strlen(s),kind)!=0;}
static bool safe_name(const char*s){return name_policy(s,0);}
static bool text_policy(const char*s,int kind){return s&&sangui_shm_cfg_text_kind((const uint8_t*)s,strlen(s),kind)!=0;}
static gsize list_len(char**v){return v?g_strv_length(v):0;}
typedef int (*list_predicate)(const char*);
/* Native string identities are borrowed only during planning; the accepted
 * result is copied for GKeyFile ownership. Blood never observes GLib pointers. */
static int32_t token_for(GHashTable*table,GPtrArray*values,const char*s){
 if(!s)return 0;int32_t token=GPOINTER_TO_INT(g_hash_table_lookup(table,s));if(token)return token;
 if(values->len>=G_MAXINT)return 0;g_ptr_array_add(values,(gpointer)s);token=(int32_t)values->len;g_hash_table_insert(table,(gpointer)s,GINT_TO_POINTER(token));return token;
}
static char** list_plan(enum cfg_list_op op,const char*const*old,gsize on,list_predicate old_valid,const char*const*requested,gsize rn,list_predicate request_valid,const char*extra,int limit){
 if(on>G_MAXINT||rn>G_MAXINT||on+rn>=G_MAXINT||(!old&&on)||(!requested&&rn))return NULL;
 GHashTable*table=g_hash_table_new(g_str_hash,g_str_equal);GPtrArray*values=g_ptr_array_new();
 gsize cap=limit>0?(gsize)limit:on+rn+1;int32_t*result=g_new0(int32_t,cap+1);int32_t extra_token=token_for(table,values,extra),n;
 if(limit>0&&(op==CFG_LIST_TRAY||op==CFG_LIST_FORCED||op==CFG_LIST_FILTER)){
   int rc=0;
   for(int source=0;source<2&&rc>=0&&rc!=2;source++){
     const char*const*list=source?old:requested;gsize len=source?on:rn;list_predicate valid=source?old_valid:request_valid;
     for(gsize i=0;i<len&&rc>=0&&rc!=2;i++){int32_t token=!valid||valid(list[i])?token_for(table,values,list[i]):0;rc=sangui_shm_cfg_list_stream(op,source,token,extra_token,result,cap+1);}
   }
   n=rc<0?-1:result[0];
 }else{
   int32_t*a=g_new0(int32_t,on),*b=g_new0(int32_t,rn);
   for(gsize i=0;i<on;i++)if(!old_valid||old_valid(old[i]))a[i]=token_for(table,values,old[i]);
   for(gsize i=0;i<rn;i++)if(!request_valid||request_valid(requested[i]))b[i]=token_for(table,values,requested[i]);
   n=sangui_shm_cfg_list_plan(op,a,on,b,rn,extra_token,limit,result+1,cap);g_free(a);g_free(b);
 }
 char**out=NULL;
 if(n>=0&&(gsize)n<=cap){out=g_new0(char*,(gsize)n+1);for(int i=0;i<n;i++){int32_t token=result[i+1];if(token<1||(guint)token>values->len){g_strfreev(out);out=NULL;break;}out[i]=g_strdup(g_ptr_array_index(values,token-1));}}
 g_free(result);g_ptr_array_free(values,TRUE);g_hash_table_unref(table);return out;
}
static int nonempty(const char*s){return s&&*s;}
static int effect_text(const char*s){return sangui_shm_cfg_effect_text((const uint8_t*)s,s?strlen(s):0);}
static void free_strings(void){
 g_clear_pointer(&icon_themes,g_ptr_array_unref);
 for(int i=0;i<2;i++){g_strfreev(tray_lists[i]);tray_lists[i]=NULL;}g_strfreev(tray_forced);tray_forced=NULL;
 g_clear_pointer(&theme,g_free);g_clear_pointer(&icons,g_free);g_clear_pointer(&background,g_free);g_clear_pointer(&runner_manifest,g_free);
 if(themes)g_ptr_array_free(themes,TRUE);themes=NULL;if(backgrounds)g_ptr_array_free(backgrounds,TRUE);backgrounds=NULL;
 if(wallpapers)g_ptr_array_free(wallpapers,TRUE);wallpapers=NULL;g_clear_pointer(&wallpaper,g_free);
 for(int i=0;i<np;i++){g_free(plugins[i].id);g_free(plugins[i].label);g_free(plugins[i].command);}np=0;
}
static void collect(const char*dir,GPtrArray*a,const char*ext){
 GDir*d=g_dir_open(dir,0,NULL);if(!d)return;const char*n;
 while(a->len<64&&(n=g_dir_read_name(d))){
   if(!g_str_has_suffix(n,ext))continue;char*base=g_strndup(n,strlen(n)-strlen(ext));
   if(safe_name(base)){bool dup=false;for(guint i=0;i<a->len;i++)if(!strcmp(base,g_ptr_array_index(a,i)))dup=true;if(!dup)g_ptr_array_add(a,base);else g_free(base);}
   else g_free(base);
 }g_dir_close(d);
}
static uint32_t parse_color(const char*s,uint32_t fallback){return s?sangui_shm_cfg_hex_color((const uint8_t*)s,strlen(s),fallback):fallback;}
static void palette_load_builtin(int i){for(int r=0;r<7;r++)colors[r]=sangui_shm_cfg_builtin_color(i,r);}
static void theme_load(void){
 palette_rev++;on_accent_valid=false;focus_override_valid=false;palette_load_builtin(0);focus_color=colors[C_LINE];
 for(int i=0;i<3;i++)if(!strcmp(theme,builtin[i])){palette_load_builtin(i);return;}
 if(!safe_name(theme))return;
 char*p=g_strdup_printf("%s/%s.ini",theme_dir,theme);GKeyFile*k=g_key_file_new();
 if(g_key_file_load_from_file(k,p,G_KEY_FILE_NONE,NULL)){
   for(int i=0;i<7;i++){char*v=g_key_file_get_string(k,"colors",color_names[i],NULL);colors[i]=parse_color(v,colors[i]);g_free(v);}
   char*v=g_key_file_get_string(k,"colors","focus",NULL);uint32_t f=parse_color(v,0x1000000);g_free(v);if(f<=0xffffff){focus_override=f;focus_override_valid=true;}
 }
 g_key_file_unref(k);g_free(p);
}
/* Legacy .ini command plugins cannot establish SDK permissions. No load or execution. */
static void plugins_load(void){np=0;}
static int sdk_plugin_type(const char*n){for(int i=0;i<np;i++)if(plugins[i].active&&!strcmp(n,plugins[i].id))return M_PLUGIN+i;return 0;}
static int id_for(const char*n){if(!strcmp(n,"controls"))return M_CONTROLS;if(!strcmp(n,"weather"))return M_WEATHER;if(!strcmp(n,"screenshot"))return 0;for(int i=1;i<=M_RESOURCES;i++)if(names[i]&&!strcmp(n,names[i]))return i;return 0;}
#include "widget_instance_config.inc"
static bool notification_bell_left=true;
static bool desktop_edit;static uint64_t desktop_revision;
static void animation_load(void);
void cfg_load(void){
 desktop_edit=false;desktop_revision++;
 g_clear_pointer(&profile_valid_path,g_free); if(!root){root=g_build_filename(g_get_user_config_dir(),"sangui",NULL);file=g_build_filename(root,"config.ini",NULL);theme_dir=g_build_filename(root,"themes",NULL);bg_dir=g_build_filename(root,"backgrounds",NULL);}
 if(key)g_key_file_unref(key);key=g_key_file_new();free_strings();
 g_key_file_load_from_file(key,file,G_KEY_FILE_KEEP_COMMENTS,NULL);
 g_key_file_remove_key(key,"runner-providers","chatgpt",NULL);
 char*old_effect=g_key_file_get_string(key,"effects","preset",NULL);
 if(effect_text(old_effect)==2)g_key_file_set_string(key,"effects","preset","Soft");
 g_free(old_effect);
 tray_lists[0]=g_key_file_get_string_list(key,"tray","visible",NULL,NULL);tray_lists[1]=g_key_file_get_string_list(key,"tray","hidden",NULL,NULL);tray_forced=g_key_file_get_string_list(key,"tray","forced-visible",NULL,NULL);
 theme=g_key_file_get_string(key,"appearance","theme",NULL);if(!safe_name(theme)){g_free(theme);theme=g_strdup("Sangui");}
 icons=g_key_file_get_string(key,"appearance","icons",NULL);if(!safe_name(icons)){g_free(icons);icons=g_strdup("hicolor");}
 background=g_key_file_get_string(key,"appearance","background",NULL);if(!background)background=g_strdup("");
 language=g_key_file_has_key(key,"panel","language",NULL)?g_key_file_get_integer(key,"panel","language",NULL):1;
 labels=g_key_file_get_boolean(key,"panel","labels",NULL);motion=!g_key_file_has_key(key,"appearance","motion",NULL)||g_key_file_get_boolean(key,"appearance","motion",NULL);if(language<0||language>2)language=0;
 themes=g_ptr_array_new_with_free_func(g_free);for(int i=0;i<3;i++)g_ptr_array_add(themes,g_strdup(builtin[i]));collect(theme_dir,themes,".ini");
 backgrounds=g_ptr_array_new_with_free_func(g_free);
 const char*bg_presets[]={"","Wallpaper","Pulse","Pulse Angular"};for(int i=0;i<4;i++)g_ptr_array_add(backgrounds,g_strdup(bg_presets[i]));
 GDir*d=g_dir_open(bg_dir,0,NULL);if(d){const char*n;while(backgrounds->len<64&&(n=g_dir_read_name(d)))if(g_str_has_suffix(n,".png")||g_str_has_suffix(n,".jpg")||g_str_has_suffix(n,".jpeg")||g_str_has_suffix(n,".webp"))g_ptr_array_add(backgrounds,g_build_filename(bg_dir,n,NULL));g_dir_close(d);}
 if(g_path_is_absolute(background)){bool found=false;for(guint i=0;i<backgrounds->len;i++)if(!strcmp(background,g_ptr_array_index(backgrounds,i)))found=true;if(!found)g_ptr_array_add(backgrounds,g_strdup(background));}
 wallpaper=g_key_file_get_string(key,"wallpaper","selected",NULL);if(!wallpaper||!*wallpaper){g_free(wallpaper);wallpaper=g_strdup("Pulse");}
 wallpapers=g_ptr_array_new_with_free_func(g_free);g_ptr_array_add(wallpapers,g_strdup("Pulse"));g_ptr_array_add(wallpapers,g_strdup("Pulse Angular"));
 char*wall_dir=g_build_filename(root,"wallpapers",NULL);GDir*wd=g_dir_open(wall_dir,0,NULL);
 if(wd){const char*n;while(wallpapers->len<66&&(n=g_dir_read_name(wd)))if(g_str_has_suffix(n,".png")||g_str_has_suffix(n,".jpg")||g_str_has_suffix(n,".jpeg")||g_str_has_suffix(n,".webp"))g_ptr_array_add(wallpapers,g_build_filename(wall_dir,n,NULL));g_dir_close(wd);}g_free(wall_dir);
 if(g_path_is_absolute(wallpaper)){bool found=false;for(guint i=0;i<wallpapers->len;i++)if(!strcmp(wallpaper,g_ptr_array_index(wallpapers,i)))found=true;if(!found)g_ptr_array_add(wallpapers,g_strdup(wallpaper));}wallpaper_rev++;
 char*manifest=g_build_filename(root,"runner-providers.tsv",NULL);struct stat mst;gsize manifest_size=0;
 if(!stat(manifest,&mst)&&S_ISREG(mst.st_mode)&&mst.st_size<=16384&&mst.st_size>=0&&g_file_get_contents(manifest,&runner_manifest,&manifest_size,NULL))
   if(manifest_size>16384||strlen(runner_manifest)!=manifest_size||!g_utf8_validate(runner_manifest,manifest_size,NULL))g_clear_pointer(&runner_manifest,g_free);
 g_free(manifest);plugins_load();nm=0;undo_nm=-1;gsize len=0;char**list=g_key_file_get_string_list(key,"panel","modules",&len,NULL);
 if(list&&!g_key_file_has_group(key,"zones")){
   const char*old[]={"workspaces","spacer","start","tasks","wm-layout","language","tray","clock","settings"};
   bool legacy=len==9||len==10;
   if(legacy)for(gsize i=0;i<len;i++){const char*expected=len==10&&i==8?"screenshot":old[i-(len==10&&i==9)];if(strcmp(list[i],expected))legacy=false;}
   if(legacy){g_strfreev(list);list=NULL;}
 }
 if(list){for(gsize i=0;i<len&&nm<32;i++){int id=id_for(list[i]);if(id)modules[nm++]=id;}g_strfreev(list);}
 else {int def[]={M_WORKSPACES,M_START,M_RUNNER,M_TASKS,M_WM_LAYOUT,M_LANGUAGE,M_TRAY,M_CLOCK};nm=sizeof def/sizeof def[0];memcpy(modules,def,sizeof def);}
 wi_load();theme_load();video_reload();animation_load();char*bell=g_key_file_get_string(key,"notifications","bell-side",NULL);notification_bell_left=g_strcmp0(bell,"right")!=0;g_free(bell);
}
void cfg_close(void){desktop_edit=false;desktop_revision++;display_palette=false;g_clear_pointer(&profile_valid_path,g_free);video_clear();if(key)g_key_file_unref(key);key=NULL;free_strings();g_clear_pointer(&root,g_free);g_clear_pointer(&file,g_free);g_clear_pointer(&theme_dir,g_free);g_clear_pointer(&bg_dir,g_free);}
int cfg_save(void){
 if(!key||g_mkdir_with_parents(root,0700)<0)return -1;
 if(!wi_save())return -1;const char*list[32];for(int i=0;i<nm;i++)list[i]=cfg_module_name(wi_type(items+i));
 g_key_file_set_string_list(key,"panel","modules",list,nm);
 g_key_file_set_integer(key,"panel","language",language);g_key_file_set_boolean(key,"panel","labels",labels);g_key_file_set_boolean(key,"appearance","motion",motion);g_key_file_set_string(key,"appearance","theme",theme);g_key_file_set_string(key,"appearance","icons",icons);g_key_file_set_string(key,"appearance","background",background);
 gsize len=0;char*data=g_key_file_to_data(key,&len,NULL);bool ok=g_file_set_contents(file,data,(gssize)len,NULL);g_free(data);return ok?0:-1;
}
static bool font_family_valid(const char *family){
 if(!family||!*family||strlen(family)>128||!g_utf8_validate(family,-1,NULL))return false;
 for(const char*p=family;*p;p=g_utf8_next_char(p))if(g_unichar_iscntrl(g_utf8_get_char(p)))return false;
 return true;
}
char *cfg_font_family(void){
 char *family=key?g_key_file_get_string(key,"appearance","font-family",NULL):NULL;
 if(!font_family_valid(family)){g_free(family);return g_strdup("Geist");}
 return family;
}
int cfg_font_scale(void){
 if(!key)return 100;GError*error=NULL;int value=g_key_file_get_integer(key,"appearance","font-scale",&error);
 if(error){g_error_free(error);return 100;}
 return value>=90&&value<=115?value:100;
}
static int font_write(const char*k,const char*value){
 if(!key)return -1;char*old=g_key_file_get_value(key,"appearance",k,NULL);
 g_key_file_set_string(key,"appearance",k,value);int rc=cfg_save();
 if(rc){if(old)g_key_file_set_value(key,"appearance",k,old);else g_key_file_remove_key(key,"appearance",k,NULL);}g_free(old);return rc;
}
int cfg_set_font_family(const char*family){return font_family_valid(family)?font_write("font-family",family):-1;}
int cfg_set_font_scale(int scale){if(scale<90||scale>115)return -1;char number[4];snprintf(number,sizeof number,"%d",scale);return font_write("font-scale",number);}
#ifndef SANGUI_CONFIG_NO_GOOGLE
static int google_config_save(void *unused){(void)unused;return cfg_save();}
int cfg_google_calendar_read(GoogleCalendarConfig *out){return google_calendar_config_read(key,out);}
int cfg_google_calendar_write(const GoogleCalendarConfig *value){return google_calendar_config_apply(key,value,google_config_save,NULL);}
#endif
/* Presentation-only profile. The locker's PAM account is unchanged. */
static bool profile_name_valid(const char *value){
 if(!value||strlen(value)>128||!g_utf8_validate(value,-1,NULL)||g_utf8_strlen(value,-1)>64)return false;
 for(const char*p=value;*p;p=g_utf8_next_char(p))if(g_unichar_iscntrl(g_utf8_get_char(p))||g_unichar_type(g_utf8_get_char(p))==G_UNICODE_FORMAT)return false;
 return true;
}
static bool profile_avatar_path_valid(const char *path){
 if(!path||!*path||strlen(path)>255||!g_path_is_absolute(path)||!g_utf8_validate(path,-1,NULL))return false;
 for(const char*p=path;*p;p=g_utf8_next_char(p))if(g_unichar_iscntrl(g_utf8_get_char(p)))return false;
 return true;
}
static bool selected_image_valid(const char*path){
 if(!path||!*path||strlen(path)>4095||!g_path_is_absolute(path)||!g_utf8_validate(path,-1,NULL))return false;
 for(const char*p=path;*p;p=g_utf8_next_char(p))if(g_unichar_iscntrl(g_utf8_get_char(p)))return false;
 int fd=open(path,O_RDONLY|O_CLOEXEC|O_NOFOLLOW|O_NONBLOCK);if(fd<0)return false;struct stat st;
 if(fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_size<=0||st.st_size>64*1024*1024){close(fd);return false;}
 size_t len=MIN((size_t)st.st_size,256*1024u),at=0;unsigned char*data=g_try_malloc(len);if(!data){close(fd);return false;}
 while(at<len){ssize_t n=read(fd,data+at,len-at);if(n<0&&errno==EINTR)continue;if(n<=0)break;at+=(size_t)n;}close(fd);
 bool ok=at==len&&sangui_shm_cfg_image_allowed(data,len,1);
 g_free(data);return ok;
}
static unsigned char *profile_avatar_read(const char*path,gsize *out){
 if(out)*out=0;if(!profile_avatar_path_valid(path))return NULL;
 int fd=open(path,O_RDONLY|O_CLOEXEC|O_NOFOLLOW|O_NONBLOCK);if(fd<0)return NULL;
 struct stat st;if(fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_size<=0||st.st_size>8*1024*1024){close(fd);return NULL;}
 size_t len=(size_t)st.st_size,at=0;unsigned char*data=g_try_malloc(len);if(!data){close(fd);return NULL;}
 while(at<len){ssize_t n=read(fd,data+at,len-at);if(n<0&&errno==EINTR)continue;if(n<=0)break;at+=(size_t)n;}
 close(fd);if(at!=len||!sangui_shm_cfg_image_allowed(data,len,0)){g_free(data);return NULL;}if(out)*out=len;return data;
}
char *cfg_profile_name(void){
 char*p=key?g_key_file_get_string(key,"profile","display_name",NULL):NULL;
 if(!profile_name_valid(p)){g_free(p);return g_strdup("");}return p;
}
char *cfg_profile_avatar(void){
 char*p=key?g_key_file_get_string(key,"profile","avatar_path",NULL):NULL;
 struct stat st;if(!profile_avatar_path_valid(p)||lstat(p,&st)||!S_ISREG(st.st_mode)||st.st_size<=0||st.st_size>8*1024*1024){g_free(p);return g_strdup("");}
 if(!profile_valid_path||strcmp(profile_valid_path,p)||st.st_dev!=profile_valid_stamp.st_dev||st.st_ino!=profile_valid_stamp.st_ino||st.st_size!=profile_valid_stamp.st_size||st.st_mtim.tv_sec!=profile_valid_stamp.st_mtim.tv_sec||st.st_mtim.tv_nsec!=profile_valid_stamp.st_mtim.tv_nsec||st.st_ctim.tv_sec!=profile_valid_stamp.st_ctim.tv_sec||st.st_ctim.tv_nsec!=profile_valid_stamp.st_ctim.tv_nsec){
   g_free(profile_valid_path);profile_valid_path=g_strdup(p);profile_valid_stamp=st;
   unsigned char*data=profile_avatar_read(p,NULL);profile_valid_result=data!=NULL;g_free(data);
 }
 if(!profile_valid_result){g_free(p);return g_strdup("");}return p;
}
unsigned char *cfg_profile_avatar_bytes(gsize *len){
 char*p=key?g_key_file_get_string(key,"profile","avatar_path",NULL):NULL;
 unsigned char*data=profile_avatar_read(p,len);g_free(p);return data;
}
int cfg_profile_greeting(void){return key&&g_key_file_get_boolean(key,"profile","lock_greeting",NULL);}
static int profile_set_string(const char*k,const char*value){
 if(!key)return -1;char*before=g_key_file_get_string(key,"profile",k,NULL);
 if(*value)g_key_file_set_string(key,"profile",k,value);else g_key_file_remove_key(key,"profile",k,NULL);
 int r=cfg_save();if(r){if(before)g_key_file_set_string(key,"profile",k,before);else g_key_file_remove_key(key,"profile",k,NULL);}g_free(before);return r;
}
int cfg_set_profile_name(const char*name){return profile_name_valid(name)?profile_set_string("display_name",name):-1;}
int cfg_profile_avatar_animation(void){return key&&g_key_file_get_boolean(key,"profile","avatar_animated",NULL);}
char *cfg_profile_avatar_source(void){
 char*p=key&&cfg_profile_avatar_animation()?g_key_file_get_string(key,"profile","avatar_source",NULL):NULL;
 if(profile_avatar_path_valid(p))return p;g_free(p);return cfg_profile_avatar();
}
static bool profile_owned_dir(int fd,bool private){struct stat st;return fd>=0&&!fstat(fd,&st)&&S_ISDIR(st.st_mode)&&st.st_uid==getuid()&&!(st.st_mode&(private?0077:0022));}
static int profile_open_dir(int parent,const char*name,bool create){
 int fd=openat(parent,name,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
 if(fd<0&&errno==ENOENT&&create){if(mkdirat(parent,name,0700)<0&&errno!=EEXIST)return -1;fd=openat(parent,name,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);}return fd;
}
int cfg_profile_avatar_storage(int create,char**directory){
 if(directory)*directory=NULL;const char*xdg=g_get_user_config_dir();if(!xdg||!g_path_is_absolute(xdg))return -1;
 char*canonical=g_canonicalize_filename(xdg,NULL);char*lexical=g_strdup(xdg);size_t n=strlen(lexical);while(n>1&&lexical[n-1]=='/')lexical[--n]=0;
 if(strcmp(canonical,lexical)){g_free(canonical);g_free(lexical);return -1;}g_free(lexical);
 int fd=open("/",O_RDONLY|O_DIRECTORY|O_CLOEXEC);char**parts=g_strsplit(canonical,"/",-1);
 for(int i=0;fd>=0&&parts[i];i++)if(*parts[i]){int next=profile_open_dir(fd,parts[i],create!=0);close(fd);fd=next;}g_strfreev(parts);
 if(!profile_owned_dir(fd,false)){if(fd>=0)close(fd);g_free(canonical);return -1;}
 int app=profile_open_dir(fd,"sangui",create!=0);close(fd);if(!profile_owned_dir(app,false)){if(app>=0)close(app);g_free(canonical);return -1;}
 int cache=profile_open_dir(app,"avatars",create!=0);close(app);if(!profile_owned_dir(cache,true)){if(cache>=0)close(cache);g_free(canonical);return -1;}
 if(directory)*directory=g_build_filename(canonical,"sangui","avatars",NULL);g_free(canonical);return cache;
}
static bool profile_generated_name(const char*base){
 if(!g_str_has_prefix(base,"avatar-motion-")||!g_str_has_suffix(base,".png"))return false;
 size_t n=strlen(base);if(n==24){for(int i=14;i<20;i++)if(!g_ascii_isalnum(base[i]))return false;return true;}
 if(n!=54)return false;char uuid[37];memcpy(uuid,base+14,36);uuid[36]=0;return g_uuid_string_is_valid(uuid);
}
static void profile_remove_import(const char*path){
 if(!path||!*path)return;char*dir=NULL;int fd=cfg_profile_avatar_storage(0,&dir);if(fd<0)return;
 char*parent=g_path_get_dirname(path),*base=g_path_get_basename(path);struct stat st;
 if(!strcmp(dir,parent)&&profile_generated_name(base)&&!fstatat(fd,base,&st,AT_SYMLINK_NOFOLLOW)&&S_ISREG(st.st_mode)&&st.st_uid==getuid()&&!(st.st_mode&0077))unlinkat(fd,base,0);
 close(fd);g_free(dir);g_free(parent);g_free(base);
}
static int profile_set_avatar(const char*path,const char*source,bool motion){
 if(!key||!path)return -1;const char*names[]={"avatar_path","avatar_animated","avatar_source"};char*old[3];for(int i=0;i<3;i++)old[i]=g_key_file_get_value(key,"profile",names[i],NULL);
 if(*path)g_key_file_set_string(key,"profile",names[0],path);else g_key_file_remove_key(key,"profile",names[0],NULL);
 if(motion){g_key_file_set_boolean(key,"profile",names[1],true);g_key_file_set_string(key,"profile",names[2],source);}else {g_key_file_remove_key(key,"profile",names[1],NULL);g_key_file_remove_key(key,"profile",names[2],NULL);}
 int r=cfg_save();if(r){for(int i=0;i<3;i++){if(old[i])g_key_file_set_value(key,"profile",names[i],old[i]);else g_key_file_remove_key(key,"profile",names[i],NULL);}}
 for(int i=0;i<3;i++)g_free(old[i]);return r;
}
int cfg_set_profile_avatar(const char*path){
 if(!path)return -1;if(*path){unsigned char*data=profile_avatar_read(path,NULL);if(!data)return -1;g_free(data);}
 char*previous=cfg_profile_avatar_animation()?cfg_profile_avatar():NULL;int r=profile_set_avatar(path,NULL,false);if(!r&&previous&&strcmp(previous,path))profile_remove_import(previous);g_free(previous);return r;
}
int cfg_set_profile_animation(const char*path,const char*source){
 if(!profile_avatar_path_valid(source))return -1;gsize len=0;unsigned char*data=profile_avatar_read(path,&len);
 const unsigned char dimensions[]={0,0,2,64,0,0,1,128};bool ok=data&&len>=24&&data[0]==0x89&&!memcmp(data+16,dimensions,8);g_free(data);if(!ok)return -1;
 char*previous=cfg_profile_avatar_animation()?cfg_profile_avatar():NULL;int r=profile_set_avatar(path,source,true);if(!r&&previous&&strcmp(previous,path))profile_remove_import(previous);g_free(previous);return r;
}
int cfg_set_profile_greeting(int enabled){
 if(!key||(enabled!=0&&enabled!=1))return -1;bool had=g_key_file_has_key(key,"profile","lock_greeting",NULL),old=cfg_profile_greeting();
 g_key_file_set_boolean(key,"profile","lock_greeting",enabled);int r=cfg_save();if(r){if(had)g_key_file_set_boolean(key,"profile","lock_greeting",old);else g_key_file_remove_key(key,"profile","lock_greeting",NULL);}return r;
}
int cfg_file_picker_provider(void){
 char*p=key?g_key_file_get_string(key,"file-picker","provider",NULL):NULL;int native=p&&!strcmp(p,"sangui");g_free(p);return native;
}
int cfg_set_file_picker_provider(int provider){
 if(!key||(provider!=0&&provider!=1))return -1;char*old=g_key_file_get_string(key,"file-picker","provider",NULL);
 g_key_file_set_string(key,"file-picker","provider",provider?"sangui":"portal");int r=cfg_save();
 if(r){if(old)g_key_file_set_string(key,"file-picker","provider",old);else g_key_file_remove_key(key,"file-picker","provider",NULL);}g_free(old);return r;
}
int cfg_clock_date(void){return !g_key_file_has_key(key,"clock","show_date",NULL)||g_key_file_get_boolean(key,"clock","show_date",NULL);}
int cfg_clock_date_format(void){int v=g_key_file_get_integer(key,"clock","date_format",NULL);return v>=0&&v<=2?v:0;}
int cfg_set_clock_date(int show){if(show!=0&&show!=1)return -1;g_key_file_set_boolean(key,"clock","show_date",show);return cfg_save();}
int cfg_set_clock_date_format(int format){if(format<0||format>2)return -1;g_key_file_set_integer(key,"clock","date_format",format);return cfg_save();}
static bool clock_instance(int id){return id>=10000&&cfg_instance_kind(id)==M_CLOCK;}
static bool clock_group(int id,char group[48]){
 if(id==0){g_strlcpy(group,"clock",48);return true;}
 if(!clock_instance(id))return false;
 g_snprintf(group,48,"clock-instance-%d",id-10000);return true;
}
static const char*clock_text_key(int field){return field==0?"locale":field==1?"custom_format":NULL;}
static const char*clock_flag_key(int field){return field==0?"time_format":field==1?"seconds":NULL;}
static bool clock_valid_text(int field,const char*text){
 if(!text||strlen(text)>64||!g_utf8_validate(text,-1,NULL))return false;
 if(field==0){for(const unsigned char*p=(const unsigned char*)text;*p;p++)if(!(g_ascii_isalnum(*p)||*p=='.'||*p=='_'||*p=='-'||*p=='@'))return false;return true;}
 if(field!=1)return false;
 for(const unsigned char*p=(const unsigned char*)text;*p;p++){if(*p<32||*p==127)return false;if(*p=='%'&&(!p[1]||!strchr("demyYbBaAx%",*++p)))return false;}
 return true;
}
static int clock_write(const char*group,const char*name,const char*value){
 if(!key)return -1;
 char*old=g_key_file_get_value(key,group,name,NULL);
 if(value)g_key_file_set_string(key,group,name,value);else g_key_file_remove_key(key,group,name,NULL);
 int rc=cfg_save();
 if(rc){if(old)g_key_file_set_value(key,group,name,old);else g_key_file_remove_key(key,group,name,NULL);}
 g_free(old);return rc;
}
int cfg_clock_default_mode(void){
 if(key&&g_key_file_has_key(key,"clock","mode",NULL)){GError*err=NULL;int v=g_key_file_get_integer(key,"clock","mode",&err);if(!err&&v>=0&&v<=11)return v;g_clear_error(&err);}
 return !cfg_clock_date()?0:cfg_clock_date_format()==0?4:cfg_clock_date_format()==1?2:5;
}
int cfg_set_clock_default_mode(int mode){if(mode<0||mode>11)return -1;char text[16];g_snprintf(text,sizeof text,"%d",mode);return clock_write("clock","mode",text);}
int cfg_clock_target_count(void){int n=1;for(int i=0;i<nm;i++)if(clock_instance(cfg_instance(i)))n++;return n;}
int cfg_clock_target_id(int index){if(index==0)return 0;if(index<0)return -1;for(int i=0;i<nm;i++){int id=cfg_instance(i);if(clock_instance(id)&&!--index)return id;}return -1;}
int cfg_clock_target_index(int id){if(id<=0)return 0;int n=0;for(int i=0;i<nm;i++){int item=cfg_instance(i);if(clock_instance(item)){n++;if(item==id)return n;}}return 0;}
static char*clock_effective(int id,const char*name){
 char group[48];if(!key||!name||!clock_group(id,group))return NULL;
 char*v=id?g_key_file_get_string(key,group,name,NULL):NULL;
 return v?v:g_key_file_get_string(key,"clock",name,NULL);
}
char*cfg_clock_text(int id,int field){
 char*v=clock_effective(id,clock_text_key(field));
 if(!v||!*v){g_free(v);return g_strdup(field==0?"en":"%d.%m.%Y");}
 if(!clock_valid_text(field,v)){g_free(v);return g_strdup(field==0?"Unavailable":"");}
 return v;
}
int cfg_set_clock_text(int id,int field,const char*text){
 char group[48];const char*name=clock_text_key(field);
 return !name||!clock_group(id,group)||!clock_valid_text(field,text)?-1:clock_write(group,name,*text?text:NULL);
}
int cfg_clock_flag(int id,int field){
 char*v=clock_effective(id,clock_flag_key(field));int result=v&&(field==0?!strcmp(v,"12h"):!strcmp(v,"true"));g_free(v);return result;
}
int cfg_set_clock_flag(int id,int field,int value){
 char group[48];const char*name=clock_flag_key(field);
 return !name||!clock_group(id,group)||value<0||value>1?-1:clock_write(group,name,field==0?(value?"12h":"24h"):(value?"true":"false"));
}
int cfg_clear_clock_overrides(int id){
 char group[48];if(!id||!clock_group(id,group)||!key)return -1;
 const char*names[]={"locale","custom_format","time_format","seconds"};char*old[4]={0};
 for(int i=0;i<4;i++){old[i]=g_key_file_get_value(key,group,names[i],NULL);g_key_file_remove_key(key,group,names[i],NULL);}
 int rc=cfg_save();
 for(int i=0;i<4;i++){if(rc&&old[i])g_key_file_set_value(key,group,names[i],old[i]);g_free(old[i]);}
 return rc;
}

int32_t sangui_shm_clock_cfg_text(int32_t id,int32_t field,uint8_t*out,uint64_t cap){
 char*v=cfg_clock_text(id,field);size_t n=v?strlen(v):0;if(n>cap)n=0;
 if(n)memcpy(out,v,n);g_free(v);return (int32_t)n;
}
int32_t sangui_shm_clock_cfg_flag(int32_t id,int32_t field){return cfg_clock_flag(id,field);}
int32_t sangui_shm_clock_cfg_mode(int32_t id){return id==0?cfg_clock_default_mode():clock_instance(id)?cfg_instance_option(id):-1;}

int cfg_nmodules(void){return nm;}
int cfg_cc_connections(void){return key&&(!g_key_file_has_key(key,"controls","connections",NULL)||g_key_file_get_boolean(key,"controls","connections",NULL));}
int32_t sangui_shm_cc_connections_enabled(void){return cfg_cc_connections();}
int cfg_set_cc_connections(int enabled){
 if(!key||enabled<0||enabled>1)return -1;
 char *old=g_key_file_get_value(key,"controls","connections",NULL);
 g_key_file_set_boolean(key,"controls","connections",enabled!=0);int r=cfg_save();
 if(r){if(old)g_key_file_set_value(key,"controls","connections",old);else g_key_file_remove_key(key,"controls","connections",NULL);}g_free(old);return r;
}
int cfg_night_parse_time(const char *s){
 if(!s||strlen(s)!=5||s[2]!=':'||!g_ascii_isdigit(s[0])||!g_ascii_isdigit(s[1])||!g_ascii_isdigit(s[3])||!g_ascii_isdigit(s[4]))return -1;
 int h=(s[0]-'0')*10+s[1]-'0',m=(s[3]-'0')*10+s[4]-'0';return h<24&&m<60?h*60+m:-1;
}
static const char*night_keys[]={"mode","temperature","start","end"};
static const char*night_modes[]={"off","manual","schedule"};
int cfg_night_value(int field){
 if(field<0||field>3)return -1;
 const int defaults[]={0,4200,22*60,7*60};
 if(!key||!g_key_file_has_key(key,"night-light",night_keys[field],NULL))return defaults[field];
 char*v=g_key_file_get_string(key,"night-light",night_keys[field],NULL);int n=-1;
 if(field==0){for(int i=0;i<3;i++)if(!g_strcmp0(v,night_modes[i]))n=i;}
 else if(field==1){GError*err=NULL;int t=g_key_file_get_integer(key,"night-light",night_keys[field],&err);if(!err&&t>=3000&&t<=6500)n=t;g_clear_error(&err);}
 else n=cfg_night_parse_time(v);
 g_free(v);return n;
}
int cfg_set_night_value(int field,int value){
 if(!key||field<0||field>3||(field==0&&(value<0||value>2))||(field==1&&(value<3000||value>6500))||(field>=2&&(value<0||value>=1440)))return -1;
 const char*n=night_keys[field];char*old=g_key_file_get_value(key,"night-light",n,NULL);
 if(field==0)g_key_file_set_string(key,"night-light",n,night_modes[value]);
 else if(field==1)g_key_file_set_integer(key,"night-light",n,value);
 else {char t[16];snprintf(t,sizeof t,"%02d:%02d",value/60,value%60);g_key_file_set_string(key,"night-light",n,t);}
 int rc=cfg_save();if(rc){if(old)g_key_file_set_value(key,"night-light",n,old);else g_key_file_remove_key(key,"night-light",n,NULL);}g_free(old);return rc;
}
int cfg_cc_mixer_layout(void){
 char*v=key?g_key_file_get_string(key,"controls","mixer_layout",NULL):NULL;
 int layout=v&&!strcmp(v,"rack");g_free(v);return layout;
}
int cfg_set_cc_mixer_layout(int layout){
 if(!key||layout<0||layout>1)return -1;
 char*old=g_key_file_get_value(key,"controls","mixer_layout",NULL);
 g_key_file_set_string(key,"controls","mixer_layout",layout?"rack":"desk");int r=cfg_save();
 if(r){if(old)g_key_file_set_value(key,"controls","mixer_layout",old);else g_key_file_remove_key(key,"controls","mixer_layout",NULL);}g_free(old);return r;
}
int32_t sangui_shm_cc_mixer_layout(void){return cfg_cc_mixer_layout();}
int cfg_cc_mixer(void){return key&&(!g_key_file_has_key(key,"controls","mixer",NULL)||g_key_file_get_boolean(key,"controls","mixer",NULL));}
int cfg_set_cc_mixer(int enabled){
 if(!key||enabled<0||enabled>1)return -1;
 char *old=g_key_file_get_value(key,"controls","mixer",NULL);
 g_key_file_set_boolean(key,"controls","mixer",enabled!=0);int r=cfg_save();
 if(r){if(old)g_key_file_set_value(key,"controls","mixer",old);else g_key_file_remove_key(key,"controls","mixer",NULL);}g_free(old);return r;
}
int cfg_cc_osd(void){return key&&g_key_file_get_boolean(key,"controls","osd",NULL);}
int cfg_set_cc_osd(int enabled){if(!key||enabled<0||enabled>1)return -1;g_key_file_set_boolean(key,"controls","osd",enabled!=0);return cfg_save();}
int cfg_module(int i){return i>=0&&i<nm?wi_type(items+i):0;}
const char*cfg_module_name(int id){if(id==M_CONTROLS)return "controls";if(id==M_WEATHER)return "weather";if(id>0&&id<=M_RESOURCES&&names[id]&&id!=M_SCREENSHOT)return names[id];if(id>=M_PLUGIN&&id<M_PLUGIN+np&&plugins[id-M_PLUGIN].active)return plugins[id-M_PLUGIN].id;return "";}
int cfg_toggle(int id){int i=wi_find(id);return i>=0?cfg_remove_widget(cfg_instance(i)):cfg_add_instance(id,wi_legacy_zone(id),0)?0:-1;}
int cfg_move(int id,int delta){int i=wi_find(id);return i<0||wi_apply(5,items[i].id,delta,0,NULL,0,true)<0?-1:0;}
uint32_t cfg_target_color(int t){
 if(t>=0&&t<7)return colors[t];
 if(t==C_HOVER)return sangui_shm_cfg_mix_color(colors[C_CARD],colors[C_TEXT],9);
 if(t==C_SELECTED)return sangui_shm_cfg_mix_color(colors[C_CARD],colors[C_ACCENT],20);
 if(t==C_FOCUS)return focus_override_valid&&!cfg_auto_palette()?focus_override:focus_color;
 if(t==C_ON_ACCENT){if(on_accent_valid)return on_accent;return sangui_shm_cfg_on_accent(colors[C_ACCENT]);}
 return 0;
}
uint32_t cfg_color(int t){return display_palette&&t>=0&&t<11?display_colors[t]:cfg_target_color(t);}
void sangui_shm_palette_target(uint32_t*out,uint64_t count){if(out&&count==11)for(int i=0;i<11;i++)out[i]=cfg_target_color(i);}
void sangui_shm_palette_present(const uint32_t*values,uint64_t count){if(values&&count==11){for(int i=0;i<11;i++)display_colors[i]=values[i]&0xffffff;display_palette=true;}}
const char*cfg_theme(void){return theme?theme:"Sangui";}
const char*cfg_icon_theme(void){return icons?icons:"hicolor";}
struct icon_theme_info{char*id,*label;bool available;};
static void free_icon_theme(gpointer data){struct icon_theme_info*t=data;g_free(t->id);g_free(t->label);g_free(t);}
static struct icon_theme_info*icon_theme_find(const char*id){for(guint i=0;icon_themes&&i<icon_themes->len;i++){struct icon_theme_info*t=g_ptr_array_index(icon_themes,i);if(!strcmp(t->id,id))return t;}return NULL;}
static void icon_theme_add(const char*id,const char*label,bool available){struct icon_theme_info*t=g_new0(struct icon_theme_info,1);t->id=g_strdup(id);t->label=g_strdup(label);t->available=available;g_ptr_array_add(icon_themes,t);}
static void icon_theme_scan(const char*dir){
 GDir*d=g_dir_open(dir,0,NULL);if(!d)return;const char*n;int inspected=0;
 while(icon_themes->len<255&&inspected++<4096&&(n=g_dir_read_name(d))){
  if(!safe_name(n)||icon_theme_find(n))continue;
  char*p=g_build_filename(dir,n,"index.theme",NULL);struct stat st;GKeyFile*k=g_key_file_new();
  if(!g_stat(p,&st)&&S_ISREG(st.st_mode)&&st.st_size>0&&st.st_size<=1024*1024&&g_key_file_load_from_file(k,p,G_KEY_FILE_NONE,NULL)&&!g_key_file_get_boolean(k,"Icon Theme","Hidden",NULL)){
   char*label=g_key_file_get_locale_string(k,"Icon Theme","Name",NULL,NULL),*dirs=g_key_file_get_string(k,"Icon Theme","Directories",NULL);
   if(label&&*label&&strlen(label)<256&&g_utf8_validate(label,-1,NULL)&&!strpbrk(label,"\r\n\t")&&dirs&&*dirs)icon_theme_add(n,label,true);g_free(label);g_free(dirs);
  }g_key_file_unref(k);g_free(p);
 }g_dir_close(d);
}
static gint icon_theme_sort(gconstpointer a,gconstpointer b){const struct icon_theme_info*x=*(struct icon_theme_info*const*)a,*y=*(struct icon_theme_info*const*)b;if(!strcmp(x->id,"hicolor"))return !strcmp(y->id,"hicolor")?0:-1;if(!strcmp(y->id,"hicolor"))return 1;int cmp=g_ascii_strcasecmp(x->label,y->label);return cmp?cmp:strcmp(x->id,y->id);}
void cfg_icon_themes_refresh(void){
 g_clear_pointer(&icon_themes,g_ptr_array_unref);icon_themes=g_ptr_array_new_with_free_func(free_icon_theme);icon_theme_add("hicolor","Default (hicolor)",true);
 char*p=g_build_filename(g_get_user_data_dir(),"icons",NULL);icon_theme_scan(p);g_free(p);p=g_build_filename(g_get_home_dir(),".icons",NULL);icon_theme_scan(p);g_free(p);
 const char*const*sys=g_get_system_data_dirs();for(int i=0;sys[i];i++){p=g_build_filename(sys[i],"icons",NULL);icon_theme_scan(p);g_free(p);}
 if(!icon_theme_find(cfg_icon_theme()))icon_theme_add(cfg_icon_theme(),cfg_icon_theme(),false);
 g_ptr_array_sort(icon_themes,icon_theme_sort);
}
int cfg_icon_theme_count(void){if(!icon_themes)cfg_icon_themes_refresh();return icon_themes->len;}
static struct icon_theme_info*icon_theme_item(int i){return i>=0&&i<cfg_icon_theme_count()?g_ptr_array_index(icon_themes,i):NULL;}
const char*cfg_icon_theme_at(int i){struct icon_theme_info*t=icon_theme_item(i);return t?t->id:"";}
char*cfg_icon_theme_label(int i){struct icon_theme_info*t=icon_theme_item(i);if(!t)return g_strdup("");if(!t->available)return g_strdup_printf("%s (not installed)",t->id);return g_strdup(t->label);}
int cfg_icon_theme_index(void){for(int i=0;i<cfg_icon_theme_count();i++)if(!strcmp(cfg_icon_theme_at(i),cfg_icon_theme()))return i;return 0;}
int cfg_icon_theme_matches(int i,const char*query){struct icon_theme_info*t=icon_theme_item(i);if(!t||!query||!g_utf8_validate(query,-1,NULL))return 0;char*q=g_utf8_casefold(query,-1),*id=g_utf8_casefold(t->id,-1),*label=g_utf8_casefold(t->label,-1);char**terms=g_strsplit_set(q," \t",-1);bool match=true;for(int j=0;terms[j]&&match;j++)if(*terms[j]&&!strstr(id,terms[j])&&!strstr(label,terms[j]))match=false;g_strfreev(terms);g_free(q);g_free(id);g_free(label);return match;}
int cfg_set_icon_theme(const char*id){if(!key||!safe_name(id))return -1;if(!icon_themes)cfg_icon_themes_refresh();struct icon_theme_info*t=icon_theme_find(id);if(!t||!t->available)return -1;char*old=icons;icons=g_strdup(id);int rc=cfg_save();if(rc){g_free(icons);icons=old;g_key_file_set_string(key,"appearance","icons",old);}else g_free(old);return rc;}

int cfg_theme_count(void){return themes?(int)themes->len:0;}
const char*cfg_theme_at(int i){return themes&&i>=0&&(guint)i<themes->len?g_ptr_array_index(themes,i):"";}
int cfg_set_theme(int i){if(!*cfg_theme_at(i))return -1;g_free(theme);theme=g_strdup(cfg_theme_at(i));g_key_file_set_boolean(key,"wallpaper","auto_palette",FALSE);theme_load();return cfg_save();}
int cfg_lang_mode(void){return language;}
void cfg_cycle_lang(void){cfg_set_lang((language+1)%3);}
const char*cfg_background(void){return background?background:"";}
int cfg_bg_count(void){return backgrounds?(int)backgrounds->len:0;}
const char*cfg_bg_at(int i){return backgrounds&&i>=0&&(guint)i<backgrounds->len?g_ptr_array_index(backgrounds,i):"";}
static char*builtin_wallpaper(const char*file_name);
int cfg_bg_index(void){for(int i=0;i<cfg_bg_count();i++)if(!strcmp(cfg_background(),cfg_bg_at(i)))return i;return 0;}
char*cfg_bg_label(int i){
 const char*n=cfg_bg_at(i);if(!*n)return g_strdup("None");if(!strcmp(n,"Wallpaper"))return g_strdup("Follow wallpaper");
 return g_path_is_absolute(n)?g_path_get_basename(n):g_strdup(n);
}
char*cfg_background_path(void){
 const char*n=cfg_background();
 if(!strcmp(n,"Wallpaper"))return cfg_wallpaper_path();
 if(!strcmp(n,"Pulse"))return builtin_wallpaper("pulse.jpg");
 if(!strcmp(n,"Pulse Angular"))return builtin_wallpaper("pulse-angular.jpg");
 return g_path_is_absolute(n)&&g_file_test(n,G_FILE_TEST_IS_REGULAR)?g_strdup(n):NULL;
}
int cfg_set_background(int i){
 if(i<0||i>=cfg_bg_count())return -1;g_free(background);background=g_strdup(cfg_bg_at(i));return cfg_save();
}
int cfg_set_background_path(const char*path){
 if(!key||!backgrounds||!selected_image_valid(path))return -1;
 char*old=background; background=g_strdup(path);int r=cfg_save();
 if(r){g_free(background);background=old;return r;}g_free(old);
 bool found=false;for(guint i=0;i<backgrounds->len;i++)if(!strcmp(path,g_ptr_array_index(backgrounds,i)))found=true;
 if(!found){if(backgrounds->len>=65)g_ptr_array_remove_index(backgrounds,backgrounds->len-1);g_ptr_array_add(backgrounds,g_strdup(path));}return 0;
}
void cfg_next_bg(void){int n=cfg_bg_count();if(n)cfg_set_background((cfg_bg_index()+1)%n);}
const char*cfg_plugin_label(int id){return id>=M_PLUGIN&&id<M_PLUGIN+np&&plugins[id-M_PLUGIN].active?plugins[id-M_PLUGIN].label:"";}
const char*cfg_plugin_command(int id){(void)id;return NULL;}
int cfg_plugin_count(void){int n=0;for(int i=0;i<np;i++)n+=plugins[i].active;return n;}
int cfg_sdk_plugin_library_id(int index){for(int i=0;i<np;i++)if(plugins[i].active&&index--==0)return M_PLUGIN+i;return 0;}
const char*cfg_sdk_plugin_text(int id){return id>=M_PLUGIN&&id<M_PLUGIN+np&&plugins[id-M_PLUGIN].active?plugins[id-M_PLUGIN].text:"";}
void cfg_sdk_plugin_revoke(const char*id){for(int i=0;i<np;i++)if(plugins[i].id&&!strcmp(id,plugins[i].id)){plugins[i].active=false;plugins[i].text[0]=0;}}
int cfg_sdk_plugin_update(const char*id,const char*text){
 if(!id||!text||strlen(text)>256||!g_utf8_validate(text,-1,NULL))return 0;
 for(const char*p=text;*p;p=g_utf8_next_char(p))if(g_unichar_iscntrl(g_utf8_get_char(p))||g_unichar_type(g_utf8_get_char(p))==G_UNICODE_FORMAT)return 0;
 for(int i=0;i<np;i++)if(plugins[i].active&&!strcmp(id,plugins[i].id)){
   for(int j=0;j<nm;j++)if(wi_type(items+j)==M_PLUGIN+i){g_strlcpy(plugins[i].text,text,sizeof plugins[i].text);return 1;}
   return 0;
 }
 return 0;
}
int cfg_sdk_plugin_pin(const char*id,const char*name,const char*text){
 if(!name_policy(id,1)||!profile_name_valid(name)||!text||strlen(text)>256||!g_utf8_validate(text,-1,NULL))return 0;
 for(const char*p=text;*p;p=g_utf8_next_char(p))if(g_unichar_iscntrl(g_utf8_get_char(p))||g_unichar_type(g_utf8_get_char(p))==G_UNICODE_FORMAT)return 0;
 int i=0;while(i<np&&strcmp(plugins[i].id,id))i++;
 if(i==np){if(np>=16)return 0;np++;plugins[i].id=g_strdup(id);plugins[i].label=g_strdup(name);}
 if(strcmp(plugins[i].label,name)){g_free(plugins[i].label);plugins[i].label=g_strdup(name);}
 plugins[i].active=true;g_strlcpy(plugins[i].text,text,sizeof plugins[i].text);
 // Stable plugin:<id> instances are preserved; activation is session-local and explicit.
 for(int j=0;j<nm;j++)if(wi_type(items+j)==M_PLUGIN+i)return cfg_instance(j);
 int instance=cfg_add_instance(M_PLUGIN+i,2,0);if(!instance)plugins[i].active=false;return instance;
}
int cfg_valid_desktop_id(const char*id){return id&&g_utf8_validate(id,-1,NULL)&&name_policy(id,6);}
char**cfg_pins(void){return g_key_file_get_string_list(key,g_key_file_has_key(key,"taskbar","pins",NULL)?"taskbar":"start","pins",NULL,NULL);}
int cfg_is_pin(const char*id){char**pins=cfg_pins();int found=0;if(pins&&id)for(int i=0;pins[i];i++)if(!strcmp(pins[i],id)){found=1;break;}g_strfreev(pins);return found;}
char**cfg_folders(void){return g_key_file_get_keys(key,"folders",NULL,NULL);}
char**cfg_folder_apps(const char*n){return g_key_file_get_string_list(key,"folders",n,NULL,NULL);}
char**cfg_start_order(void){return g_key_file_get_string_list(key,"start","app_order",NULL,NULL);}
static bool start_folder_valid(const char*f){return f&&g_utf8_validate(f,-1,NULL)&&name_policy(f,7);}
static int start_order_valid(const char*t){return t&&g_utf8_validate(t,-1,NULL)&&text_policy(t,6);}
int cfg_start_reorder(const char *const *order,int count,const char *app,const char *folder,const char *second){
 if(!key||count<1||count>1024||!order)return -1;
 char**verified=list_plan(CFG_LIST_STRICT,NULL,0,NULL,order,count,start_order_valid,NULL,1024);if(!verified)return -1;g_strfreev(verified);
 if(app&&(!cfg_valid_desktop_id(app)||!start_folder_valid(folder)||cfg_shortcut_hidden(app)))return -1;
 if(second&&(!app||!cfg_valid_desktop_id(second)||!strcmp(second,app)||cfg_shortcut_hidden(second)))return -1;
 char**members=app?cfg_folder_apps(folder):NULL;
 if(app&&((second&&g_key_file_has_key(key,"folders",folder,NULL))||(!second&&!members))){g_strfreev(members);return -1;}
 char**folders=cfg_folders();
 if(app)for(int i=0;folders&&folders[i];i++){char**v=cfg_folder_apps(folders[i]);for(int j=0;v&&v[j];j++)if(!strcmp(v[j],app)||(second&&!strcmp(v[j],second))){g_strfreev(v);g_strfreev(folders);g_strfreev(members);return -1;}g_strfreev(v);}
 if(second&&folders&&g_strv_length(folders)>=32){g_strfreev(folders);g_strfreev(members);return -1;}
 g_strfreev(folders);
 if(members&&g_strv_length(members)>=1024){g_strfreev(members);return -1;}
 gsize len=0;char*before=g_key_file_to_data(key,&len,NULL);
 if(app){GPtrArray*a=g_ptr_array_new();if(second)g_ptr_array_add(a,(void*)second);for(int i=0;members&&members[i];i++)g_ptr_array_add(a,members[i]);g_ptr_array_add(a,(void*)app);g_key_file_set_string_list(key,"folders",folder,(const char*const*)a->pdata,a->len);g_ptr_array_free(a,TRUE);}
 g_key_file_set_string_list(key,"start","app_order",order,count);int rc=cfg_save();
 if(rc){GKeyFile*restore=g_key_file_new();if(g_key_file_load_from_data(restore,before,len,G_KEY_FILE_KEEP_COMMENTS,NULL)){g_key_file_unref(key);key=restore;}else g_key_file_unref(restore);}
 g_free(before);g_strfreev(members);return rc;
}


static const char*shortcut_fields[]={"name","icon","command"};
static char*shortcut_group(const char*id){return cfg_valid_desktop_id(id)?g_strdup_printf("shortcut:%s",id):NULL;}
static char*alias_clean(const char*input){
 if(!input||!g_utf8_validate(input,-1,NULL))return NULL;char*v=g_utf8_normalize(input,-1,G_NORMALIZE_NFKC);if(!v)return NULL;g_strstrip(v);
 for(const char*p=v;*p;p=g_utf8_next_char(p))if(g_unichar_iscntrl(g_utf8_get_char(p))){g_free(v);return NULL;}return v;
}
static GPtrArray*alias_plan(char**raw,bool strict){
 GPtrArray*a=g_ptr_array_new_with_free_func(g_free);GHashTable*folds=g_hash_table_new_full(g_str_hash,g_str_equal,g_free,NULL);int32_t state[10]={0};
 for(int i=0;raw&&raw[i];i++){
   if(strict&&!*g_strstrip(raw[i]))continue;
   char*v=alias_clean(raw[i]),*fold=v?g_utf8_casefold(v,-1):NULL;
   int32_t token=fold?GPOINTER_TO_INT(g_hash_table_lookup(folds,fold)):0;if(fold&&!token)token=state[0]+1;
   int rc=sangui_shm_cfg_alias_step(token,(const uint8_t*)v,v?strlen(v):0,v!=NULL,strict,state,10);
   if(rc>0){g_ptr_array_add(a,v);g_hash_table_insert(folds,fold,GINT_TO_POINTER(token));}else{g_free(v);g_free(fold);}
   if(rc<0){g_ptr_array_free(a,TRUE);a=NULL;break;}if(rc==2)break;
 }
 g_hash_table_unref(folds);return a;
}
char**cfg_shortcut_aliases(const char*id){
 char*g=shortcut_group(id);if(!g)return NULL;char**raw=g_key_file_get_string_list(key,g,"aliases",NULL,NULL);g_free(g);if(!raw)return NULL;
 GPtrArray*a=alias_plan(raw,false);g_strfreev(raw);if(!a)return NULL;g_ptr_array_add(a,NULL);return (char**)g_ptr_array_free(a,FALSE);
}
static int alias_store(const char*group,char**v,int count){if(count)g_key_file_set_string_list(key,group,"aliases",(const char*const*)v,count);else g_key_file_remove_key(key,group,"aliases",NULL);return cfg_save();}
static int alias_set(const char*group,const char*value){
 char**parts=g_strsplit_set(value,",;",-1);GPtrArray*a=alias_plan(parts,true);g_strfreev(parts);if(!a)return -1;
 int rc=alias_store(group,(char**)a->pdata,a->len);g_ptr_array_free(a,TRUE);return rc;
}
int cfg_shortcut_remove_alias(const char*id,int index){
 char*g=shortcut_group(id);char**v=cfg_shortcut_aliases(id);int n=v?(int)g_strv_length(v):0,rc=-1;
 if(g&&index>=0&&index<n){g_free(v[index]);memmove(v+index,v+index+1,(n-index)*sizeof(char*));rc=alias_store(g,v,n-1);}
 g_free(g);g_strfreev(v);return rc;
}
char*cfg_shortcut_field(const char*id,int field){
 if(field==3){char**aliases=cfg_shortcut_aliases(id);char*v=aliases&&aliases[0]?g_strjoinv(", ",aliases):NULL;g_strfreev(aliases);return v;}
 char*g=shortcut_group(id);if(!g||field<0||field>2){g_free(g);return NULL;}
 char*v=g_key_file_get_string(key,g,shortcut_fields[field],NULL);g_free(g);
 if(v&&(!*v||strlen(v)>255||!g_utf8_validate(v,-1,NULL))){g_free(v);return NULL;}return v;
}
int cfg_shortcut_set(const char*id,int field,const char*value){
 char*g=shortcut_group(id);
 if(!g||field<0||field>3||!value||strlen(value)>255||!g_utf8_validate(value,-1,NULL)){g_free(g);return -1;}
 if(field==3){int rc=alias_set(g,value);g_free(g);return rc;}
 if(field==2&&*value){char**args=NULL;int n=0;if(!g_shell_parse_argv(value,&n,&args,NULL)||!n){g_strfreev(args);g_free(g);return -1;}g_strfreev(args);}
 if(*value)g_key_file_set_string(key,g,shortcut_fields[field],value);else g_key_file_remove_key(key,g,shortcut_fields[field],NULL);
 g_free(g);return cfg_save();
}
int cfg_shortcut_hidden(const char*id){char*g=shortcut_group(id);if(!g)return 0;int hidden=g_key_file_get_boolean(key,g,"hidden",NULL);g_free(g);return hidden;}
int cfg_shortcut_hide(const char*id,int hidden){char*g=shortcut_group(id);if(!g)return -1;g_key_file_set_boolean(key,g,"hidden",hidden!=0);g_free(g);return cfg_save();}
int cfg_remove_from_folder(const char*folder,const char*id){
 if(!folder||!*folder||!cfg_valid_desktop_id(id))return -1;
 char**list=cfg_folder_apps(folder);if(!list)return -1;
 char**next=list_plan(CFG_LIST_REMOVE,(const char*const*)list,list_len(list),NULL,NULL,0,NULL,id,0);g_strfreev(list);if(!next)return -1;
 g_key_file_set_string_list(key,"folders",folder,(const char*const*)next,list_len(next));g_strfreev(next);return cfg_save();
}
static int store_pins(char**next){if(!next)return -1;g_key_file_set_string_list(key,"taskbar","pins",(const char*const*)next,list_len(next));g_key_file_remove_key(key,"start","pins",NULL);g_strfreev(next);return cfg_save();}
int cfg_toggle_pin(const char*id){
 if(!cfg_valid_desktop_id(id))return -1;char**pins=cfg_pins();
 char**next=list_plan(CFG_LIST_TOGGLE,(const char*const*)pins,list_len(pins),NULL,NULL,0,NULL,id,0);g_strfreev(pins);return store_pins(next);
}

int cfg_labels(void){return labels;}
static const char*motion_names[]={"start","runner-open","runner-results","popup","hover","drag","folder","notifications","agent-drawer","palette"};
static const char*motion_keys[]={"none","fade","expand","smooth","slide"};
static const char*motion_labels[]={"None","Fade","Expand","Smooth","Slide"};
int cfg_animation_options(int c){return sangui_shm_cfg_motion_options(c);}
static const char*animation_style_key(int c,int option){return motion_keys[sangui_shm_cfg_motion_style(c,option)];}
const char*cfg_animation_style_label(int c,int option){return motion_labels[sangui_shm_cfg_motion_style(c,option)];}
static int animation_styles[MOTION_COUNT],animation_ms[MOTION_COUNT],animation_scheme;static bool animation_loaded;
static void animation_load(void){char*scheme=key?g_key_file_get_string(key,"animations","scheme",NULL):NULL;animation_scheme=scheme&&!strcmp(scheme,"standard")?1:scheme&&!strcmp(scheme,"reduced")?2:scheme&&!strcmp(scheme,"off")?3:0;g_free(scheme);for(int c=0;c<MOTION_COUNT;c++){char*k=g_strdup_printf("%s-style",motion_names[c]);char*v=key?g_key_file_get_string(key,"animations",k,NULL):NULL;g_free(k);animation_styles[c]=sangui_shm_cfg_motion_default(c);for(int i=0;v&&i<cfg_animation_options(c);i++)if(!strcmp(v,animation_style_key(c,i)))animation_styles[c]=i;g_free(v);k=g_strdup_printf("%s-duration",motion_names[c]);GError*err=NULL;int n=key?g_key_file_get_integer(key,"animations",k,&err):-1;if(err){n=-1;g_error_free(err);}g_free(k);animation_ms[c]=sangui_shm_cfg_motion_read_duration(c,n);}animation_loaded=true;}
int cfg_animation_style(int c){return c>=0&&c<MOTION_COUNT?(animation_loaded?animation_styles[c]:sangui_shm_cfg_motion_default(c)):0;}
int cfg_animation_ms(int c){return c>=0&&c<MOTION_COUNT&&animation_loaded?animation_ms[c]:sangui_shm_cfg_motion_duration(c);}
int cfg_animation_effective_ms(int c){int n=cfg_animation_ms(c);return animation_scheme==2?MIN(n,70):n;}
int cfg_animation_enabled(int c){
 if(!motion||animation_scheme==3||cfg_animation_style(c)==0)return 0;
 /* The older positional routes snap in Reduced; shared launcher springs use
    their own spatial/effect channels and remaining feedback is short. */
 return animation_scheme!=2||(c!=MOTION_POPUP&&c!=MOTION_DRAG&&c!=MOTION_FOLDER&&c!=MOTION_NOTICE&&c!=MOTION_AGENT);
}
static int motion_write(int c,const char*suffix,const char*value){char*k=g_strdup_printf("%s-%s",motion_names[c],suffix),*old=g_key_file_get_string(key,"animations",k,NULL);g_key_file_set_string(key,"animations",k,value);int rc=cfg_save();if(rc){if(old)g_key_file_set_string(key,"animations",k,old);else g_key_file_remove_key(key,"animations",k,NULL);}g_free(old);g_free(k);return rc;}
int cfg_set_animation_style(int c,int option){if(!key||option<0||option>=cfg_animation_options(c))return -1;int rc=motion_write(c,"style",animation_style_key(c,option));if(!rc)animation_styles[c]=option;return rc;}
int cfg_set_animation_ms(int c,int duration){if(!key||c<0||c>=MOTION_COUNT)return -1;char n[16];duration=CLAMP(duration,c==MOTION_PALETTE?0:60,300);snprintf(n,sizeof n,"%d",duration);int rc=motion_write(c,"duration",n);if(!rc)animation_ms[c]=duration;return rc;}
int cfg_motion(void){return motion;}
int cfg_animation_scheme(void){return motion?animation_scheme:3;}
int cfg_set_animation_scheme(int value){
 static const char*names[]={"expressive","standard","reduced","off"};
 if(!key||value<0||value>=4)return -1;
 char*old=g_key_file_get_string(key,"animations","scheme",NULL);int previous=animation_scheme;bool old_motion=motion;
 g_key_file_set_string(key,"animations","scheme",names[value]);animation_scheme=value;motion=true;
 int rc=cfg_save();
 if(rc){if(old)g_key_file_set_string(key,"animations","scheme",old);else g_key_file_remove_key(key,"animations","scheme",NULL);animation_scheme=previous;motion=old_motion;g_key_file_set_boolean(key,"appearance","motion",motion);}
 g_free(old);return rc;
}
void cfg_toggle_labels(void){labels=!labels;cfg_save();}
void cfg_toggle_motion(void){motion=!motion;cfg_save();}

int cfg_move_to(int id,int pos){
 if(pos<0||pos>=nm)return -1;int from=-1;for(int i=0;i<nm;i++)if(modules[i]==id)from=i;if(from<0)return -1;
 if(from<pos)memmove(modules+from,modules+from+1,(pos-from)*sizeof modules[0]);
 else if(from>pos)memmove(modules+pos+1,modules+pos,(from-pos)*sizeof modules[0]);
 modules[pos]=id;return cfg_save();
}
uint32_t cfg_theme_swatch(int i,int r){
 if(r<0||r>=7)return 0;const char*n=cfg_theme_at(i);for(int j=0;j<3;j++)if(!strcmp(n,builtin[j]))return sangui_shm_cfg_builtin_color(j,r);
 if(!safe_name(n))return sangui_shm_cfg_builtin_color(0,r);char*p=g_strdup_printf("%s/%s.ini",theme_dir,n);GKeyFile*k=g_key_file_new();uint32_t c=sangui_shm_cfg_builtin_color(0,r);
 if(g_key_file_load_from_file(k,p,G_KEY_FILE_NONE,NULL)){char*v=g_key_file_get_string(k,"colors",color_names[r],NULL);c=parse_color(v,c);g_free(v);}g_key_file_unref(k);g_free(p);return c;
}

int cfg_order_pins(const char*const*ids,int n){
 if(n<0||n>128)return -1;char**pins=cfg_pins();
 char**next=list_plan(CFG_LIST_PIN_ORDER,(const char*const*)pins,list_len(pins),cfg_valid_desktop_id,ids,n,cfg_valid_desktop_id,NULL,0);g_strfreev(pins);return store_pins(next);
}
int cfg_tray_rank(const char*id,int hidden){if(!id||!*id||hidden<0||hidden>1||!tray_lists[hidden])return 10000;for(int i=0;tray_lists[hidden][i];i++)if(!strcmp(tray_lists[hidden][i],id))return i;return 10000;}
int cfg_tray_hidden(const char*id){return cfg_tray_rank(id,1)<10000;}
int cfg_tray_forced_visible(const char*id){if(id&&tray_forced)for(int i=0;tray_forced[i];i++)if(!strcmp(tray_forced[i],id))return 1;return 0;}
int cfg_tray_order(const char*const*ids,int n,int hidden,const char*moved){
 if(!key||!moved||!*moved||hidden<0||hidden>1||n<1||n>32)return -1;
 char**next[2]={NULL,NULL};for(int g=0;g<2;g++)next[g]=list_plan(CFG_LIST_TRAY,(const char*const*)tray_lists[g],list_len(tray_lists[g]),NULL,g==hidden?ids:NULL,g==hidden?n:0,nonempty,moved,128);
 char**forced=list_plan(CFG_LIST_FORCED,(const char*const*)tray_forced,list_len(tray_forced),NULL,hidden?NULL:&moved,hidden?0:1,NULL,moved,128);
 if(!next[0]||!next[1]||!forced){g_strfreev(next[0]);g_strfreev(next[1]);g_strfreev(forced);return -1;}
 for(int g=0;g<2;g++){g_key_file_set_string_list(key,"tray",g?"hidden":"visible",(const char*const*)next[g],list_len(next[g]));g_strfreev(tray_lists[g]);tray_lists[g]=next[g];}
 g_key_file_set_string_list(key,"tray","forced-visible",(const char*const*)forced,list_len(forced));g_strfreev(tray_forced);tray_forced=forced;return cfg_save();
}

void cfg_set_lang(int mode){if(mode>=0&&mode<=2){int old=language;language=mode;if(!malformed_instances)wi_apply(7,old,mode,0,NULL,0,false);cfg_save();}}

void cfg_cycle_widget_width(int id){int v=cfg_widget_width(id);cfg_set_widget_width(id,v>=160?0:v==0?48:v+16);}
int cfg_dock_zone(void){return cfg_zone(M_START);}
int cfg_set_dock_zone(int z){if(wi_apply(8,z,0,0,NULL,0,false)<0)return -1;g_key_file_set_integer(key,"zones","start",z);g_key_file_set_integer(key,"zones","runner",z);g_key_file_set_integer(key,"zones","tasks",z);return cfg_save();}
void cfg_cycle_dock_zone(void){cfg_set_dock_zone((cfg_dock_zone()+1)%3);}
static int bounded_option(const char*keyname,int def,int max){if(!g_key_file_has_key(key,"panel",keyname,NULL))return def;int v=g_key_file_get_integer(key,"panel",keyname,NULL);return v>=0&&v<=max?v:def;}
int cfg_padding(void){return bounded_option("padding",4,24);}
int cfg_gap(void){return bounded_option("gap",2,12);}

static const char*lock_names[]={"clock","date","alignment","background","dim","blur","motion","duration","start-action","keyboard_layout","idle_hide","idle_delay_ms","output-mode","secondary-output"};
static bool lock_integer(int i){return i==4||i==5||i==7||i==11;}
static const char*idle_names[]={"enabled","ac_lock","ac_display","ac_suspend","battery_lock","battery_display","battery_suspend"};
int cfg_idle_setting(int i){
 if(!key||i<0||i>6)return 0;const char*n=idle_names[i];
 if(!g_key_file_has_key(key,"idle",n,NULL))return sangui_shm_cfg_idle_read(i,0,0);
 GError*err=NULL;int v=i?g_key_file_get_integer(key,"idle",n,&err):g_key_file_get_boolean(key,"idle",n,&err);
 int result=sangui_shm_cfg_idle_read(i,err?2:1,v);g_clear_error(&err);return result;
}
int cfg_set_idle_setting(int i,int value){
 int v=sangui_shm_cfg_idle_write(i,value);if(!key||v<0)return -1;
 const char*n=idle_names[i];char*old=g_key_file_get_value(key,"idle",n,NULL);
 if(i)g_key_file_set_integer(key,"idle",n,v);else g_key_file_set_boolean(key,"idle",n,v);
 int rc=cfg_save();if(rc){if(old)g_key_file_set_value(key,"idle",n,old);else g_key_file_remove_key(key,"idle",n,NULL);}g_free(old);return rc;
}
int cfg_lock_setting(int i){
 if(i<0||i>13)return 0;const char*n=lock_names[i];
 if(i==2||i==3||i==9||i==12||i==13){char*v=g_key_file_get_string(key,"lockscreen",n,NULL);int result=sangui_shm_cfg_lock_text(i,(const uint8_t*)v,v?strlen(v):0);g_free(v);return result;}
 GError*err=NULL;int v=lock_integer(i)?g_key_file_get_integer(key,"lockscreen",n,&err):g_key_file_get_boolean(key,"lockscreen",n,&err);
 int result=sangui_shm_cfg_lock_numeric(i,err==NULL,v);g_clear_error(&err);return result;
}
static int lock_store(int i,int value){
 const char*n=lock_names[i];
 if(i==2){const char*z[]={"center","left","right"};g_key_file_set_string(key,"lockscreen",n,z[value]);}
 else if(i==3)g_key_file_set_string(key,"lockscreen",n,value?"solid":"wallpaper");
 else if(i==9)g_key_file_set_string(key,"lockscreen",n,value?"last":"english");
 else if(i==12)g_key_file_set_string(key,"lockscreen",n,value?"primary":"mirrored");
 else if(i==13)g_key_file_set_string(key,"lockscreen",n,value?"wallpaper":"clock");
 else if(lock_integer(i))g_key_file_set_integer(key,"lockscreen",n,value);
 else g_key_file_set_boolean(key,"lockscreen",n,value!=0);return cfg_save();
}
int cfg_set_lock_setting(int i,int value){int v=sangui_shm_cfg_lock_write(i,value);return v<0?-1:lock_store(i,v);}
void cfg_lock_set_action(int on){lock_store(8,on!=0);}
void cfg_lock_cycle(int i){int v=sangui_shm_cfg_lock_cycle(i,cfg_lock_setting(i));if(v>=0)lock_store(i,v);}
int cfg_runner_position(void){
 char*p=g_key_file_get_string(key,"runner","position",NULL);
 int result=sangui_shm_cfg_runner_position((const uint8_t*)p,p?strlen(p):0,g_key_file_get_boolean(key,"runner","bottom",NULL));g_free(p);return result;
}
int cfg_runner_bottom(void){return cfg_runner_position()==RUNNER_BOTTOM;}
int cfg_set_runner_position(int value){
 static const char*names[]={"center","bottom","top"};if(value<0||value>2)return -1;g_key_file_set_string(key,"runner","position",names[value]);g_key_file_remove_key(key,"runner","bottom",NULL);return cfg_save();
}
void cfg_toggle_runner_position(void){cfg_set_runner_position((cfg_runner_position()+1)%3);}
int cfg_set_padding(int value){g_key_file_set_integer(key,"panel","padding",CLAMP(value,0,24));return cfg_save();}
int cfg_set_gap(int value){int old=cfg_gap();value=CLAMP(value,0,12);if(!malformed_instances)wi_apply(9,old,value,0,NULL,0,false);g_key_file_set_integer(key,"panel","gap",value);return cfg_save();}
void cfg_cycle_padding(void){g_key_file_set_integer(key,"panel","padding",(cfg_padding()+2)%26);cfg_save();}
void cfg_cycle_gap(void){cfg_set_gap((cfg_gap()+2)%14);}

int cfg_swap_zones(int from,int to){return wi_apply(10,from,to,0,NULL,0,false)<0?-1:cfg_save();}

static const char*effect_names[]={"Soft","Opaque",NULL,"Medium","Strong","Custom"};
static const char*opacity_keys[]={"panel","start","runner","settings","tray"};
static int opacity_group(int mode){return sangui_shm_cfg_opacity_group(mode);}
int cfg_effect_preset(void){char*p=key?g_key_file_get_string(key,"effects","preset",NULL):NULL;int n=effect_text(p);g_free(p);return n==2?0:n;}
int cfg_surface_opacity(int mode){
 const char*n=opacity_keys[opacity_group(mode)];int have=key&&g_key_file_has_key(key,"effects",n,NULL);GError*err=NULL;int value=have?g_key_file_get_integer(key,"effects",n,&err):0;
 if(err){have=0;g_clear_error(&err);}return sangui_shm_cfg_opacity_read(mode,key?cfg_effect_preset():0,have,value);
}
int cfg_effect_choice(void){
 int preset=cfg_effect_preset(),custom=0;
 for(int i=0;i<5;i++)if(cfg_surface_opacity(i)!=sangui_shm_cfg_opacity_read(i,preset,0,0)){custom=1;break;}
 return sangui_shm_cfg_effect_choice(preset,custom);
}
int cfg_set_effect_preset(int value){
 if(!key||value<0||value>5||!effect_names[value])return -1;
 char*before[6];before[0]=g_key_file_get_value(key,"effects","preset",NULL);
 int opacity[5];
 for(int i=0;i<5;i++){before[i+1]=g_key_file_get_value(key,"effects",opacity_keys[i],NULL);opacity[i]=cfg_surface_opacity(i);}
 g_key_file_set_string(key,"effects","preset",effect_names[value]);
 for(int i=0;i<5;i++){if(value==5)g_key_file_set_integer(key,"effects",opacity_keys[i],opacity[i]);else g_key_file_remove_key(key,"effects",opacity_keys[i],NULL);}
 int rc=cfg_save();
 if(rc)for(int i=0;i<6;i++){const char*n=i?opacity_keys[i-1]:"preset";if(before[i])g_key_file_set_value(key,"effects",n,before[i]);else g_key_file_remove_key(key,"effects",n,NULL);}
 for(int i=0;i<6;i++)g_free(before[i]);return rc;
}
int cfg_set_effect_choice(int value){return cfg_set_effect_preset(sangui_shm_cfg_effect_preset_for_choice(value));}
void cfg_cycle_effect_preset(void){int p=cfg_effect_preset();cfg_set_effect_preset(p==0?1:p==1?3:p==3?4:0);}
int cfg_set_surface_opacity(int mode,int value,int persist){
 if(!key||mode<0||mode>4)return -1;const char*n=opacity_keys[mode];char*old=persist?g_key_file_get_value(key,"effects",n,NULL):NULL;
 g_key_file_set_integer(key,"effects",n,CLAMP(value,65,100));if(!persist)return 0;
 int rc=cfg_save();if(rc){if(old)g_key_file_set_value(key,"effects",n,old);else g_key_file_remove_key(key,"effects",n,NULL);}g_free(old);return rc;
}
void cfg_change_opacity(int mode,int delta){cfg_set_surface_opacity(opacity_group(mode),cfg_surface_opacity(mode)+delta,1);}

static char*builtin_wallpaper(const char*file_name){
 char*exe=g_file_read_link("/proc/self/exe",NULL);if(exe){char*dir=g_path_get_dirname(exe),*path=g_build_filename(dir,"assets",file_name,NULL);g_free(exe);g_free(dir);if(g_file_test(path,G_FILE_TEST_IS_REGULAR))return path;g_free(path);}
 const char *const *dirs=g_get_system_data_dirs();char*path=g_build_filename(g_get_user_data_dir(),"sangui","wallpapers",file_name,NULL);if(g_file_test(path,G_FILE_TEST_IS_REGULAR))return path;g_free(path);
 for(int i=0;dirs[i];i++){path=g_build_filename(dirs[i],"sangui","wallpapers",file_name,NULL);if(g_file_test(path,G_FILE_TEST_IS_REGULAR))return path;g_free(path);}return NULL;
}
char*cfg_wallpaper_gallery_root(void){char*p=builtin_wallpaper("pulse.jpg");if(!p)return NULL;char*dir=g_path_get_dirname(p);g_free(p);return dir;}
const char*cfg_wallpaper_name(void){return wallpaper?wallpaper:"Pulse";}
char*cfg_wallpaper_path(void){
 const char*n=cfg_wallpaper_name();if(!strcmp(n,"Pulse Angular"))return builtin_wallpaper("pulse-angular.jpg");
 if(g_path_is_absolute(n)&&g_file_test(n,G_FILE_TEST_IS_REGULAR))return g_strdup(n);
 return builtin_wallpaper("pulse.jpg");
}
int cfg_wallpaper_count(void){return wallpapers?(int)wallpapers->len:0;}
const char*cfg_wallpaper_at(int i){return wallpapers&&i>=0&&(guint)i<wallpapers->len?g_ptr_array_index(wallpapers,i):"";}
int cfg_wallpaper_index(void){for(int i=0;i<cfg_wallpaper_count();i++)if(!strcmp(cfg_wallpaper_name(),cfg_wallpaper_at(i)))return i;return 0;}
int cfg_set_wallpaper(int i){
 if(i<0||i>=cfg_wallpaper_count())return -1;g_free(wallpaper);wallpaper=g_strdup(cfg_wallpaper_at(i));
 g_key_file_set_string(key,"wallpaper","selected",wallpaper);wallpaper_rev++;theme_load();return cfg_save();
}
int cfg_set_wallpaper_path(const char*path){
 if(!key||!wallpapers||!selected_image_valid(path))return -1;char*old=wallpaper,*saved=g_key_file_get_string(key,"wallpaper","selected",NULL);wallpaper=g_strdup(path);
 g_key_file_set_string(key,"wallpaper","selected",wallpaper);int r=cfg_save();
 if(r){if(saved)g_key_file_set_string(key,"wallpaper","selected",saved);else g_key_file_remove_key(key,"wallpaper","selected",NULL);g_free(wallpaper);wallpaper=old;g_free(saved);return r;}
 g_free(saved);g_free(old);bool found=false;for(guint i=0;i<wallpapers->len;i++)if(!strcmp(path,g_ptr_array_index(wallpapers,i)))found=true;
 if(!found){if(wallpapers->len>=67)g_ptr_array_remove_index(wallpapers,wallpapers->len-1);g_ptr_array_add(wallpapers,g_strdup(path));}
 wallpaper_rev++;theme_load();return 0;
}
void cfg_next_wallpaper(void){int n=cfg_wallpaper_count();if(n)cfg_set_wallpaper((cfg_wallpaper_index()+1)%n);}
/* Per-output records are bounded by the existing compositor discovery limit.
 * A revision changes only when that output selection changes or Retry is used. */
#define VIDEO_OUTPUTS 16
struct video_cfg {char name[128];char *file,*poster;int enabled,hwdec,phase,fit;uint64_t rev;};
static struct video_cfg video_cfgs[VIDEO_OUTPUTS];
static int video_count,video_selected;
static uint64_t video_serial;
static char video_palette_name[128];
static bool video_name_ok(const char*n){return name_policy(n,3);}
static struct video_cfg *video_cfg(const char*name){if(!name)return NULL;for(int i=0;i<video_count;i++)if(!strcmp(name,video_cfgs[i].name))return &video_cfgs[i];return NULL;}
static char *video_group(const char*name){return g_strdup_printf("wallpaper-video %s",name);}
static bool video_local(const char*p,int poster){
 if(!p||!g_path_is_absolute(p)||strlen(p)>4095||!g_utf8_validate(p,-1,NULL))return false;
 struct stat st;if(stat(p,&st)||!S_ISREG(st.st_mode)||access(p,R_OK))return false;
 return text_policy(p,poster?2:3);
}
static void video_read(struct video_cfg*v){
 char*g=video_group(v->name),*f=g_key_file_get_string(key,g,"file",NULL),*p=g_key_file_get_string(key,g,"poster",NULL);
 int en=g_key_file_get_boolean(key,g,"enabled",NULL),hw=g_key_file_get_boolean(key,g,"hwdec",NULL);g_free(g);int fit=cfg_wallpaper_video_fit(v->name);
 if(!f)f=g_strdup("");if(!p)p=g_strdup("");
 if(!v->rev||v->enabled!=en||v->hwdec!=hw||v->fit!=fit||g_strcmp0(v->file,f)||g_strcmp0(v->poster,p)){
   g_free(v->file);g_free(v->poster);v->file=f;v->poster=p;v->enabled=en;v->hwdec=hw;v->fit=fit;v->rev=++video_serial;
 }else{g_free(f);g_free(p);}
}
static void video_reload(void){for(int i=0;i<video_count;i++)video_read(&video_cfgs[i]);}
static void video_clear(void){for(int i=0;i<video_count;i++){g_free(video_cfgs[i].file);g_free(video_cfgs[i].poster);}memset(video_cfgs,0,sizeof video_cfgs);video_count=video_selected=0;video_palette_name[0]=0;}
int cfg_video_outputs(const char*const*names,int n){
 const char*unique[VIDEO_OUTPUTS];int count=0;
 for(int i=0;i<n&&count<VIDEO_OUTPUTS;i++){if(!video_name_ok(names[i]))continue;bool duplicate=false;for(int j=0;j<count;j++)if(!strcmp(names[i],unique[j]))duplicate=true;if(!duplicate)unique[count++]=names[i];}
 bool same=count==video_count;for(int i=0;same&&i<count;i++)if(strcmp(unique[i],video_cfgs[i].name))same=false;if(same)return 0;
 char prev[128];g_strlcpy(prev,cfg_video_selected(),sizeof prev);
 struct video_cfg old[VIDEO_OUTPUTS];memcpy(old,video_cfgs,sizeof old);memset(video_cfgs,0,sizeof video_cfgs);int old_count=video_count;video_count=count;video_selected=0;
 for(int i=0;i<count;i++){
   for(int j=0;j<old_count;j++)if(!strcmp(unique[i],old[j].name)){video_cfgs[i]=old[j];memset(&old[j],0,sizeof old[j]);break;}
   if(!video_cfgs[i].name[0]){g_strlcpy(video_cfgs[i].name,unique[i],sizeof video_cfgs[i].name);video_read(&video_cfgs[i]);}
   if(!strcmp(unique[i],prev))video_selected=i;
 }
 for(int j=0;j<old_count;j++){g_free(old[j].file);g_free(old[j].poster);}
 return 1;
}
char *cfg_panel_primary(void){
 char*p=key?g_key_file_get_string(key,"panel","primary-output",NULL):NULL;
 if(p&&strlen(p)>=128){g_free(p);p=NULL;}return p?p:g_strdup("");
}
int cfg_panel_primary_index(void){
 char*p=cfg_panel_primary();int ix=0;for(int i=0;i<video_count;i++)if(!strcmp(p,video_cfgs[i].name)){ix=i+1;break;}g_free(p);return ix;
}
int cfg_panel_set_primary(int index){
 if(!key||index<0||index>video_count)return -1;
 char*old=cfg_panel_primary();g_key_file_set_string(key,"panel","primary-output",index?video_cfgs[index-1].name:"");
 int rc=cfg_save();if(rc)g_key_file_set_string(key,"panel","primary-output",old);g_free(old);return rc;
}
int cfg_panel_all_outputs(void){return key&&g_key_file_get_boolean(key,"panel","all-outputs",NULL);}
int cfg_panel_set_all_outputs(int enabled){
 if(!key)return -1;int old=cfg_panel_all_outputs();g_key_file_set_boolean(key,"panel","all-outputs",enabled!=0);
 int rc=cfg_save();if(rc)g_key_file_set_boolean(key,"panel","all-outputs",old);return rc;
}
#ifndef SANGUI_CONFIG_LOCK_ONLY
#include "weather_config.inc"
#endif
int cfg_agenda_enabled(void){
 if(!key)return 0;
 if(!g_key_file_has_key(key,"agenda","enabled",NULL))return 1;
 return g_key_file_get_boolean(key,"agenda","enabled",NULL);
}
int cfg_set_agenda_enabled(int enabled){
 if(!key||enabled<0||enabled>1)return -1;int old=cfg_agenda_enabled();if(old==enabled)return 0;
 char*raw=g_key_file_get_value(key,"agenda","enabled",NULL);
 g_key_file_set_boolean(key,"agenda","enabled",enabled!=0);int rc=cfg_save();
 if(rc){if(raw)g_key_file_set_value(key,"agenda","enabled",raw);else g_key_file_remove_key(key,"agenda","enabled",NULL);}
 g_free(raw);return rc;
}
static const char*desktop_keys[]={"enabled","clock","media","resources","all-outputs","fallback"};
static const char*desktop_kind(int kind){return kind==160?"clock":kind==161?"media":kind==162?"resources":NULL;}
static bool desktop_output_valid(const char*name){return name&&*name&&strlen(name)<128&&safe_name(name);}
int cfg_desktop_flag(int field){
 if(!key||field<0||field>5)return 0;
 GError*err=NULL;int value=g_key_file_get_boolean(key,"desktop-widgets",desktop_keys[field],&err);
 if(err){g_error_free(err);return field>=1&&field<=3;}
 return value!=0;
}
static void desktop_restore(const char*group,const char*name,const char*old){if(old)g_key_file_set_value(key,group,name,old);else g_key_file_remove_key(key,group,name,NULL);}
int cfg_desktop_set_flag(int field,int value){
 if(!key||field<0||field>5||value<0||value>1)return -1;
 if(cfg_desktop_flag(field)==value)return 0;
 const char*name=desktop_keys[field];char*old=g_key_file_get_value(key,"desktop-widgets",name,NULL);
 g_key_file_set_boolean(key,"desktop-widgets",name,value!=0);int rc=cfg_save();
 if(rc)desktop_restore("desktop-widgets",name,old);else{if(field==0&&!value)desktop_edit=false;desktop_revision++;}
 g_free(old);return rc;
}
int cfg_desktop_edit(void){return desktop_edit&&cfg_desktop_flag(0);}
int cfg_desktop_set_edit(int value){if(value<0||value>1||(value&&!cfg_desktop_flag(0)))return -1;if(desktop_edit!=(value!=0)){desktop_edit=value!=0;desktop_revision++;}return 0;}
uint64_t cfg_desktop_revision(void){return desktop_revision;}
int cfg_desktop_explicit_output(void){
 char*p=key?g_key_file_get_string(key,"desktop-widgets","output",NULL):NULL;
 bool valid=desktop_output_valid(p);g_free(p);return valid;
}
char*cfg_desktop_output(void){
 char*p=key?g_key_file_get_string(key,"desktop-widgets","output",NULL):NULL;
 if(!desktop_output_valid(p)){g_free(p);return cfg_panel_primary();}return p;
}
int cfg_desktop_set_output(const char*output){
 if(!key||!desktop_output_valid(output))return -1;
 char*old=g_key_file_get_value(key,"desktop-widgets","output",NULL);
 if(old&&!strcmp(old,output)){g_free(old);return 0;}
 g_key_file_set_string(key,"desktop-widgets","output",output);int rc=cfg_save();
 if(rc)desktop_restore("desktop-widgets","output",old);else desktop_revision++;
 g_free(old);return rc;
}
int cfg_desktop_kind_enabled(const char*output,int kind){
 const char*name=desktop_kind(kind);if(!key||!name||!desktop_output_valid(output))return 0;
 char*g=g_strdup_printf("desktop-widget:%s",output),*k=g_strdup_printf("%s-enabled",name);
 GError*err=NULL;int enabled=g_key_file_get_boolean(key,g,k,&err);
 if(err){g_error_free(err);enabled=cfg_desktop_flag(kind-159);}
 g_free(g);g_free(k);return enabled!=0;
}
int cfg_desktop_set_kind_enabled(const char*output,int kind,int value){
 const char*name=desktop_kind(kind);if(!key||!name||!desktop_output_valid(output)||(value!=0&&value!=1))return -1;
 char*g=g_strdup_printf("desktop-widget:%s",output),*k=g_strdup_printf("%s-enabled",name);
 char*old=g_key_file_get_value(key,g,k,NULL);
 g_key_file_set_boolean(key,g,k,value!=0);int rc=cfg_save();
 if(rc)desktop_restore(g,k,old);else desktop_revision++;
 g_free(g);g_free(k);g_free(old);return rc;
}
int cfg_desktop_position(const char*output,int kind,int*x,int*y){
 const char*name=desktop_kind(kind);if(!key||!name||!desktop_output_valid(output)||!x||!y)return -1;
 char*g=g_strdup_printf("desktop-widget:%s",output),*kx=g_strdup_printf("%s-x",name),*ky=g_strdup_printf("%s-y",name);
 GError*ex=NULL,*ey=NULL;int px=g_key_file_get_integer(key,g,kx,&ex),py=g_key_file_get_integer(key,g,ky,&ey);
 *x=ex||px<0||px>16384?24:px;*y=ey||py<0||py>16384?(kind==160?24:kind==161?144:312):py;
 if(ex)g_error_free(ex);if(ey)g_error_free(ey);g_free(g);g_free(kx);g_free(ky);return 0;
}
int cfg_desktop_set_position(const char*output,int kind,int x,int y){
 const char*name=desktop_kind(kind);if(!key||!name||!desktop_output_valid(output)||x<0||x>16384||y<0||y>16384)return -1;
 char*g=g_strdup_printf("desktop-widget:%s",output),*kx=g_strdup_printf("%s-x",name),*ky=g_strdup_printf("%s-y",name);
 char*ox=g_key_file_get_value(key,g,kx,NULL),*oy=g_key_file_get_value(key,g,ky,NULL);
 g_key_file_set_integer(key,g,kx,x);g_key_file_set_integer(key,g,ky,y);
 int rc=cfg_save();if(rc){desktop_restore(g,kx,ox);desktop_restore(g,ky,oy);}else desktop_revision++;
 g_free(g);g_free(kx);g_free(ky);g_free(ox);g_free(oy);return rc;
}
int cfg_video_output_count(void){return video_count;}
const char*cfg_video_output_name(int i){return i>=0&&i<video_count?video_cfgs[i].name:"";}
const char*cfg_video_selected(void){return cfg_video_output_name(video_selected);}
int cfg_video_selected_index(void){return video_count?video_selected:0;}
int cfg_video_select(int i){if(i<0||i>=video_count)return -1;video_selected=i;return 0;}
int cfg_video_enabled(const char*name){struct video_cfg*v=video_cfg(name);return v?v->enabled:0;}
int cfg_video_hwdec(const char*name){struct video_cfg*v=video_cfg(name);return v?v->hwdec:0;}
char*cfg_video_path(const char*name,int poster){struct video_cfg*v=video_cfg(name);return g_strdup(v?(poster?v->poster:v->file):"");}
uint64_t cfg_video_revision(const char*name){struct video_cfg*v=video_cfg(name);return v?v->rev:0;}
static int video_updated(struct video_cfg*v){video_read(v);wallpaper_rev++;theme_load();return cfg_save();}
int cfg_video_set_path(const char*name,int poster,const char*path){
 struct video_cfg*v=video_cfg(name);if(!v||!path||(*path&&!video_local(path,poster)))return -1;
 char*g=video_group(name);g_key_file_set_string(key,g,poster?"poster":"file",path);if(!poster&&!*path)g_key_file_set_boolean(key,g,"enabled",FALSE);g_free(g);return video_updated(v);
}
int cfg_video_set_enabled(const char*name,int enabled){
 struct video_cfg*v=video_cfg(name);if(!v||(enabled&&!video_local(v->file,0)))return -1;
 char*g=video_group(name);g_key_file_set_boolean(key,g,"enabled",!!enabled);g_free(g);return video_updated(v);
}
int cfg_video_set_hwdec(const char*name,int enabled){
 struct video_cfg*v=video_cfg(name);if(!v)return -1;char*g=video_group(name);g_key_file_set_boolean(key,g,"hwdec",!!enabled);g_free(g);return video_updated(v);
}
int cfg_video_retry(const char*name){struct video_cfg*v=video_cfg(name);if(!v||!v->enabled)return -1;v->rev=++video_serial;return 0;}
int cfg_video_phase(const char*name){struct video_cfg*v=video_cfg(name);return v?v->phase:0;}
int cfg_video_set_phase(const char*name,int phase){struct video_cfg*v=video_cfg(name);if(!v||v->phase==phase)return 0;v->phase=phase;return 1;}
int cfg_video_palette_output(const char*name){if(!name)name="";if(!strcmp(video_palette_name,name))return 0;g_strlcpy(video_palette_name,name,sizeof video_palette_name);theme_load();return 1;}
char*cfg_video_poster_path(const char*name){struct video_cfg*v=video_cfg(name);return v&&v->enabled&&video_local(v->poster,1)?g_strdup(v->poster):NULL;}
char*cfg_video_palette_path(void){return cfg_wallpaper_managed()?cfg_video_poster_path(video_palette_name):NULL;}
/* Gallery keeps the global fallback and per-connector choices separate. */
static char*wallpaper_output_group(const char*name){return name&&*name&&video_name_ok(name)?g_strdup_printf("wallpaper:%s",name):NULL;}
char*cfg_wallpaper_output_path(const char*name){
 char*g=wallpaper_output_group(name),*p=g?g_key_file_get_string(key,g,"selected",NULL):NULL;g_free(g);
 if(p&&g_path_is_absolute(p)&&g_file_test(p,G_FILE_TEST_IS_REGULAR))return p;g_free(p);return cfg_wallpaper_path();
}
static int fit_value(const char*value){return !g_strcmp0(value,"contain")?1:!g_strcmp0(value,"stretch")?2:0;}
int cfg_wallpaper_output_fit(const char*name){
 char*g=wallpaper_output_group(name),*v=g?g_key_file_get_string(key,g,"fit",NULL):NULL;g_free(g);
 if(!v)v=g_key_file_get_string(key,"wallpaper","fit",NULL);int n=fit_value(v);g_free(v);return n;
}
int cfg_wallpaper_video_fit(const char*name){
 char*g=wallpaper_output_group(name),*v=g?g_key_file_get_string(key,g,"fit",NULL):NULL;g_free(g);
 int n=v?fit_value(v):1;g_free(v);return n;
}
static void wallpaper_output_write(const char*name,int kind,const char*path,const char*fit){
 char*g=wallpaper_output_group(name),*video=video_group(name);
 g_key_file_set_string(key,g,"fit",fit);
 if(kind==1){g_key_file_set_string(key,g,"selected",path);g_key_file_set_boolean(key,video,"enabled",FALSE);}
 else {g_key_file_set_string(key,video,"file",path);g_key_file_set_boolean(key,video,"enabled",TRUE);}
 g_free(g);g_free(video);
}
int cfg_wallpaper_gallery_apply(const char*name,int kind,const char*path,int fit){
 static const char*fits[]={"crop","contain","stretch"};
 if(!key||!name||fit<0||fit>2||(kind!=1&&kind!=2)||(*name&&!video_cfg(name))||
    (kind==1?!selected_image_valid(path):(!video_count||!video_local(path,0))))return -1;
 gsize old_len=0;char*old_data=g_key_file_to_data(key,&old_len,NULL);
 if(*name)wallpaper_output_write(name,kind,path,fits[fit]);
 else {
   if(kind==1){g_key_file_set_string(key,"wallpaper","selected",path);g_key_file_set_string(key,"wallpaper","fit",fits[fit]);}
   for(int i=0;i<video_count;i++)wallpaper_output_write(video_cfgs[i].name,kind,path,fits[fit]);
 }
 int rc=cfg_save();
 if(rc){g_key_file_unref(key);key=g_key_file_new();g_key_file_load_from_data(key,old_data,old_len,G_KEY_FILE_KEEP_COMMENTS,NULL);}
 else {if(!*name&&kind==1){g_free(wallpaper);wallpaper=g_strdup(path);bool found=false;for(guint i=0;i<wallpapers->len;i++)if(!strcmp(path,g_ptr_array_index(wallpapers,i)))found=true;if(!found){if(wallpapers->len>=67)g_ptr_array_remove_index(wallpapers,wallpapers->len-1);g_ptr_array_add(wallpapers,g_strdup(path));}}video_reload();wallpaper_rev++;theme_load();}
 g_free(old_data);return rc;
}
char*cfg_wallpaper_palette_output(void){char*p=key?g_key_file_get_string(key,"wallpaper","palette-output",NULL):NULL;if(!p||(*p&&!video_name_ok(p))){g_free(p);return g_strdup("");}return p;}
int cfg_wallpaper_gallery_palette(const char*name){
 if(!key||!name||(*name&&!video_cfg(name)))return -1;
 char*old=g_key_file_get_value(key,"wallpaper","palette-output",NULL);g_key_file_set_string(key,"wallpaper","palette-output",name);
 int rc=cfg_save();if(rc)desktop_restore("wallpaper","palette-output",old);else {wallpaper_rev++;theme_load();}g_free(old);return rc;
}
int cfg_wallpaper_managed(void){return g_key_file_get_boolean(key,"wallpaper","managed",NULL);}
void cfg_toggle_wallpaper(void){g_key_file_set_boolean(key,"wallpaper","managed",!cfg_wallpaper_managed());wallpaper_rev++;theme_load();cfg_save();}
unsigned cfg_wallpaper_revision(void){return wallpaper_rev;}
unsigned cfg_palette_revision(void){return palette_rev;}
int cfg_auto_palette(void){return g_key_file_get_boolean(key,"wallpaper","auto_palette",NULL);}
int cfg_set_color_source(int from_wallpaper){g_key_file_set_boolean(key,"wallpaper","auto_palette",from_wallpaper!=0);theme_load();return cfg_save();}
void cfg_toggle_auto_palette(void){cfg_set_color_source(!cfg_auto_palette());}
void cfg_set_palette(const uint32_t*p,int count){if(count==8){for(int i=0;i<7;i++)colors[i]=p[i]&0xffffff;on_accent=p[7]&0xffffff;on_accent_valid=true;}}
void cfg_set_focus_color(uint32_t color){focus_color=color&0xffffff;}
uint32_t cfg_theme_border(void){char*v=g_key_file_get_string(key,"theme_export","active_border",NULL);uint32_t c=parse_color(v,cfg_target_color(C_FOCUS));g_free(v);return c;}
char*cfg_theme_border_text(void){char*v=key?g_key_file_get_string(key,"theme_export","active_border",NULL):NULL;if(!v||parse_color(v,0x1000000)>0xffffff){g_free(v);return g_strdup("");}return v;}
int cfg_set_theme_border(const char*text){if(!key||!text||(*text&&parse_color(text,0x1000000)>0xffffff))return -1;char*old=g_key_file_get_string(key,"theme_export","active_border",NULL);if(*text)g_key_file_set_string(key,"theme_export","active_border",text);else g_key_file_remove_key(key,"theme_export","active_border",NULL);int rc=cfg_save();if(rc){if(old)g_key_file_set_string(key,"theme_export","active_border",old);else g_key_file_remove_key(key,"theme_export","active_border",NULL);}else palette_rev++;g_free(old);return rc;}
const char*cfg_app_theme_root(void){return root;}
int cfg_app_theme_mask(void){
 const char*names[]={"gtk","qt","kitty","wezterm","ghostty","hyprtoolkit"};int mask=0;
 if(key)for(size_t i=0;i<G_N_ELEMENTS(names);i++)if(g_key_file_get_boolean(key,"theme_export",names[i],NULL))mask|=1<<i;
 return mask;
}
int cfg_theme_export_enabled(void){return g_key_file_get_boolean(key,"theme_export","hyprland",NULL);}
void cfg_toggle_theme_export(void){g_key_file_set_boolean(key,"theme_export","hyprland",!cfg_theme_export_enabled());palette_rev++;cfg_save();}
int cfg_write_theme_export(const char*legacy,const char*lua){
 char*dir=g_build_filename(root,"generated",NULL);int rc=-1;
 if(g_mkdir_with_parents(dir,0700)==0){
   char*a=g_build_filename(dir,"hyprland-theme.conf",NULL),*b=g_build_filename(dir,"hyprland-theme.lua",NULL);
   bool first=g_file_set_contents_full(a,legacy,-1,G_FILE_SET_CONTENTS_CONSISTENT|G_FILE_SET_CONTENTS_DURABLE,0600,NULL);
   bool second=g_file_set_contents_full(b,lua,-1,G_FILE_SET_CONTENTS_CONSISTENT|G_FILE_SET_CONTENTS_DURABLE,0600,NULL);
   rc=first&&second?0:-1;g_free(a);g_free(b);
 }g_free(dir);return rc;
}

int cfg_preview_delay(void){
 if(!g_key_file_has_key(key,"taskbar","preview_delay",NULL))return 350;
 int value=g_key_file_get_integer(key,"taskbar","preview_delay",NULL);return value>=100&&value<=1000?value:350;
}
void cfg_cycle_preview_delay(void){int value=cfg_preview_delay()+50;if(value>650)value=250;g_key_file_set_integer(key,"taskbar","preview_delay",value);cfg_save();}

int cfg_set_preview_delay(int value){g_key_file_set_integer(key,"taskbar","preview_delay",CLAMP(value,100,1000));return cfg_save();}
int cfg_screenshot_option(int i){
 const char*names[]={"include_cursor","behavior","copy"};if(i<0||i>2)return 0;
 if(i==0&&!g_key_file_has_key(key,"screenshot",names[i],NULL))return g_key_file_get_boolean(key,"screenshot","cursor",NULL);
 if(i==1){char*v=g_key_file_get_string(key,"screenshot",names[i],NULL);int n=v&&!strcmp(v,"direct");g_free(v);return n;}
 return g_key_file_get_boolean(key,"screenshot",names[i],NULL);
}
int cfg_set_screenshot_option(int i,int value){
 const char*names[]={"include_cursor","behavior","copy"};if(i<0||i>2)return -1;
 if(i==0)g_key_file_remove_key(key,"screenshot","cursor",NULL);
 if(i==1)g_key_file_set_string(key,"screenshot",names[i],value?"direct":"editor");
 else g_key_file_set_boolean(key,"screenshot",names[i],value!=0);
 return cfg_save();
}
char*cfg_screenshot_directory(void){
 char*p=g_key_file_get_string(key,"screenshot","directory",NULL);
 if(p&&(!text_policy(p,4)||!g_utf8_validate(p,-1,NULL)))g_clear_pointer(&p,g_free);return p;
}
int cfg_set_screenshot_directory(const char*path){
 if(!text_policy(path,5)||!g_utf8_validate(path,-1,NULL))return -1;
 if(*path)g_key_file_set_string(key,"screenshot","directory",path);
 else g_key_file_remove_key(key,"screenshot","directory",NULL);
 return cfg_save();
}

static bool provider_id_ok(const char*id){return name_policy(id,2);}
const char*cfg_runner_manifest(void){return runner_manifest?runner_manifest:"";}
int cfg_runner_provider_enabled(const char*id){if(!provider_id_ok(id))return 0;GError*err=NULL;int n=g_key_file_get_boolean(key,"runner-providers",id,&err);if(err){g_error_free(err);return 0;}return n;}
int cfg_set_runner_provider_enabled(const char*id,int enabled){
 if(!key||!provider_id_ok(id))return -1;char*old=g_key_file_get_value(key,"runner-providers",id,NULL);
 g_key_file_set_boolean(key,"runner-providers",id,enabled!=0);int rc=cfg_save();
 if(rc){if(old)g_key_file_set_value(key,"runner-providers",id,old);else g_key_file_remove_key(key,"runner-providers",id,NULL);}g_free(old);return rc;
}
static char*runner_file_root_checked(const char*path){
 if(!text_policy(path,0)||strlen(path)>255||!g_utf8_validate(path,-1,NULL))return NULL;
 char*actual=realpath(path,NULL);if(!actual)return NULL;char*clean=g_canonicalize_filename(path,NULL);struct stat st;
 bool good=!strcmp(actual,clean)&&strcmp(actual,"/")&&strlen(actual)<=255&&!stat(actual,&st)&&S_ISDIR(st.st_mode);
 g_free(clean);if(!good){free(actual);return NULL;}char*result=g_strdup(actual);free(actual);return result;
}
char*cfg_runner_file_root(void){
 char*p=g_key_file_get_string(key,"runner-providers","file-root",NULL);
 if(!text_policy(p,0)||strlen(p)>255||!g_utf8_validate(p,-1,NULL)){g_free(p);return NULL;}
 char*clean=g_canonicalize_filename(p,NULL);bool valid=!strcmp(p,clean)&&strcmp(p,"/");g_free(clean);if(!valid)g_clear_pointer(&p,g_free);return p;
}
int cfg_set_runner_file_root(const char*path){
 if(!path||!key)return -1;char*normal=*path?runner_file_root_checked(path):NULL;if(*path&&!normal)return -1;
 char*old=g_key_file_get_string(key,"runner-providers","file-root",NULL);
 if(normal)g_key_file_set_string(key,"runner-providers","file-root",normal);else g_key_file_remove_key(key,"runner-providers","file-root",NULL);
 int rc=cfg_save();if(rc){if(old)g_key_file_set_string(key,"runner-providers","file-root",old);else g_key_file_remove_key(key,"runner-providers","file-root",NULL);}
 g_free(normal);g_free(old);return rc;
}


int cfg_clipboard_enabled(void){return key&&g_key_file_get_boolean(key,"clipboard","enabled",NULL);}
int cfg_set_clipboard_enabled(int value){
 if(!key)return -1;
 int old=cfg_clipboard_enabled();g_key_file_set_boolean(key,"clipboard","enabled",value!=0);
 int result=cfg_save();if(result&&value)g_key_file_set_boolean(key,"clipboard","enabled",old!=0);return result;
}

// Notification ownership is explicit and off for every fresh configuration.
int cfg_notifications_enabled(void){return key&&g_key_file_get_boolean(key,"notifications","enabled",NULL);}
int cfg_notifications_set(int enabled){
 if(!key)return -1;
 gboolean old=cfg_notifications_enabled();g_key_file_set_boolean(key,"notifications","enabled",enabled!=0);
 if(cfg_save()==0)return 0;
 g_key_file_set_boolean(key,"notifications","enabled",old);return -1;
}
int cfg_notification_bell_left(void){return notification_bell_left;}
int cfg_notification_margin(int axis){
 const char*n=axis?"margin-right":"margin-top";
 return key&&g_key_file_has_key(key,"notifications",n,NULL)?CLAMP(g_key_file_get_integer(key,"notifications",n,NULL),0,96):12;
}
char *cfg_notification_output(void){return key?g_key_file_get_string(key,"notifications","output",NULL):NULL;}
static int notification_write(const char*n,const char*v){if(!key)return -1;char*old=g_key_file_get_string(key,"notifications",n,NULL);g_key_file_set_string(key,"notifications",n,v);int rc=cfg_save();if(rc){if(old)g_key_file_set_string(key,"notifications",n,old);else g_key_file_remove_key(key,"notifications",n,NULL);}g_free(old);return rc;}
int cfg_set_notification_bell_left(int left){if(left<0||left>1)return -1;int rc=notification_write("bell-side",left?"left":"right");if(!rc)notification_bell_left=left;return rc;}
int cfg_set_notification_margin(int axis,int margin){if(axis<0||axis>1||margin<0||margin>96)return -1;char v[8];snprintf(v,sizeof v,"%d",margin);return notification_write(axis?"margin-right":"margin-top",v);}
int cfg_notification_output_index(void){char*p=cfg_notification_output();int i=0;for(int j=0;p&&j<cfg_video_output_count();j++)if(!strcmp(p,cfg_video_output_name(j))){i=j+1;break;}g_free(p);return i;}
int cfg_set_notification_output(int index){if(index<0||index>cfg_video_output_count())return -1;return notification_write("output",index?cfg_video_output_name(index-1):"");}
/* Footer Places: ordered stable IDs, never commands or URIs. */
static int start_place_builtin(const char *id){return !g_strcmp0(id,"home")?1:!g_strcmp0(id,"downloads")?2:!g_strcmp0(id,"documents")?3:0;}
static bool start_place_id(const char*id){return name_policy(id,4);}
static char *start_place_group(const char*id){return start_place_id(id)?g_strdup_printf("start-place:%s",id):NULL;}
static bool start_place_local(const char*p){return text_policy(p,0)&&g_utf8_validate(p,-1,NULL);}
static bool start_place_icon_valid(const char*i){if(!i||strlen(i)>=4096||!g_utf8_validate(i,-1,NULL)||strpbrk(i,"\r\n\t"))return false;if(!*i)return true;if(start_place_local(i)){struct stat st;return text_policy(i,2)&&g_stat(i,&st)==0&&S_ISREG(st.st_mode)&&st.st_size>0&&st.st_size<=8*1024*1024;}return name_policy(i,5);}
int cfg_start_grid_rows(void){return key&&g_key_file_get_integer(key,"start","grid_rows",NULL)==4?4:3;}
int cfg_set_start_grid_rows(int rows){if(!key||(rows!=3&&rows!=4))return -1;int old=cfg_start_grid_rows();g_key_file_set_integer(key,"start","grid_rows",rows);int r=cfg_save();if(r)g_key_file_set_integer(key,"start","grid_rows",old);return r;}
int cfg_start_places_enabled(void){
 if(g_key_file_has_key(key,"start","places_enabled",NULL))return g_key_file_get_boolean(key,"start","places_enabled",NULL);
 /* Migrate explicit legacy section omission; do not write while inspecting. */
 char *p=g_build_filename(root,"start-home.ini",NULL),*text=NULL;gsize n=0;int enabled=1;
 struct stat st;if(g_stat(p,&st)==0&&st.st_size>=0&&st.st_size<=4096&&g_file_get_contents(p,&text,&n,NULL)&&n<=4096){enabled=sangui_shm_cfg_places_legacy((const uint8_t*)text,strlen(text));}g_free(text);g_free(p);return enabled;
}
char *cfg_start_place_label(const char*id){int b=start_place_builtin(id);if(b)return g_strdup(b==1?"Home":b==2?"Downloads":"Documents");char*g=start_place_group(id);if(!g)return NULL;char*v=g_key_file_get_string(key,g,"label",NULL);g_free(g);if(!text_policy(v,1)||!g_utf8_validate(v,-1,NULL)){g_free(v);return NULL;}return v;}
char *cfg_start_place_path(const char*id){int b=start_place_builtin(id);if(b){const char*p=b==1?g_get_home_dir():g_get_user_special_dir(b==2?G_USER_DIRECTORY_DOWNLOAD:G_USER_DIRECTORY_DOCUMENTS);return p?g_strdup(p):NULL;}char*g=start_place_group(id);if(!g)return NULL;char*v=g_key_file_get_string(key,g,"path",NULL);g_free(g);if(!start_place_local(v)){g_free(v);return NULL;}return v;}
char *cfg_start_place_icon(const char*id){int b=start_place_builtin(id);if(b)return g_strdup(b==1?"user-home":b==2?"folder-download":"folder-documents");char*g=start_place_group(id);if(!g)return NULL;char*v=g_key_file_get_string(key,g,"icon",NULL);g_free(g);if(!start_place_icon_valid(v)||!*v){g_free(v);return g_strdup("folder");}return v;}
static int place_label_exists(const char*id){if(!start_place_id(id))return 0;char*l=cfg_start_place_label(id);int ok=l!=NULL;g_free(l);return ok;}
static int place_available(const char*id){if(!start_place_id(id))return 0;char*l=cfg_start_place_label(id),*p=cfg_start_place_path(id);int ok=l&&(start_place_builtin(id)||p);g_free(l);g_free(p);return ok;}
char **cfg_start_places_ids(void){
 char**raw=g_key_file_has_key(key,"start","places",NULL)?g_key_file_get_string_list(key,"start","places",NULL,NULL):g_strsplit("home;downloads;documents",";",-1);
 char**next=list_plan(CFG_LIST_FILTER,(const char*const*)raw,list_len(raw),place_available,NULL,0,NULL,NULL,12);g_strfreev(raw);return next?next:g_new0(char*,1);
}
int cfg_start_places_set_enabled(int enabled){if(enabled<0||enabled>1)return -1;g_key_file_set_boolean(key,"start","places_enabled",enabled!=0);return cfg_save();}
int cfg_start_places_set_ids(const char*const*ids,int count){
 if(count<0||count>12)return -1;char**next=list_plan(CFG_LIST_STRICT,NULL,0,NULL,ids,count,place_label_exists,NULL,12);if(!next)return -1;
 g_key_file_set_string_list(key,"start","places",(const char*const*)next,list_len(next));g_strfreev(next);return cfg_save();
}
int cfg_start_place_set(const char*id,const char*label,const char*path,const char*icon){
 if(!start_place_id(id)||start_place_builtin(id)||!text_policy(label,1)||!g_utf8_validate(label,-1,NULL)||!start_place_local(path)||!g_file_test(path,G_FILE_TEST_IS_DIR)||!start_place_icon_valid(icon))return -1;
 char**ids=cfg_start_places_ids();gsize n=list_len(ids);char**next=list_plan(CFG_LIST_APPEND,(const char*const*)ids,n,NULL,NULL,0,NULL,id,12);g_strfreev(ids);if(!next)return -1;
 char*g=start_place_group(id);g_key_file_set_string(key,g,"label",label);g_key_file_set_string(key,g,"path",path);g_key_file_set_string(key,g,"icon",*icon?icon:"folder");g_free(g);
 if(list_len(next)>n)g_key_file_set_string_list(key,"start","places",(const char*const*)next,list_len(next));g_strfreev(next);return cfg_save();
}
int cfg_start_place_remove(const char*id){
 if(!start_place_id(id))return -1;char**ids=cfg_start_places_ids();char**next=list_plan(CFG_LIST_REMOVE,(const char*const*)ids,list_len(ids),NULL,NULL,0,NULL,id,0);g_strfreev(ids);if(!next)return -1;
 if(!start_place_builtin(id)){char*g=start_place_group(id);g_key_file_remove_group(key,g,NULL);g_free(g);}g_key_file_set_string_list(key,"start","places",(const char*const*)next,list_len(next));g_strfreev(next);return cfg_save();
}

#ifndef SANGUI_CONFIG_LOCK_ONLY
#include "workspace_profiles_config.inc"
#endif
