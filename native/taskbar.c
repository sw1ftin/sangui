#include "taskbar.h"
#include "config.h"
#include "ipc.h"
#include "icons.h"
#include <gio/gdesktopappinfo.h>
#include <stdio.h>
#include <string.h>

typedef struct {
 char key[TASKBAR_KEY], id[256], name[256], class_name[128];
 int members[64], n, active, pinned, attention;
 GIcon *icon;
 uint64_t token;
} Task;
static Task *items[TASKBAR_LIMIT];
static int count;
static unsigned revision,view_revision;
static int view_indices[TASKBAR_LIMIT],view_count;
static gboolean view_invalid=TRUE;
static uint64_t token_serial;
static gboolean invalid=TRUE,separate_preview;
static GHashTable *classes;

static const char*settings_id="sangui.settings.desktop",*hub_id="sangui.agent-hub.desktop";
static gboolean internal_settings(const char*id){return id&&!strcmp(id,settings_id);}
static gboolean internal_hub(const char*id){return id&&!strcmp(id,hub_id);}
static gboolean internal_app(const char*id){return internal_settings(id)||internal_hub(id);}
static const char*desktop_id(const char*class_name){
 if(class_name&&(!strcmp(class_name,"sangui.settings")||internal_settings(class_name)))return settings_id;
 if(class_name&&(!strcmp(class_name,"sangui.agent-hub")||internal_hub(class_name)))return hub_id;
 if(!class_name||!*class_name||strlen(class_name)>128||strchr(class_name,'/')||!g_utf8_validate(class_name,-1,NULL))return "";
 if(!classes)classes=g_hash_table_new_full(g_str_hash,g_str_equal,g_free,g_free);
 char*fold=g_utf8_casefold(class_name,-1);
 const char*known=g_hash_table_lookup(classes,fold);
 if(known){g_free(fold);return known;}
 char*id=g_str_has_suffix(class_name,".desktop")?g_strdup(class_name):g_strconcat(class_name,".desktop",NULL);
 GDesktopAppInfo*a=g_desktop_app_info_new(id);g_free(id);id=NULL;
 if(a){id=g_strdup(g_app_info_get_id(G_APP_INFO(a)));g_object_unref(a);}
 if(!id){
   GList*apps=g_app_info_get_all();int matches=0;
   for(GList*l=apps;l;l=l->next){
     GAppInfo*app=l->data;if(!G_IS_DESKTOP_APP_INFO(app))continue;
     const char*aid=g_app_info_get_id(app),*wc=g_desktop_app_info_get_startup_wm_class(G_DESKTOP_APP_INFO(app));
     if(!cfg_valid_desktop_id(aid))continue;
     char*f=g_utf8_casefold(aid,-1);f[strlen(f)-8]=0;
     char*w=wc?g_utf8_casefold(wc,-1):NULL;
     if(!strcmp(f,fold)||(w&&!strcmp(w,fold))){matches++;g_free(id);id=g_strdup(aid);}
     g_free(f);g_free(w);
   }
   g_list_free_full(apps,g_object_unref);if(matches!=1)g_clear_pointer(&id,g_free);
 }
 if(!id||!cfg_valid_desktop_id(id)){g_free(id);id=g_strdup("");}
 g_hash_table_insert(classes,fold,id);return id;
}
static Task* find_in(Task**list,int n,const char*key){
 for(int i=0;i<n;i++)if(list[i]&&!strcmp(list[i]->key,key))return list[i];return NULL;
}
static Task* append(Task**list,int*n,const char*key,const char*id,const char*cl){
 Task*t=find_in(list,*n,key);if(t)return t;if(*n>=TASKBAR_LIMIT)return NULL;
 t=g_new0(Task,1);t->active=-1;t->token=++token_serial;snprintf(t->key,sizeof t->key,"%s",key);snprintf(t->id,sizeof t->id,"%s",id);snprintf(t->class_name,sizeof t->class_name,"%s",cl);
 GDesktopAppInfo*a=*id?g_desktop_app_info_new(id):NULL;
 char*name=cfg_shortcut_field(id,0);snprintf(t->name,sizeof t->name,"%s",name?name:a?g_app_info_get_display_name(G_APP_INFO(a)):internal_settings(id)?"Sangui Settings":internal_hub(id)?"Sangui Agent Hub":*cl?cl:*id?id:"Window");g_free(name);
 t->icon=icon_override(id);
 if(a){GIcon*icon=g_app_info_get_icon(G_APP_INFO(a));if(icon&&!t->icon)t->icon=g_object_ref(icon);g_object_unref(a);}
 list[(*n)++]=t;return t;
}
static void task_free(Task*t){if(t->icon)g_object_unref(t->icon);g_free(t);}
static void refresh(void){
 unsigned rev=ipc_task_revision();if(!invalid&&revision==rev)return;
 invalid=FALSE;revision=rev;view_invalid=TRUE;
 Task*next[TASKBAR_LIMIT]={0};int n=0;
 char**pins=cfg_pins();if(pins)for(int i=0;pins[i]&&n<64;i++){
   if(!cfg_valid_desktop_id(pins[i]))continue;
   GDesktopAppInfo*a=g_desktop_app_info_new(pins[i]);if(!a&&!internal_app(pins[i]))continue;if(a)g_object_unref(a);
   char key[TASKBAR_KEY];snprintf(key,sizeof key,"app:%s",pins[i]);
   Task*t=append(next,&n,key,pins[i],"");if(t)t->pinned=1;
 }
 for(int i=0;i<ipc_task_count();i++){
   const char*id=desktop_id(ipc_task_initial_class(i));if(!*id)id=desktop_id(ipc_task_class(i));
   char key[TASKBAR_KEY];
   if(*id&&!separate_preview)snprintf(key,sizeof key,"app:%s",id);
   else snprintf(key,sizeof key,"window:%s",ipc_task_address(i));
   Task*t=append(next,&n,key,id,ipc_task_class(i));if(!t||t->n>=64)continue;
   if(ipc_task_active(i))t->active=t->n;if(ipc_task_urgent(i))t->attention=1;
   t->members[t->n++]=i;
 }
 Task*ordered[TASKBAR_LIMIT]={0};int k=0;
 for(int i=0;i<count;i++){
   for(int j=0;j<n;j++)if(next[j]&&!strcmp(items[i]->key,next[j]->key)){next[j]->token=items[i]->token;ordered[k++]=next[j];next[j]=NULL;break;}
   task_free(items[i]);
 }
 for(int j=0;j<n;j++)if(next[j])ordered[k++]=next[j];
 /* Preserve in-session placement; pinned slots follow their persisted order. */
 if(pins){
   int slots[TASKBAR_LIMIT],ns=0;Task*sorted[TASKBAR_LIMIT];int nn=0;
   for(int i=0;i<k;i++)if(ordered[i]->pinned)slots[ns++]=i;
   for(int i=0;pins[i];i++)for(int j=0;j<k;j++)if(ordered[j]->pinned&&!strcmp(ordered[j]->id,pins[i])){
     gboolean dup=FALSE;for(int z=0;z<nn;z++)if(sorted[z]==ordered[j])dup=TRUE;
     if(!dup)sorted[nn++]=ordered[j];break;
   }
   if(ns==nn)for(int i=0;i<ns;i++)ordered[slots[i]]=sorted[i];
 }
 g_strfreev(pins);memcpy(items,ordered,sizeof items);count=k;
}
void taskbar_clear(void){for(int i=0;i<count;i++)task_free(items[i]);count=0;memset(items,0,sizeof items);if(classes)g_hash_table_destroy(classes);classes=NULL;invalid=TRUE;view_invalid=TRUE;separate_preview=FALSE;}
void taskbar_invalidate(void){invalid=TRUE;if(classes)g_hash_table_remove_all(classes);}
void taskbar_preview_separate(void){separate_preview=TRUE;invalid=TRUE;}
static int local_count(const Task*t){int n=0;if(t)for(int j=0;j<t->n;j++)if(ipc_task_on_output(t->members[j]))n++;return n;}
static int local_member(const Task*t,int i){
 if(t&&i>=0)for(int j=0;j<t->n;j++)if(ipc_task_on_output(t->members[j])&&i--==0)return t->members[j];
 return -1;
}
static int local_active(const Task*t){
 if(t)for(int j=0;j<t->n;j++)if(ipc_task_active_on_output(t->members[j]))return t->members[j];
 return -1;
}
static void view_refresh(void){
 refresh();unsigned v=ipc_view_revision();if(!view_invalid&&view_revision==v)return;
 view_revision=v;view_invalid=FALSE;view_count=0;
 for(int i=0;i<count;i++)if(items[i]->pinned||local_count(items[i])>0)view_indices[view_count++]=i;
}
static Task*at(int i){view_refresh();return i>=0&&i<view_count?items[view_indices[i]]:NULL;}
int taskbar_count(void){view_refresh();return view_count;}
const char*taskbar_key(int i){Task*t=at(i);return t?t->key:"";}
const char*taskbar_id(int i){Task*t=at(i);return t?t->id:"";}
const char*taskbar_name(int i){Task*t=at(i);return t?t->name:"";}
const char*taskbar_title(int i){Task*t=at(i);int m=local_active(t);if(m<0)m=local_member(t,0);return m>=0?ipc_task_title(m):t?t->name:"";}
const char*taskbar_address(int i,int j){int m=local_member(at(i),j);return m>=0?ipc_task_address(m):"";}
const char*taskbar_member_title(int i,int j){int m=local_member(at(i),j);return m>=0?ipc_task_title(m):"";}
int taskbar_windows(int i){return local_count(at(i));}
int taskbar_active(int i){return local_active(at(i))>=0;}
int taskbar_attention(int i){Task*t=at(i);if(t)for(int j=0;j<t->n;j++)if(ipc_task_on_output(t->members[j])&&ipc_task_urgent(t->members[j]))return 1;return 0;}
int taskbar_pinned(int i){Task*t=at(i);return t&&t->pinned;}
int taskbar_find(const char*key){view_refresh();for(int i=0;i<view_count;i++)if(!strcmp(key,items[view_indices[i]]->key))return i;return -1;}
static int canonical_find(const char*key){refresh();for(int i=0;i<count;i++)if(!strcmp(key,items[i]->key))return i;return -1;}
uint64_t taskbar_token(int i){Task*t=at(i);return t?t->token:0;}
int taskbar_move(const char*source,const char*target){
 if(taskbar_find(source)<0||taskbar_find(target)<0)return -1;
 int from=canonical_find(source),to=canonical_find(target);if(from<0||to<0||from==to)return -1;
 Task*t=items[from];if(from<to)memmove(items+from,items+from+1,(to-from)*sizeof items[0]);else memmove(items+to+1,items+to,(from-to)*sizeof items[0]);items[to]=t;view_invalid=TRUE;
 const char*ids[128];int n=0;for(int i=0;i<count;i++)if(items[i]->pinned)ids[n++]=items[i]->id;
 return n?cfg_order_pins(ids,n):0;
}
int taskbar_launch(const char*id){
 if(!cfg_valid_desktop_id(id))return -1;
 if(internal_app(id)){char*argv[]={"/proc/self/exe",internal_hub(id)?"agent-hub-window":"settings",NULL};return g_spawn_async(NULL,argv,NULL,0,NULL,NULL,NULL,NULL)?0:-1;}
 char*command=cfg_shortcut_field(id,2);
 if(command){char**argv=NULL;int n=0;GError*err=NULL;gboolean ok=g_shell_parse_argv(command,&n,&argv,&err)&&n>0&&g_spawn_async(NULL,argv,NULL,G_SPAWN_SEARCH_PATH,NULL,NULL,NULL,&err);g_strfreev(argv);g_free(command);if(err){fprintf(stderr,"sangui: %s\n",err->message);g_error_free(err);}return ok?0:-1;}
 GDesktopAppInfo*a=g_desktop_app_info_new(id);if(!a)return -1;
 GAppLaunchContext*ctx=g_app_launch_context_new();GError*err=NULL;gboolean ok=g_app_info_launch(G_APP_INFO(a),NULL,ctx,&err);g_object_unref(ctx);g_object_unref(a);
 if(err){fprintf(stderr,"sangui: %s\n",err->message);g_error_free(err);}return ok?0:-1;
}
int taskbar_activate(const char*key){
 Task*t=at(taskbar_find(key));if(!t)return -1;
 int n=local_count(t);if(!n)return taskbar_launch(t->id);
 int selected=local_active(t),member=0;
 if(selected>=0){if(n==1)return 0;for(int j=0;j<n;j++)if(local_member(t,j)==selected){member=(j+1)%n;break;}}
 return ipc_task_focus_address(ipc_task_address(local_member(t,member)));
}
int taskbar_draw_icon(cairo_t*cr,int i,int x,int y,int size){
 Task*t=at(i);if(!t)return 0;int ok=icon_draw(cr,t->icon,x,y,size);
 return ok?ok:icon_class(cr,t->class_name,x,y,size);
}
