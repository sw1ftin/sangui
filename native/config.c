#define _GNU_SOURCE
#include "config.h"
#include <glib/gstdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
static GKeyFile *key;
static char *root,*file,*theme_dir,*bg_dir;
static GPtrArray *themes,*backgrounds,*wallpapers;
static char *wallpaper;static unsigned wallpaper_rev,palette_rev;
static void video_reload(void);
static void video_clear(void);
static int modules[32], nm, language, labels, motion;
static int undo_modules[32],undo_zones[32],undo_nm=-1;
static char *theme,*icons,*background,*runner_manifest;
static uint32_t colors[7],on_accent,focus_color,focus_override;static bool on_accent_valid,focus_override_valid;
static const char*names[]={NULL,"workspaces","start","tasks","wm-layout","language","clock","settings","tray","spacer","screenshot","runner"};
static const char*color_names[]={"background","panel","card","accent","text","muted","line"};
static const uint32_t palettes[][7]={
 {0x181a24,0x11131b,0x242735,0xf48fa4,0xf5f2f7,0xb4b8cb,0x3c4052},
 {0x17232b,0x101a21,0x253741,0x90d9c0,0xf0f6f7,0xb9cbd0,0x405964},
 {0xf5f1eb,0xe9e3da,0xe6ded4,0xa64157,0x29232b,0x645b65,0xbab0ba}
};
static char**tray_lists[2],**tray_forced;
static const char*builtin[]={"Sangui","Tundra","Paper"};
static struct {char*id,*label,*command;} plugins[16];static int np;
static bool safe_name(const char*s){return s&&*s&&strlen(s)<64&&strspn(s,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_- ")==strlen(s);}
static void free_strings(void){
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
static uint32_t parse_color(const char*s,uint32_t fallback){if(!s||strlen(s)!=7||s[0]!='#'||strspn(s+1,"0123456789abcdefABCDEF")!=6)return fallback;return (uint32_t)strtoul(s+1,NULL,16);}
static void theme_load(void){
 palette_rev++;on_accent_valid=false;focus_override_valid=false;memcpy(colors,palettes[0],sizeof colors);focus_color=colors[C_LINE];
 for(int i=0;i<3;i++)if(!strcmp(theme,builtin[i])){memcpy(colors,palettes[i],sizeof colors);return;}
 if(!safe_name(theme))return;
 char*p=g_strdup_printf("%s/%s.ini",theme_dir,theme);GKeyFile*k=g_key_file_new();
 if(g_key_file_load_from_file(k,p,G_KEY_FILE_NONE,NULL)){
   for(int i=0;i<7;i++){char*v=g_key_file_get_string(k,"colors",color_names[i],NULL);colors[i]=parse_color(v,colors[i]);g_free(v);}
   char*v=g_key_file_get_string(k,"colors","focus",NULL);uint32_t f=parse_color(v,0x1000000);g_free(v);if(f<=0xffffff){focus_override=f;focus_override_valid=true;}
 }
 g_key_file_unref(k);g_free(p);
}
static void plugins_load(void){
 char*pdir=g_build_filename(root,"plugins",NULL);GDir*d=g_dir_open(pdir,0,NULL);
 if(d){const char*n;while(np<16&&(n=g_dir_read_name(d))){
   if(!g_str_has_suffix(n,".ini"))continue;char*base=g_strndup(n,strlen(n)-4);
   if(!safe_name(base)){g_free(base);continue;}char*p=g_build_filename(pdir,n,NULL);GKeyFile*k=g_key_file_new();
   if(g_key_file_load_from_file(k,p,G_KEY_FILE_NONE,NULL)&&g_key_file_get_integer(k,"plugin","api",NULL)==1){
     char*l=g_key_file_get_string(k,"plugin","label",NULL);
     if(l&&g_utf8_validate(l,-1,NULL)&&strlen(l)<100){plugins[np].id=base;plugins[np].label=l;plugins[np].command=g_key_file_get_string(k,"plugin","command",NULL);np++;base=NULL;}else g_free(l);
   }g_key_file_unref(k);g_free(p);g_free(base);
 }g_dir_close(d);}g_free(pdir);
}
static int id_for(const char*n){if(!strcmp(n,"screenshot"))return 0;for(int i=1;i<=M_RUNNER;i++)if(!strcmp(n,names[i]))return i;for(int i=0;i<np;i++)if(!strcmp(n,plugins[i].id))return M_PLUGIN+i;return 0;}
void cfg_load(void){
 if(!root){root=g_build_filename(g_get_user_config_dir(),"sangui",NULL);file=g_build_filename(root,"config.ini",NULL);theme_dir=g_build_filename(root,"themes",NULL);bg_dir=g_build_filename(root,"backgrounds",NULL);}
 if(key)g_key_file_unref(key);key=g_key_file_new();free_strings();
 g_key_file_load_from_file(key,file,G_KEY_FILE_KEEP_COMMENTS,NULL);
 g_key_file_remove_key(key,"runner-providers","chatgpt",NULL);
 char*old_effect=g_key_file_get_string(key,"effects","preset",NULL);
 if(old_effect&&!g_ascii_strcasecmp(old_effect,"Glass"))g_key_file_set_string(key,"effects","preset","Soft");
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
 if(list){for(gsize i=0;i<len&&nm<32;i++){int id=id_for(list[i]);bool dup=false;for(int j=0;j<nm;j++)if(modules[j]==id)dup=true;if(id&&!dup)modules[nm++]=id;}g_strfreev(list);}
 else {int def[]={M_WORKSPACES,M_START,M_RUNNER,M_TASKS,M_WM_LAYOUT,M_LANGUAGE,M_TRAY,M_CLOCK};nm=sizeof def/sizeof def[0];memcpy(modules,def,sizeof def);}
 theme_load();video_reload();
}
void cfg_close(void){video_clear();if(key)g_key_file_unref(key);key=NULL;free_strings();g_clear_pointer(&root,g_free);g_clear_pointer(&file,g_free);g_clear_pointer(&theme_dir,g_free);g_clear_pointer(&bg_dir,g_free);}
int cfg_save(void){
 if(!key||g_mkdir_with_parents(root,0700)<0)return -1;
 const char*list[32];for(int i=0;i<nm;i++)list[i]=cfg_module_name(modules[i]);
 g_key_file_set_string_list(key,"panel","modules",list,nm);
 g_key_file_set_integer(key,"panel","language",language);g_key_file_set_boolean(key,"panel","labels",labels);g_key_file_set_boolean(key,"appearance","motion",motion);g_key_file_set_string(key,"appearance","theme",theme);g_key_file_set_string(key,"appearance","icons",icons);g_key_file_set_string(key,"appearance","background",background);
 gsize len=0;char*data=g_key_file_to_data(key,&len,NULL);bool ok=g_file_set_contents(file,data,(gssize)len,NULL);g_free(data);return ok?0:-1;
}
int cfg_nmodules(void){return nm;}
int cfg_module(int i){return i>=0&&i<nm?modules[i]:0;}
const char*cfg_module_name(int id){if(id>0&&id<=M_RUNNER&&id!=M_SCREENSHOT)return names[id];if(id>=M_PLUGIN&&id<M_PLUGIN+np)return plugins[id-M_PLUGIN].id;return "";}
int cfg_toggle(int id){if(!*cfg_module_name(id))return -1;for(int i=0;i<nm;i++)if(modules[i]==id){memmove(modules+i,modules+i+1,(nm-i-1)*sizeof modules[0]);nm--;return cfg_save();}if(nm<32){modules[nm++]=id;return cfg_save();}return -1;}
int cfg_move(int id,int delta){for(int i=0;i<nm;i++)if(modules[i]==id){int j=i+delta;if(j<0||j>=nm)return 0;int t=modules[i];modules[i]=modules[j];modules[j]=t;return cfg_save();}return -1;}
static uint32_t mix(uint32_t a,uint32_t b,int pct){
 uint32_t out=0;for(int s=0;s<24;s+=8)out|=(((a>>s&255)*(100-pct)+(b>>s&255)*pct)/100)<<s;return out;
}
uint32_t cfg_color(int t){
 if(t>=0&&t<7)return colors[t];
 if(t==C_HOVER)return mix(colors[C_CARD],colors[C_TEXT],9);
 if(t==C_SELECTED)return mix(colors[C_CARD],colors[C_ACCENT],20);
 if(t==C_FOCUS)return focus_override_valid&&!cfg_auto_palette()?focus_override:focus_color;
 if(t==C_ON_ACCENT){if(on_accent_valid)return on_accent;uint32_t a=colors[C_ACCENT];unsigned lum=2126*(a>>16&255)+7152*(a>>8&255)+722*(a&255);return lum>=1280000?0x171820:0xffffff;}
 return 0;
}
const char*cfg_theme(void){return theme?theme:"Sangui";}
const char*cfg_icon_theme(void){return icons?icons:"hicolor";}
int cfg_theme_count(void){return themes?(int)themes->len:0;}
const char*cfg_theme_at(int i){return themes&&i>=0&&(guint)i<themes->len?g_ptr_array_index(themes,i):"";}
int cfg_set_theme(int i){if(!*cfg_theme_at(i))return -1;g_free(theme);theme=g_strdup(cfg_theme_at(i));g_key_file_set_boolean(key,"wallpaper","auto_palette",FALSE);theme_load();return cfg_save();}
int cfg_lang_mode(void){return language;}
void cfg_cycle_lang(void){language=(language+1)%3;cfg_save();}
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
void cfg_next_bg(void){int n=cfg_bg_count();if(n)cfg_set_background((cfg_bg_index()+1)%n);}
const char*cfg_plugin_label(int id){return id>=M_PLUGIN&&id<M_PLUGIN+np?plugins[id-M_PLUGIN].label:"";}
const char*cfg_plugin_command(int id){return id>=M_PLUGIN&&id<M_PLUGIN+np?plugins[id-M_PLUGIN].command:NULL;}
int cfg_plugin_count(void){return np;}
int cfg_valid_desktop_id(const char*id){return id&&*id&&strlen(id)<256&&g_str_has_suffix(id,".desktop")&&!strpbrk(id,"/\\[];\r\n")&&g_utf8_validate(id,-1,NULL);}
char**cfg_pins(void){return g_key_file_get_string_list(key,g_key_file_has_key(key,"taskbar","pins",NULL)?"taskbar":"start","pins",NULL,NULL);}
int cfg_is_pin(const char*id){char**pins=cfg_pins();int found=0;if(pins&&id)for(int i=0;pins[i];i++)if(!strcmp(pins[i],id)){found=1;break;}g_strfreev(pins);return found;}
char**cfg_folders(void){return g_key_file_get_keys(key,"folders",NULL,NULL);}
char**cfg_folder_apps(const char*n){return g_key_file_get_string_list(key,"folders",n,NULL,NULL);}

static const char*shortcut_fields[]={"name","icon","command"};
static char*shortcut_group(const char*id){return cfg_valid_desktop_id(id)?g_strdup_printf("shortcut:%s",id):NULL;}
static char*alias_clean(const char*input){
 if(!input||!g_utf8_validate(input,-1,NULL))return NULL;char*v=g_utf8_normalize(input,-1,G_NORMALIZE_NFKC);if(!v)return NULL;g_strstrip(v);
 if(!*v||strlen(v)>64||strpbrk(v,",;")){g_free(v);return NULL;}
 for(const char*p=v;*p;p=g_utf8_next_char(p))if(g_unichar_iscntrl(g_utf8_get_char(p))){g_free(v);return NULL;}return v;
}
static bool alias_duplicate(GPtrArray*a,const char*v){
 char*fold=g_utf8_casefold(v,-1);bool found=false;
 for(guint i=0;i<a->len;i++){char*other=g_utf8_casefold(g_ptr_array_index(a,i),-1);if(!strcmp(other,fold))found=true;g_free(other);}
 g_free(fold);return found;
}
char**cfg_shortcut_aliases(const char*id){
 char*g=shortcut_group(id);if(!g)return NULL;char**raw=g_key_file_get_string_list(key,g,"aliases",NULL,NULL);g_free(g);if(!raw)return NULL;
 GPtrArray*a=g_ptr_array_new_with_free_func(g_free);size_t total=0;
 for(int i=0;raw[i]&&a->len<8;i++){char*v=alias_clean(raw[i]);if(v){size_t n=strlen(v);if(total+n+2<=255&&!alias_duplicate(a,v)){g_ptr_array_add(a,v);total+=n+2;}else g_free(v);}}
 g_strfreev(raw);g_ptr_array_add(a,NULL);return (char**)g_ptr_array_free(a,FALSE);
}
static int alias_store(const char*group,char**v,int count){if(count)g_key_file_set_string_list(key,group,"aliases",(const char*const*)v,count);else g_key_file_remove_key(key,group,"aliases",NULL);return cfg_save();}
static int alias_set(const char*group,const char*value){
 char**parts=g_strsplit_set(value,",;",-1);GPtrArray*a=g_ptr_array_new_with_free_func(g_free);bool valid=true;size_t total=0;
 for(int i=0;parts[i];i++){if(!*g_strstrip(parts[i]))continue;char*v=alias_clean(parts[i]);if(!v){valid=false;break;}if(alias_duplicate(a,v)){g_free(v);continue;}if(a->len>=8||total+strlen(v)+2>255){g_free(v);valid=false;break;}total+=strlen(v)+2;g_ptr_array_add(a,v);}
 int rc=valid?alias_store(group,(char**)a->pdata,a->len):-1;g_ptr_array_free(a,TRUE);g_strfreev(parts);return rc;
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
 char**list=cfg_folder_apps(folder);if(!list)return -1;GPtrArray*a=g_ptr_array_new();
 for(int i=0;list[i];i++)if(strcmp(list[i],id))g_ptr_array_add(a,list[i]);
 g_key_file_set_string_list(key,"folders",folder,(const char*const*)a->pdata,a->len);g_ptr_array_free(a,TRUE);g_strfreev(list);return cfg_save();
}
int cfg_toggle_pin(const char*id){
 if(!cfg_valid_desktop_id(id))return -1;
 char**pins=cfg_pins();GPtrArray*a=g_ptr_array_new_with_free_func(g_free);bool found=false;
 if(pins)for(int i=0;pins[i];i++){if(!strcmp(pins[i],id))found=true;else g_ptr_array_add(a,g_strdup(pins[i]));}
 if(!found)g_ptr_array_add(a,g_strdup(id));g_strfreev(pins);
 g_key_file_set_string_list(key,"taskbar","pins",(const char*const*)a->pdata,a->len);g_key_file_remove_key(key,"start","pins",NULL);g_ptr_array_free(a,TRUE);return cfg_save();
}

int cfg_labels(void){return labels;}
int cfg_motion(void){return motion;}
void cfg_toggle_labels(void){labels=!labels;cfg_save();}
void cfg_toggle_motion(void){motion=!motion;cfg_save();}

int cfg_move_to(int id,int pos){
 if(pos<0||pos>=nm)return -1;int from=-1;for(int i=0;i<nm;i++)if(modules[i]==id)from=i;if(from<0)return -1;
 if(from<pos)memmove(modules+from,modules+from+1,(pos-from)*sizeof modules[0]);
 else if(from>pos)memmove(modules+pos+1,modules+pos,(from-pos)*sizeof modules[0]);
 modules[pos]=id;return cfg_save();
}
uint32_t cfg_theme_swatch(int i,int r){
 if(r<0||r>=7)return 0;const char*n=cfg_theme_at(i);for(int j=0;j<3;j++)if(!strcmp(n,builtin[j]))return palettes[j][r];
 if(!safe_name(n))return palettes[0][r];char*p=g_strdup_printf("%s/%s.ini",theme_dir,n);GKeyFile*k=g_key_file_new();uint32_t c=palettes[0][r];
 if(g_key_file_load_from_file(k,p,G_KEY_FILE_NONE,NULL)){char*v=g_key_file_get_string(k,"colors",color_names[r],NULL);c=parse_color(v,c);g_free(v);}g_key_file_unref(k);g_free(p);return c;
}

int cfg_order_pins(const char*const*ids,int n){
 if(n<0||n>128)return -1;
 char**pins=cfg_pins();GPtrArray*a=g_ptr_array_new_with_free_func(g_free);
 for(int i=0;i<n;i++)if(cfg_valid_desktop_id(ids[i])&&cfg_is_pin(ids[i])&&!g_ptr_array_find_with_equal_func(a,ids[i],g_str_equal,NULL))g_ptr_array_add(a,g_strdup(ids[i]));
 if(pins)for(int i=0;pins[i];i++)if(cfg_valid_desktop_id(pins[i])&&!g_ptr_array_find_with_equal_func(a,pins[i],g_str_equal,NULL))g_ptr_array_add(a,g_strdup(pins[i]));
 g_key_file_set_string_list(key,"taskbar","pins",(const char*const*)a->pdata,a->len);g_key_file_remove_key(key,"start","pins",NULL);g_ptr_array_free(a,TRUE);g_strfreev(pins);return cfg_save();
}
int cfg_tray_rank(const char*id,int hidden){if(!id||!*id||hidden<0||hidden>1||!tray_lists[hidden])return 10000;for(int i=0;tray_lists[hidden][i];i++)if(!strcmp(tray_lists[hidden][i],id))return i;return 10000;}
int cfg_tray_hidden(const char*id){return cfg_tray_rank(id,1)<10000;}
int cfg_tray_forced_visible(const char*id){if(id&&tray_forced)for(int i=0;tray_forced[i];i++)if(!strcmp(tray_forced[i],id))return 1;return 0;}
static bool has_id(const char*const*ids,int n,const char*id){for(int i=0;i<n;i++)if(ids[i]&&!strcmp(ids[i],id))return true;return false;}
int cfg_tray_order(const char*const*ids,int n,int hidden,const char*moved){
 if(!key||!moved||!*moved||hidden<0||hidden>1||n<1||n>32)return -1;
 for(int g=0;g<2;g++){
   GPtrArray*a=g_ptr_array_new_with_free_func(g_free);
   if(g==hidden)for(int i=0;i<n;i++)if(ids[i]&&*ids[i]&&!has_id((const char*const*)a->pdata,a->len,ids[i]))g_ptr_array_add(a,g_strdup(ids[i]));
   if(tray_lists[g])for(int i=0;tray_lists[g][i]&&a->len<128;i++){const char*id=tray_lists[g][i];if(strcmp(id,moved)&&!has_id((const char*const*)a->pdata,a->len,id))g_ptr_array_add(a,g_strdup(id));}
   g_key_file_set_string_list(key,"tray",g?"hidden":"visible",(const char*const*)a->pdata,a->len);
   g_ptr_array_add(a,NULL);g_strfreev(tray_lists[g]);tray_lists[g]=(char**)g_ptr_array_free(a,FALSE);
 }
 GPtrArray*forced=g_ptr_array_new_with_free_func(g_free);
 if(!hidden)g_ptr_array_add(forced,g_strdup(moved));
 if(tray_forced)for(int i=0;tray_forced[i]&&forced->len<128;i++)if(strcmp(tray_forced[i],moved))g_ptr_array_add(forced,g_strdup(tray_forced[i]));
 g_key_file_set_string_list(key,"tray","forced-visible",(const char*const*)forced->pdata,forced->len);
 g_ptr_array_add(forced,NULL);g_strfreev(tray_forced);tray_forced=(char**)g_ptr_array_free(forced,FALSE);
 return cfg_save();
}

void cfg_set_lang(int mode){if(mode>=0&&mode<=2){language=mode;cfg_save();}}

int cfg_zone(int id){
 const char*n=cfg_module_name(id);if(!*n)return 0;
 int def=id==M_WORKSPACES||id==M_SPACER?0:id==M_START||id==M_RUNNER||id==M_TASKS?1:2;
 if(!g_key_file_has_key(key,"zones",n,NULL))return def;int z=g_key_file_get_integer(key,"zones",n,NULL);return z>=0&&z<=2?z:def;
}
int cfg_set_zone(int id,int z){const char*n=cfg_module_name(id);if(!*n||z<0||z>2)return -1;g_key_file_set_integer(key,"zones",n,z);return cfg_save();}
static void save_panel_undo(void){undo_nm=nm;for(int i=0;i<nm;i++){undo_modules[i]=modules[i];undo_zones[i]=cfg_zone(modules[i]);}}
int cfg_panel_undo_available(void){return undo_nm>=0;}
int cfg_panel_undo(void){if(undo_nm<0)return -1;nm=undo_nm;memcpy(modules,undo_modules,nm*sizeof(int));for(int i=0;i<nm;i++)g_key_file_set_integer(key,"zones",cfg_module_name(modules[i]),undo_zones[i]);undo_nm=-1;return cfg_save();}
int cfg_place_widget(int id,int z,int before){
 if(!*cfg_module_name(id)||z<0||z>2||before==id)return -1;
 int source=-1,target=-1;for(int i=0;i<nm;i++){if(modules[i]==id)source=i;if(modules[i]==before&&cfg_zone(before)==z)target=i;}
 if(source<0&&nm>=32)return -1;
 save_panel_undo();
 if(source>=0){memmove(modules+source,modules+source+1,(nm-source-1)*sizeof(int));nm--;if(target>source)target--;}
 if(target<0){target=nm;for(int i=0;i<nm;i++)if(cfg_zone(modules[i])==z)target=i+1;}
 memmove(modules+target+1,modules+target,(nm-target)*sizeof(int));modules[target]=id;nm++;
 g_key_file_set_integer(key,"zones",cfg_module_name(id),z);return cfg_save();
}
int cfg_remove_widget(int id){for(int i=0;i<nm;i++)if(modules[i]==id){save_panel_undo();memmove(modules+i,modules+i+1,(nm-i-1)*sizeof(int));nm--;return cfg_save();}return -1;}
int cfg_widget_width(int id){const char*n=cfg_module_name(id);if(!*n)return 0;int width=g_key_file_get_integer(key,"widget-width",n,NULL);return width>=32&&width<=320?width:0;}
int cfg_set_widget_width(int id,int width){const char*n=cfg_module_name(id);if(!*n)return -1;g_key_file_set_integer(key,"widget-width",n,width<=0?0:CLAMP(width,32,320));return cfg_save();}
void cfg_cycle_widget_width(int id){int v=cfg_widget_width(id);cfg_set_widget_width(id,v>=160?0:v==0?48:v+16);}
int cfg_dock_zone(void){return cfg_zone(M_START);}
int cfg_set_dock_zone(int z){if(z<0||z>2)return -1;g_key_file_set_integer(key,"zones","start",z);g_key_file_set_integer(key,"zones","runner",z);g_key_file_set_integer(key,"zones","tasks",z);return cfg_save();}
void cfg_cycle_dock_zone(void){cfg_set_dock_zone((cfg_dock_zone()+1)%3);}
static int bounded_option(const char*keyname,int def,int max){if(!g_key_file_has_key(key,"panel",keyname,NULL))return def;int v=g_key_file_get_integer(key,"panel",keyname,NULL);return v>=0&&v<=max?v:def;}
int cfg_padding(void){return bounded_option("padding",4,24);}
int cfg_gap(void){return bounded_option("gap",2,12);}

static int lock_bounded(const char*n,int def,int lo,int hi){GError*err=NULL;int v=g_key_file_get_integer(key,"lockscreen",n,&err);if(err){g_error_free(err);return def;}return CLAMP(v,lo,hi);}
int cfg_lock_setting(int i){
 const char*names[]={"clock","date","alignment","background","dim","blur","motion","duration","start-action"};
 if(i==9){char*v=g_key_file_get_string(key,"lockscreen","keyboard_layout",NULL);int n=v&&!strcmp(v,"last");g_free(v);return n;}
 if(i<0||i>8)return 0;const char*n=names[i];
 if(i==2){char*v=g_key_file_get_string(key,"lockscreen",n,NULL);int z=v&&!strcmp(v,"left")?1:v&&!strcmp(v,"right")?2:0;g_free(v);return z;}
 if(i==3){char*v=g_key_file_get_string(key,"lockscreen",n,NULL);int z=v&&!strcmp(v,"solid");g_free(v);return z;}
 if(i==4)return lock_bounded(n,60,58,90);
 if(i==5)return lock_bounded(n,0,0,16);
 if(i==7)return lock_bounded(n,140,120,160);
 GError*err=NULL;int v=g_key_file_get_boolean(key,"lockscreen",n,&err);if(err){g_error_free(err);return i!=8;}return v;
}
int cfg_set_lock_setting(int i,int value){
 if(i==9){g_key_file_set_string(key,"lockscreen","keyboard_layout",value?"last":"english");return cfg_save();}
 const char*names[]={"clock","date","alignment","background","dim","blur","motion","duration"};if(i<0||i>=8)return -1;const char*n=names[i];
 if(i==2){const char*z[]={"center","left","right"};g_key_file_set_string(key,"lockscreen",n,z[CLAMP(value,0,2)]);}
 else if(i==3)g_key_file_set_string(key,"lockscreen",n,value?"solid":"wallpaper");
 else if(i==4)g_key_file_set_integer(key,"lockscreen",n,CLAMP(value,58,90));
 else if(i==5)g_key_file_set_integer(key,"lockscreen",n,CLAMP(value,0,16));
 else if(i==7)g_key_file_set_integer(key,"lockscreen",n,CLAMP(value,120,160));
 else g_key_file_set_boolean(key,"lockscreen",n,value!=0);
 return cfg_save();
}
void cfg_lock_set_action(int on){g_key_file_set_boolean(key,"lockscreen","start-action",on!=0);cfg_save();}
void cfg_lock_cycle(int i){
 const char*names[]={"clock","date","alignment","background","dim","blur","motion","duration","start-action"};if(i<0||i>=8)return;
 int value=cfg_lock_setting(i);const char*n=names[i];
 if(i==2){const char*z[]={"center","left","right"};g_key_file_set_string(key,"lockscreen",n,z[(value+1)%3]);}
 else if(i==3)g_key_file_set_string(key,"lockscreen",n,value?"wallpaper":"solid");
 else if(i==4)g_key_file_set_integer(key,"lockscreen",n,value>=90?58:MIN(90,value+4));
 else if(i==5)g_key_file_set_integer(key,"lockscreen",n,(value+4)%20);
 else if(i==7)g_key_file_set_integer(key,"lockscreen",n,value>=160?120:value+10);
 else g_key_file_set_boolean(key,"lockscreen",n,!value);
 cfg_save();
}
int cfg_runner_position(void){
 char*p=g_key_file_get_string(key,"runner","position",NULL);
 int result=p&&!strcmp(p,"top")?RUNNER_TOP:p&&!strcmp(p,"bottom")?RUNNER_BOTTOM:p&&!strcmp(p,"center")?RUNNER_CENTER:g_key_file_get_boolean(key,"runner","bottom",NULL)?RUNNER_BOTTOM:RUNNER_CENTER;
 g_free(p);return result;
}
int cfg_runner_bottom(void){return cfg_runner_position()==RUNNER_BOTTOM;}
int cfg_set_runner_position(int value){
 static const char*names[]={"center","bottom","top"};if(value<0||value>2)return -1;g_key_file_set_string(key,"runner","position",names[value]);g_key_file_remove_key(key,"runner","bottom",NULL);return cfg_save();
}
void cfg_toggle_runner_position(void){cfg_set_runner_position((cfg_runner_position()+1)%3);}
int cfg_set_padding(int value){g_key_file_set_integer(key,"panel","padding",CLAMP(value,0,24));return cfg_save();}
int cfg_set_gap(int value){g_key_file_set_integer(key,"panel","gap",CLAMP(value,0,12));return cfg_save();}
void cfg_cycle_padding(void){g_key_file_set_integer(key,"panel","padding",(cfg_padding()+2)%26);cfg_save();}
void cfg_cycle_gap(void){g_key_file_set_integer(key,"panel","gap",(cfg_gap()+2)%14);cfg_save();}

int cfg_swap_zones(int from,int to){
 if(from<0||from>2||to<0||to>2||from==to)return -1;
 save_panel_undo();
 for(int i=0;i<nm;i++){int z=cfg_zone(modules[i]);if(z==from||z==to)g_key_file_set_integer(key,"zones",cfg_module_name(modules[i]),z==from?to:from);}
 return cfg_save();
}

static const char*effect_names[]={"Soft","Opaque"};
static const char*opacity_keys[]={"panel","start","runner","settings","tray"};
static int opacity_group(int mode){return mode>=0&&mode<=3?mode:4;}
int cfg_effect_preset(void){
 char*p=g_key_file_get_string(key,"effects","preset",NULL);int n=0;if(p){for(int i=0;i<2;i++)if(!g_ascii_strcasecmp(p,effect_names[i]))n=i;g_free(p);}return n;
}
int cfg_surface_opacity(int mode){
 if(mode==7||mode==9)return 100;
 int preset=cfg_effect_preset(),fallback=preset==1?100:96;
 const char*n=opacity_keys[opacity_group(mode)];
 if(!g_key_file_has_key(key,"effects",n,NULL))return fallback;
 int value=g_key_file_get_integer(key,"effects",n,NULL);return value>=65&&value<=100?value:fallback;
}
int cfg_set_effect_preset(int value){
 if(value<0||value>1)return -1;
 if(value==cfg_effect_preset())return 0;
 g_key_file_set_string(key,"effects","preset",effect_names[value]);
 for(int i=0;i<5;i++)g_key_file_remove_key(key,"effects",opacity_keys[i],NULL);return cfg_save();
}
void cfg_cycle_effect_preset(void){cfg_set_effect_preset((cfg_effect_preset()+1)%2);}
int cfg_set_surface_opacity(int mode,int value,int persist){
 if(mode<0||mode>4)return -1;g_key_file_set_integer(key,"effects",opacity_keys[mode],CLAMP(value,65,100));return persist?cfg_save():0;
}
void cfg_change_opacity(int mode,int delta){cfg_set_surface_opacity(opacity_group(mode),cfg_surface_opacity(mode)+delta,1);}

static char*builtin_wallpaper(const char*file_name){
 char*exe=g_file_read_link("/proc/self/exe",NULL);if(exe){char*dir=g_path_get_dirname(exe),*path=g_build_filename(dir,"assets",file_name,NULL);g_free(exe);g_free(dir);if(g_file_test(path,G_FILE_TEST_IS_REGULAR))return path;g_free(path);}
 const char *const *dirs=g_get_system_data_dirs();char*path=g_build_filename(g_get_user_data_dir(),"sangui","wallpapers",file_name,NULL);if(g_file_test(path,G_FILE_TEST_IS_REGULAR))return path;g_free(path);
 for(int i=0;dirs[i];i++){path=g_build_filename(dirs[i],"sangui","wallpapers",file_name,NULL);if(g_file_test(path,G_FILE_TEST_IS_REGULAR))return path;g_free(path);}return NULL;
}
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
void cfg_next_wallpaper(void){int n=cfg_wallpaper_count();if(n)cfg_set_wallpaper((cfg_wallpaper_index()+1)%n);}
/* Per-output records are bounded by the existing compositor discovery limit.
 * A revision changes only when that output selection changes or Retry is used. */
#define VIDEO_OUTPUTS 16
struct video_cfg {char name[128];char *file,*poster;int enabled,hwdec,phase;uint64_t rev;};
static struct video_cfg video_cfgs[VIDEO_OUTPUTS];
static int video_count,video_selected;
static uint64_t video_serial;
static char video_palette_name[128];
static bool video_name_ok(const char*n){return n&&*n&&*n!='-'&&strlen(n)<128&&g_ascii_strcasecmp(n,"ALL")&&strspn(n,"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._-")==strlen(n);}
static struct video_cfg *video_cfg(const char*name){if(!name)return NULL;for(int i=0;i<video_count;i++)if(!strcmp(name,video_cfgs[i].name))return &video_cfgs[i];return NULL;}
static char *video_group(const char*name){return g_strdup_printf("wallpaper-video %s",name);}
static bool video_local(const char*p,int poster){
 if(!p||!g_path_is_absolute(p)||strlen(p)>4095||!g_utf8_validate(p,-1,NULL))return false;
 struct stat st;if(stat(p,&st)||!S_ISREG(st.st_mode)||access(p,R_OK))return false;
 const char*ext=strrchr(p,'.');if(!ext)return false;
 const char*video_ext[]={".mp4",".mov",".m4v",".mkv",".webm",".avi",".ogv",NULL};
 const char*poster_ext[]={".png",".jpg",".jpeg",".webp",NULL};
 const char**allowed=poster?poster_ext:video_ext;
 for(int i=0;allowed[i];i++)if(!g_ascii_strcasecmp(ext,allowed[i]))return true;
 return false;
}
static void video_read(struct video_cfg*v){
 char*g=video_group(v->name),*f=g_key_file_get_string(key,g,"file",NULL),*p=g_key_file_get_string(key,g,"poster",NULL);
 int en=g_key_file_get_boolean(key,g,"enabled",NULL),hw=g_key_file_get_boolean(key,g,"hwdec",NULL);g_free(g);
 if(!f)f=g_strdup("");if(!p)p=g_strdup("");
 if(!v->rev||v->enabled!=en||v->hwdec!=hw||g_strcmp0(v->file,f)||g_strcmp0(v->poster,p)){
   g_free(v->file);g_free(v->poster);v->file=f;v->poster=p;v->enabled=en;v->hwdec=hw;v->rev=++video_serial;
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
int cfg_wallpaper_managed(void){return g_key_file_get_boolean(key,"wallpaper","managed",NULL);}
void cfg_toggle_wallpaper(void){g_key_file_set_boolean(key,"wallpaper","managed",!cfg_wallpaper_managed());wallpaper_rev++;theme_load();cfg_save();}
unsigned cfg_wallpaper_revision(void){return wallpaper_rev;}
unsigned cfg_palette_revision(void){return palette_rev;}
int cfg_auto_palette(void){return g_key_file_get_boolean(key,"wallpaper","auto_palette",NULL);}
int cfg_set_color_source(int from_wallpaper){g_key_file_set_boolean(key,"wallpaper","auto_palette",from_wallpaper!=0);theme_load();return cfg_save();}
void cfg_toggle_auto_palette(void){cfg_set_color_source(!cfg_auto_palette());}
void cfg_set_palette(const uint32_t*p,int count){if(count==8){for(int i=0;i<7;i++)colors[i]=p[i]&0xffffff;on_accent=p[7]&0xffffff;on_accent_valid=true;}}
void cfg_set_focus_color(uint32_t color){focus_color=color&0xffffff;}
uint32_t cfg_theme_border(void){char*v=g_key_file_get_string(key,"theme_export","active_border",NULL);uint32_t c=parse_color(v,cfg_color(C_FOCUS));g_free(v);return c;}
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
 if(p&&(!g_path_is_absolute(p)||!g_utf8_validate(p,-1,NULL)||strlen(p)>255))g_clear_pointer(&p,g_free);return p;
}
int cfg_set_screenshot_directory(const char*path){
 if(!path||strlen(path)>255||!g_utf8_validate(path,-1,NULL)||strpbrk(path,"\r\n")||(*path&&!g_path_is_absolute(path)))return -1;
 if(*path)g_key_file_set_string(key,"screenshot","directory",path);
 else g_key_file_remove_key(key,"screenshot","directory",NULL);
 return cfg_save();
}

static bool provider_id_ok(const char*id){return id&&*id&&strcmp(id,"chatgpt")&&strlen(id)<=32&&strspn(id,"abcdefghijklmnopqrstuvwxyz0123456789_-")==strlen(id);}
const char*cfg_runner_manifest(void){return runner_manifest?runner_manifest:"";}
int cfg_runner_provider_enabled(const char*id){if(!provider_id_ok(id))return 0;GError*err=NULL;int n=g_key_file_get_boolean(key,"runner-providers",id,&err);if(err){g_error_free(err);return 0;}return n;}
int cfg_set_runner_provider_enabled(const char*id,int enabled){if(!provider_id_ok(id))return -1;g_key_file_set_boolean(key,"runner-providers",id,enabled!=0);return cfg_save();}
