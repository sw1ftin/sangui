#define _GNU_SOURCE
#include "app_preferences.h"
#include <errno.h>
#include <dirent.h>
#include <fcntl.h>
#include <gio/gio.h>
#include <gio/gdesktopappinfo.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

extern int32_t sangui_shm_app_pref_id(const uint8_t*,uint64_t);
extern int32_t sangui_shm_app_pref_autostart_plan(const uint8_t*,uint64_t,int32_t,int32_t,int32_t,int32_t,int32_t);
extern int32_t sangui_shm_app_pref_target(int32_t,int32_t,uint8_t*,uint64_t);
extern int32_t sangui_shm_app_pref_default_allowed(int32_t,const uint8_t*,uint64_t,int32_t,int32_t,int32_t,int32_t);
enum {PREF_LIMIT=262144};
typedef struct {char*bytes;size_t len;struct stat st;bool exists;} PrefFile;
static bool id_valid(const char*id){return id&&sangui_shm_app_pref_id((const uint8_t*)id,strlen(id));}
static bool owned_dir(int fd){struct stat s;return !fstat(fd,&s)&&S_ISDIR(s.st_mode)&&s.st_uid==getuid()&&!(s.st_mode&0022);}
static int root_open(void){
 const char*path=g_get_user_config_dir();if(!path||*path!='/'||strlen(path)>=PATH_MAX)return -1;
 int fd=open("/",O_RDONLY|O_DIRECTORY|O_CLOEXEC);if(fd<0)return -1;
 const char*p=path+1;while(*p){
  const char*end=strchr(p,'/');size_t n=end?(size_t)(end-p):strlen(p);
  if(!n||n>NAME_MAX||(n==1&&p[0]=='.')||(n==2&&p[0]=='.'&&p[1]=='.'))goto fail;
  char name[NAME_MAX+1];memcpy(name,p,n);name[n]=0;
  int next=openat(fd,name,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);if(next<0)goto fail;close(fd);fd=next;
  if(!end)return owned_dir(fd)?fd:(close(fd),-1);
  p=end+1;
 }
 fail:close(fd);return -1;
}
static int startup_dir(int root,bool create){
 int fd=openat(root,"autostart",O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
 if(fd<0&&errno==ENOENT&&create){if(mkdirat(root,"autostart",0700)&&errno!=EEXIST)return -1;fd=openat(root,"autostart",O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);}
 if(fd<0)return errno==ENOENT?-2:-1;
 if(!owned_dir(fd)){close(fd);return -1;}return fd;
}
static void file_clear(PrefFile*f){g_free(f->bytes);memset(f,0,sizeof *f);}
static int file_read(int dir,const char*name,PrefFile*f){
 memset(f,0,sizeof *f);int fd=openat(dir,name,O_RDONLY|O_NONBLOCK|O_NOFOLLOW|O_CLOEXEC);
 if(fd<0)return errno==ENOENT?0:-1;
 if(fstat(fd,&f->st)||!S_ISREG(f->st.st_mode)||f->st.st_uid!=getuid()||f->st.st_nlink!=1||(f->st.st_mode&0022)||f->st.st_size<0||f->st.st_size>PREF_LIMIT){close(fd);return -1;}
 f->bytes=g_malloc((size_t)f->st.st_size+1);size_t n=0;
 while(n<(size_t)f->st.st_size){ssize_t got=read(fd,f->bytes+n,(size_t)f->st.st_size-n);if(got<0&&errno==EINTR)continue;if(got<=0){close(fd);file_clear(f);return -1;}n+=(size_t)got;}
 char extra;ssize_t got;do{got=read(fd,&extra,1);}while(got<0&&errno==EINTR);close(fd);
 if(got!=0||memchr(f->bytes,0,n)||!g_utf8_validate(f->bytes,(gssize)n,NULL)){file_clear(f);return -1;}
 f->bytes[n]=0;f->len=n;f->exists=true;return 0;
}
static bool file_same(int dir,const char*name,const PrefFile*old){
 PrefFile now;int rc=file_read(dir,name,&now);bool same=rc==0&&now.exists==old->exists;
 if(same&&now.exists)same=now.st.st_dev==old->st.st_dev&&now.st.st_ino==old->st.st_ino&&now.len==old->len&&!memcmp(now.bytes,old->bytes,now.len);
 file_clear(&now);return same;
}
static int file_replace(int dir,const char*name,const PrefFile*old,const char*data,size_t len){
 if(len>PREF_LIMIT||!data)return -1;
 if(old->exists&&old->len==len&&!memcmp(old->bytes,data,len))return 0;
 char temp[80]={0};int fd=-1,rc=-1;
 for(unsigned i=0;i<32;i++){snprintf(temp,sizeof temp,".sangui-pref-%ld-%u",(long)getpid(),i);fd=openat(dir,temp,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0600);if(fd>=0)break;if(errno!=EEXIST)return -1;}
 if(fd<0)return -1;
 if(old->exists&&fchmod(fd,old->st.st_mode&0777))goto done;
 size_t n=0;while(n<len){ssize_t wr=write(fd,data+n,len-n);if(wr<0&&errno==EINTR)continue;if(wr<=0)goto done;n+=(size_t)wr;}
 if(fsync(fd))goto done;if(close(fd)){fd=-1;goto done;}fd=-1;
 if(!file_same(dir,name,old)||renameat(dir,temp,dir,name))goto done;
 temp[0]=0;rc=fsync(dir)?-1:0;
 done:if(fd>=0)close(fd);if(*temp)unlinkat(dir,temp,0);return rc;
}
static int file_remove(int dir,const char*name,const PrefFile*old){
 if(!old->exists||!file_same(dir,name,old)||unlinkat(dir,name,0))return -1;
 return fsync(dir)?-1:0;
}
static GKeyFile*parse(const PrefFile*f){
 GKeyFile*k=g_key_file_new();if(f->exists&&!g_key_file_load_from_data(k,f->bytes,f->len,G_KEY_FILE_KEEP_COMMENTS|G_KEY_FILE_KEEP_TRANSLATIONS,NULL)){g_key_file_unref(k);return NULL;}return k;
}
static bool contains_desktop(char**list,char**current){
 for(size_t i=0;list&&list[i];i++)for(size_t j=0;current&&current[j];j++)if(!strcmp(list[i],current[j]))return true;return false;
}
static bool startup_active(GKeyFile*k){
 const char*g="Desktop Entry";if(!g_key_file_has_group(k,g)||g_key_file_get_boolean(k,g,"Hidden",NULL))return false;
 char*type=g_key_file_get_string(k,g,"Type",NULL),*exec=g_key_file_get_string(k,g,"Exec",NULL);
 bool valid=type&&!strcmp(type,"Application")&&((exec&&*exec)||g_key_file_get_boolean(k,g,"DBusActivatable",NULL));g_free(type);g_free(exec);if(!valid)return false;
 char**desktops=g_strsplit(g_getenv("XDG_CURRENT_DESKTOP")?g_getenv("XDG_CURRENT_DESKTOP"):"",":",-1);
 char**only=g_key_file_get_string_list(k,g,"OnlyShowIn",NULL,NULL),**not=g_key_file_get_string_list(k,g,"NotShowIn",NULL,NULL);
 bool active=(!only||contains_desktop(only,desktops))&&!contains_desktop(not,desktops);
 g_strfreev(desktops);g_strfreev(only);g_strfreev(not);
 char*tryexec=g_key_file_get_string(k,g,"TryExec",NULL);
 if(tryexec&&*tryexec){char*found=g_path_is_absolute(tryexec)?(access(tryexec,X_OK)==0?g_strdup(tryexec):NULL):g_find_program_in_path(tryexec);active=active&&found!=NULL;g_free(found);}g_free(tryexec);
 return active;
}
static bool system_active(const char*id){
 const char*const*dirs=g_get_system_config_dirs();
 for(size_t i=0;dirs&&dirs[i];i++){
  char*path=g_build_filename(dirs[i],"autostart",id,NULL);
  struct stat st;bool exists=lstat(path,&st)==0;
  if(!exists){g_free(path);continue;}
  GKeyFile*k=g_key_file_new();bool active=S_ISREG(st.st_mode)&&st.st_size>=0&&st.st_size<=PREF_LIMIT&&g_key_file_load_from_file(k,path,G_KEY_FILE_NONE,NULL)&&startup_active(k);
  g_key_file_unref(k);g_free(path);return active;
 }
 return false;
}
static GDesktopAppInfo*installed_app(const char*id){
 if(!id_valid(id))return NULL;GDesktopAppInfo*a=g_desktop_app_info_new(id);
 if(a&&(!g_app_info_should_show(G_APP_INFO(a))||g_desktop_app_info_get_is_hidden(a))){g_object_unref(a);a=NULL;}
 return a;
}
static int user_fact(const PrefFile*f,const char*id){
 if(!f->exists)return 0;GKeyFile*k=parse(f);if(!k)return -1;
 const char*g="Desktop Entry";char*marker=g_key_file_get_string(k,g,"X-Sangui-DesktopId",NULL);
 bool managed=marker&&!strcmp(marker,id)&&g_key_file_get_boolean(k,g,"X-Sangui-Managed",NULL);
 bool hidden=g_key_file_get_boolean(k,g,"Hidden",NULL);
 bool active=startup_active(k);g_free(marker);g_key_file_unref(k);
 return managed?(hidden?2:1):(active?3:4);
}
static int fact_at(int dir,const char*id,PrefFile*f,int32_t out[3]){
 memset(f,0,sizeof *f);if(dir>=0&&file_read(dir,id,f))return -1;
 int user=user_fact(f,id);if(user<0){file_clear(f);return -1;}
 GDesktopAppInfo*a=installed_app(id);out[0]=user;out[1]=system_active(id);out[2]=a!=NULL;if(a)g_object_unref(a);return 0;
}
int app_pref_autostart_fact(const char*id,int32_t out[3]){
 if(!out||!id_valid(id))return -1;int root=root_open();if(root<0)return -1;int dir=startup_dir(root,false);
 if(dir==-1){close(root);return -1;}PrefFile f;int rc=fact_at(dir,id,&f,out);file_clear(&f);if(dir>=0)close(dir);close(root);return rc;
}
static GKeyFile*managed_entry(const char*id,bool hidden){
 const char*g="Desktop Entry";GKeyFile*k=g_key_file_new();
 g_key_file_set_string(k,g,"Type","Application");g_key_file_set_string(k,g,"Name",id);
 g_key_file_set_boolean(k,g,"X-Sangui-Managed",true);g_key_file_set_string(k,g,"X-Sangui-DesktopId",id);
 if(hidden){g_key_file_set_boolean(k,g,"Hidden",true);return k;}
 GDesktopAppInfo*a=installed_app(id);if(!a){g_key_file_unref(k);return NULL;}
 const char*path=g_desktop_app_info_get_filename(a);GKeyFile*source=g_key_file_new();struct stat st;
 bool ok=path&&stat(path,&st)==0&&S_ISREG(st.st_mode)&&st.st_size>=0&&st.st_size<=PREF_LIMIT&&g_key_file_load_from_file(source,path,G_KEY_FILE_NONE,NULL);
 if(ok){
  char*exec=g_key_file_get_string(source,g,"Exec",NULL);
  bool dbus=g_key_file_get_boolean(source,g,"DBusActivatable",NULL);
  ok=exec&&*exec?!strchr(exec,'\r')&&!strchr(exec,'\n'):dbus;
  if(ok){const char*keys[]={"Name","Exec","Icon","Path","TryExec","Terminal","DBusActivatable","OnlyShowIn","NotShowIn"};
   for(size_t i=0;i<G_N_ELEMENTS(keys);i++){char*v=g_key_file_get_value(source,g,keys[i],NULL);if(v){g_key_file_set_value(k,g,keys[i],v);g_free(v);}}
  }g_free(exec);
 }
 g_key_file_unref(source);g_object_unref(a);if(!ok){g_key_file_unref(k);return NULL;}return k;
}
int app_pref_autostart_set(const char*id,bool enabled,bool explicit_action){
 if(!explicit_action||!id_valid(id))return -1;
 int root=root_open();if(root<0)return -1;int dir=startup_dir(root,false),rc=-1;PrefFile f={0};int32_t fact[3];
 if(dir==-1||fact_at(dir,id,&f,fact))goto done;
 int action=sangui_shm_app_pref_autostart_plan((const uint8_t*)id,strlen(id),fact[0],fact[1],fact[2],enabled,explicit_action);
 if(action<0)goto done;if(!action){rc=0;goto done;}
 if(dir<0){dir=startup_dir(root,true);if(dir<0)goto done;}
 if(action==3)rc=file_remove(dir,id,&f);
 else{GKeyFile*k=managed_entry(id,action==2);if(k){gsize n=0;char*data=g_key_file_to_data(k,&n,NULL);rc=file_replace(dir,id,&f,data,n);g_free(data);g_key_file_unref(k);}}
 done:file_clear(&f);if(dir>=0)close(dir);close(root);return rc;
}
static int role_types(int role,char types[8][128]){
 int n=0;for(;n<8;n++){int len=sangui_shm_app_pref_target(role,n,(uint8_t*)types[n],sizeof types[n]);if(len<0)return -1;if(!len)return n;}return -1;
}
static bool associated(const char*id,const char*type){
 GList*apps=g_app_info_get_all_for_type(type);bool found=false;for(GList*l=apps;l;l=l->next){const char*a=g_app_info_get_id(G_APP_INFO(l->data));if(a&&!strcmp(a,id)){found=true;break;}}
 g_list_free_full(apps,g_object_unref);return found;
}
static bool safe_desktop(const char*s){if(!s||!*s||strlen(s)>32)return false;for(;*s;s++)if(!g_ascii_isalnum(*s)&&*s!='-'&&*s!='_')return false;return true;}
static bool specific_clear(int root,const char*id,char types[8][128],int count){
 char**desktops=g_strsplit(g_getenv("XDG_CURRENT_DESKTOP")?g_getenv("XDG_CURRENT_DESKTOP"):"",":",-1);bool clear=true;
 for(size_t i=0;desktops[i]&&clear;i++)if(safe_desktop(desktops[i])){
  char*lower=g_ascii_strdown(desktops[i],-1),*name=g_strdup_printf("%s-mimeapps.list",lower);g_free(lower);
  PrefFile f;int rc=file_read(root,name,&f);g_free(name);if(rc){clear=false;continue;}
  if(f.exists){GKeyFile*k=parse(&f);if(!k)clear=false;else{
   for(int j=0;j<count&&clear;j++){gsize size=0;char**list=g_key_file_get_string_list(k,"Default Applications",types[j],&size,NULL);if(size&&strcmp(list[0],id))clear=false;g_strfreev(list);}
   g_key_file_unref(k);
  }}file_clear(&f);
 }
 g_strfreev(desktops);return clear;
}
static int mime_set(int root,const char*id,char types[8][128],int count){
 if(!specific_clear(root,id,types,count))return -1;
 PrefFile f;if(file_read(root,"mimeapps.list",&f))return -1;GKeyFile*k=parse(&f);int rc=-1;
 if(k){for(int i=0;i<count;i++){
  gsize n=0;char**old=g_key_file_get_string_list(k,"Default Applications",types[i],&n,NULL);
  const char**list=g_new0(const char*,n+2);size_t at=0;list[at++]=id;
  for(size_t j=0;j<n;j++)if(strcmp(old[j],id))list[at++]=old[j];
  g_key_file_set_string_list(k,"Default Applications",types[i],list,at);g_free(list);g_strfreev(old);
 }
 gsize n=0;char*data=g_key_file_to_data(k,&n,NULL);rc=file_replace(root,"mimeapps.list",&f,data,n);g_free(data);g_key_file_unref(k);}
 file_clear(&f);return rc;
}
static bool terminal_app(GDesktopAppInfo*a){
 const char*categories=g_desktop_app_info_get_categories(a);if(!categories)return false;
 char**parts=g_strsplit(categories,";",-1);bool found=false;for(size_t i=0;parts[i];i++)if(!strcmp(parts[i],"TerminalEmulator")){found=true;break;}
 g_strfreev(parts);return found;
}
static bool terminal_supported(void){char*p=g_find_program_in_path("xdg-terminal-exec");bool found=p!=NULL;g_free(p);return found;}
static bool terminal_specific_clear(int root){
 char**desktops=g_strsplit(g_getenv("XDG_CURRENT_DESKTOP")?g_getenv("XDG_CURRENT_DESKTOP"):"",":",-1);bool clear=true;
 for(size_t i=0;desktops[i]&&clear;i++)if(safe_desktop(desktops[i])){
  char*lower=g_ascii_strdown(desktops[i],-1),*name=g_strdup_printf("%s-xdg-terminals.list",lower);g_free(lower);
  PrefFile f;int rc=file_read(root,name,&f);g_free(name);if(rc){clear=false;continue;}
  if(f.exists){char**lines=g_strsplit(f.bytes,"\n",-1);for(size_t j=0;lines[j];j++){char*line=g_strstrip(lines[j]);if(*line&&*line!='#'){clear=false;break;}}g_strfreev(lines);}file_clear(&f);
 }
 g_strfreev(desktops);return clear;
}
static int terminal_set(int root,const char*id){
 if(!terminal_specific_clear(root))return -1;PrefFile f;if(file_read(root,"xdg-terminals.list",&f))return -1;
 char**lines=g_strsplit(f.exists?f.bytes:"","\n",-1);bool first=true;GString*out=g_string_new(NULL);g_string_append_printf(out,"%s\n",id);
 for(size_t i=0;lines[i];i++){
  char*copy=g_strdup(lines[i]),*line=g_strstrip(copy);bool selected=!strcmp(line,id);
  if(*line&&*line!='#'&&first){first=false;if(selected){g_free(copy);g_strfreev(lines);g_string_free(out,true);file_clear(&f);return 0;}}
  if(!selected){g_string_append(out,lines[i]);if(lines[i+1])g_string_append_c(out,'\n');}g_free(copy);
 }
 int rc=file_replace(root,"xdg-terminals.list",&f,out->str,out->len);g_strfreev(lines);g_string_free(out,true);file_clear(&f);return rc;
}
int app_pref_default_set(int role,const char*id,bool explicit_action){
 if(!explicit_action||!id_valid(id))return -1;
 GDesktopAppInfo*a=installed_app(id);if(!a)return -1;char types[8][128];int count=role_types(role,types);
 bool terminal=role==8;bool supported=terminal&&terminal_supported();bool compatible=terminal?terminal_app(a):count>0;
 for(int i=0;i<count&&compatible;i++)compatible=associated(id,types[i]);
 bool allowed=sangui_shm_app_pref_default_allowed(role,(const uint8_t*)id,strlen(id),1,compatible,supported,explicit_action)!=0;
 g_object_unref(a);if(!allowed)return -1;int root=root_open();if(root<0)return -1;
 int rc=terminal?terminal_set(root,id):mime_set(root,id,types,count);close(root);return rc;
}

static void row_free(gpointer data){AppPrefRow*r=data;g_free(r->id);g_free(r->label);g_free(r->detail);g_clear_object(&r->icon);g_free(r);}
static AppPrefRow*row_new(const char*id,const char*label,const char*detail,bool active,bool editable){
 AppPrefRow*r=g_new0(AppPrefRow,1);r->id=g_strdup(id);r->label=g_strdup(label&&*label?label:id);r->detail=g_strdup(detail);r->active=active;r->editable=editable;return r;
}
static gint row_compare(gconstpointer a,gconstpointer b){
 const AppPrefRow*x=*(AppPrefRow*const*)a,*y=*(AppPrefRow*const*)b;int cmp=g_utf8_collate(x->label,y->label);return cmp?cmp:strcmp(x->id,y->id);
}
static void collect_ids(GHashTable*ids,DIR*dir){
 if(!dir)return;struct dirent*entry;while(g_hash_table_size(ids)<4096&&(entry=readdir(dir)))if(id_valid(entry->d_name))g_hash_table_add(ids,g_strdup(entry->d_name));closedir(dir);
}
GPtrArray *app_pref_startup_list(void){
 GPtrArray*rows=g_ptr_array_new_with_free_func(row_free);int root=root_open();if(root<0)return rows;
 GHashTable*ids=g_hash_table_new_full(g_str_hash,g_str_equal,g_free,NULL);
 int dir=startup_dir(root,false);if(dir>=0){int copy=dup(dir);if(copy>=0){DIR*d=fdopendir(copy);if(d)collect_ids(ids,d);else close(copy);}close(dir);}
 close(root);const char*const*dirs=g_get_system_config_dirs();
 for(size_t i=0;dirs&&dirs[i]&&g_hash_table_size(ids)<4096;i++){
  char*path=g_build_filename(dirs[i],"autostart",NULL);int fd=open(path,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);g_free(path);if(fd>=0){DIR*d=fdopendir(fd);if(d)collect_ids(ids,d);else close(fd);}
 }
 GHashTableIter iter;gpointer key;g_hash_table_iter_init(&iter,ids);
 while(g_hash_table_iter_next(&iter,&key,NULL)){
  const char*id=key;int32_t f[3];if(app_pref_autostart_fact(id,f))continue;
  bool active=f[0]==1?f[2]!=0:f[0]==3||(f[0]==0&&f[1]!=0);
  bool remove=f[0]==1&&!f[2];
  bool editable=sangui_shm_app_pref_autostart_plan((const uint8_t*)id,strlen(id),f[0],f[1],f[2],!active&&!remove,1)>0;
  const char*detail=remove?"Unavailable app · remove entry":f[0]==1?"Sangui startup":f[0]==2?"Disabled override":f[0]>=3?"External user entry · read-only":f[1]?"System startup":"System entry · inactive";
  GDesktopAppInfo*a=installed_app(id);const char*label=a?g_app_info_get_display_name(G_APP_INFO(a)):id;
  AppPrefRow*r=row_new(id,label,detail,active,editable);r->remove_only=remove;if(a&&g_app_info_get_icon(G_APP_INFO(a)))r->icon=g_object_ref(g_app_info_get_icon(G_APP_INFO(a)));g_ptr_array_add(rows,r);if(a)g_object_unref(a);
 }
 g_hash_table_unref(ids);g_ptr_array_sort(rows,row_compare);if(rows->len>512)g_ptr_array_set_size(rows,512);return rows;
}
static GHashTable*compatible_ids(char types[8][128],int count){
 GHashTable*ids=g_hash_table_new_full(g_str_hash,g_str_equal,g_free,NULL);
 for(int i=0;i<count;i++){
  GList*apps=g_app_info_get_all_for_type(types[i]);for(GList*l=apps;l;l=l->next){
   const char*id=g_app_info_get_id(G_APP_INFO(l->data));if(!id_valid(id))continue;
   unsigned mask=GPOINTER_TO_UINT(g_hash_table_lookup(ids,id))|(1u<<i);g_hash_table_replace(ids,g_strdup(id),GUINT_TO_POINTER(mask));
  }g_list_free_full(apps,g_object_unref);
 }return ids;
}
static bool query_matches(const char*query,const char*label,const char*id){
 if(!*query)return true;char*a=g_utf8_casefold(label,-1),*b=g_utf8_casefold(id,-1);bool found=strstr(a,query)||strstr(b,query);g_free(a);g_free(b);return found;
}
GPtrArray *app_pref_catalog(int role,const char*query){
 GPtrArray*rows=g_ptr_array_new_with_free_func(row_free);
 if(role< -1||role>8||!query||strlen(query)>256||!g_utf8_validate(query,-1,NULL))return rows;
 if(role==8&&!terminal_supported())return rows;
 char types[8][128];int count=role>=0?role_types(role,types):0;if(role>=0&&role<8&&count<=0)return rows;
 GHashTable*eligible=compatible_ids(types,count),*excluded=g_hash_table_new_full(g_str_hash,g_str_equal,g_free,NULL);
 if(role==-1){GPtrArray*startup=app_pref_startup_list();for(guint i=0;i<startup->len;i++){AppPrefRow*r=g_ptr_array_index(startup,i);if(r->active||!r->editable)g_hash_table_add(excluded,g_strdup(r->id));}g_ptr_array_unref(startup);}
 char*fold=g_utf8_casefold(query,-1);GList*apps=g_app_info_get_all();
 for(GList*l=apps;l;l=l->next){
  GAppInfo*a=G_APP_INFO(l->data);const char*id=g_app_info_get_id(a),*label=g_app_info_get_display_name(a);
  if(!id_valid(id)||!label||!g_utf8_validate(label,-1,NULL)||!G_IS_DESKTOP_APP_INFO(a)||!g_app_info_should_show(a)||g_desktop_app_info_get_is_hidden(G_DESKTOP_APP_INFO(a))||g_hash_table_contains(excluded,id))continue;
  if(role==8&&!terminal_app(G_DESKTOP_APP_INFO(a)))continue;
  if(role>=0&&role<8&&GPOINTER_TO_UINT(g_hash_table_lookup(eligible,id))!=((1u<<count)-1))continue;
  if(!query_matches(fold,label,id))continue;
  AppPrefRow*r=row_new(id,label,id,false,true);if(g_app_info_get_icon(a))r->icon=g_object_ref(g_app_info_get_icon(a));g_ptr_array_add(rows,r);
  if(rows->len>=4096)break;
 }
 g_list_free_full(apps,g_object_unref);g_free(fold);g_hash_table_unref(eligible);g_hash_table_unref(excluded);
 g_ptr_array_sort(rows,row_compare);if(rows->len>512)g_ptr_array_set_size(rows,512);return rows;
}
char *app_pref_current(int role){
 if(role==8){
  if(!terminal_supported())return g_strdup("xdg-terminal-exec unavailable");
  int root=root_open();if(root<0)return g_strdup("Configuration unavailable");
  if(!terminal_specific_clear(root)){close(root);return g_strdup("Desktop-specific preference");}
  PrefFile f;if(file_read(root,"xdg-terminals.list",&f)){close(root);return g_strdup("Configuration unavailable");}close(root);
  char*result=NULL;
  if(f.exists){char**lines=g_strsplit(f.bytes,"\n",-1);for(size_t i=0;lines[i];i++){char*id=g_strstrip(lines[i]);if(!id_valid(id))continue;GDesktopAppInfo*a=installed_app(id);if(a&&terminal_app(a))result=g_strdup(g_app_info_get_display_name(G_APP_INFO(a)));if(a)g_object_unref(a);if(result)break;}g_strfreev(lines);}file_clear(&f);
  return result?result:g_strdup("Selected by xdg-terminal-exec");
 }
 char types[8][128];int count=role_types(role,types);if(count<=0)return g_strdup("Unavailable");
 char*first=NULL,*label=NULL;bool mixed=false,missing=false;
 for(int i=0;i<count;i++){
  GAppInfo*a=g_app_info_get_default_for_type(types[i],false);const char*id=a?g_app_info_get_id(a):NULL;
  if(!id)missing=true;else if(!first){first=g_strdup(id);label=g_strdup(g_app_info_get_display_name(a));}else if(strcmp(first,id))mixed=true;
  if(a)g_object_unref(a);
 }
 g_free(first);if(!label)return g_strdup("Not set");if(mixed||missing){g_free(label);return g_strdup("Different defaults");}return label;
}
