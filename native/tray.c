#define _GNU_SOURCE
#include "tray.h"
#include "service_policy.h"
#include "icons.h"
#include "config.h"
#include <gio/gio.h>
#include <gio/gdesktopappinfo.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#define WATCH "org.kde.StatusNotifierWatcher"
#define WATCH_FDO "org.freedesktop.StatusNotifierWatcher"
#define WATCH_PATH "/StatusNotifierWatcher"
#define ITEM "org.kde.StatusNotifierItem"
#define ITEM_FDO "org.freedesktop.StatusNotifierItem"
static const char*watch_names[]={WATCH,WATCH_FDO};
static const char*item_ifaces[]={ITEM,ITEM_FDO};
static GDBusConnection*bus;
static GDBusNodeInfo*info;
static guint object_id[2],owner_sub,watch_sub,item_sub[2],props_sub;
static int watch_index=-1,own_mask;
static unsigned watch_epoch;
static bool watcher,changed,closing,previewing;
static int count;
static unsigned generation;
static uint64_t item_token,menu_item_token,menu_generation;
static char host_name[2][100];
struct item {char*service,*path,*icon,*status,*menu,*theme_path,*stable,*title,*owner,*alias,*app_name,*icon_file; cairo_surface_t*pix; unsigned serial;uint64_t token;bool item_is_menu,busy,pending;int preview_group,iface,retries;gint64 retry_at;};
static struct item items[32];
#define WATCH_INTERFACE(name) "<interface name='" name "'>"  "<method name='RegisterStatusNotifierItem'><arg type='s' direction='in'/></method>"  "<method name='RegisterStatusNotifierHost'><arg type='s' direction='in'/></method>"  "<property name='RegisteredStatusNotifierItems' type='as' access='read'/>"  "<property name='IsStatusNotifierHostRegistered' type='b' access='read'/>"  "<property name='ProtocolVersion' type='i' access='read'/>"  "<signal name='StatusNotifierItemRegistered'><arg type='s'/></signal>"  "<signal name='StatusNotifierItemUnregistered'><arg type='s'/></signal>"  "<signal name='StatusNotifierHostRegistered'/></interface>"
static const char xml[]="<node>" WATCH_INTERFACE(WATCH) WATCH_INTERFACE(WATCH_FDO) "</node>";
static void release_item(struct item*i){g_free(i->service);g_free(i->path);g_free(i->icon);g_free(i->status);g_free(i->menu);g_free(i->theme_path);g_free(i->stable);g_free(i->title);g_free(i->owner);g_free(i->alias);g_free(i->app_name);g_free(i->icon_file);if(i->pix)cairo_surface_destroy(i->pix);memset(i,0,sizeof *i);}
static int find(const char*s,const char*p){for(int i=0;i<count;i++)if(!strcmp(items[i].service,s)&&!strcmp(items[i].path,p))return i;return -1;}
static char*identifier(const struct item*i){return g_strconcat(i->service,i->path,NULL);}
static GVariant*registered_for(int fdo){GVariantBuilder b;g_variant_builder_init(&b,G_VARIANT_TYPE("as"));for(int i=0;i<count;i++){char*s=fdo&&!strcmp(items[i].path,"/StatusNotifierItem")?g_strdup(items[i].service):identifier(&items[i]);g_variant_builder_add(&b,"s",s);g_free(s);}return g_variant_builder_end(&b);}
static GVariant*registered(void){return registered_for(0);}
static void prop_signal(void){if(!watcher||!bus)return;for(int i=0;i<2;i++)if(own_mask&(1<<i)){GVariantBuilder b;g_variant_builder_init(&b,G_VARIANT_TYPE("a{sv}"));g_variant_builder_add(&b,"{sv}","RegisteredStatusNotifierItems",registered_for(i));g_variant_builder_add(&b,"{sv}","IsStatusNotifierHostRegistered",g_variant_new_boolean(TRUE));g_dbus_connection_emit_signal(bus,NULL,WATCH_PATH,"org.freedesktop.DBus.Properties","PropertiesChanged",g_variant_new("(sa{sv}as)",watch_names[i],&b,NULL),NULL);}}
static void item_signal(const char*name,const char*id){if(watcher&&bus)for(int i=0;i<2;i++)if(own_mask&(1<<i)){char*value=i==1&&g_str_has_suffix(id,"/StatusNotifierItem")?g_strndup(id,strlen(id)-strlen("/StatusNotifierItem")):g_strdup(id);g_dbus_connection_emit_signal(bus,NULL,WATCH_PATH,watch_names[i],name,g_variant_new("(s)",value),NULL);g_free(value);}}
static void host_signal(void){if(watcher&&bus)for(int i=0;i<2;i++)if(own_mask&(1<<i))g_dbus_connection_emit_signal(bus,NULL,WATCH_PATH,watch_names[i],"StatusNotifierHostRegistered",NULL,NULL);}
static void remove_at(int n){if(items[n].token==menu_item_token)tray_menu_close();char*id=identifier(&items[n]);release_item(&items[n]);memmove(items+n,items+n+1,(count-n-1)*sizeof items[0]);count--;memset(&items[count],0,sizeof items[0]);changed=true;item_signal("StatusNotifierItemUnregistered",id);g_free(id);prop_signal();}
static cairo_surface_t*pixmap(GVariant*v){
 if(!v||!g_variant_is_of_type(v,G_VARIANT_TYPE("a(iiay)")))return NULL;
 GVariantIter it;g_variant_iter_init(&it,v);GVariant*bytes=NULL;gint32 w,h;int best=100000;cairo_surface_t*out=NULL;
 while(g_variant_iter_next(&it,"(ii@ay)",&w,&h,&bytes)){
    gsize n=0;const guint8*p=g_variant_get_fixed_array(bytes,&n,1);
    int score=sangui_shm_service_tray_score(w,h,n);
    if(score>=0&&score<best){
      cairo_surface_t*s=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,w,h);
      if(cairo_surface_status(s)==CAIRO_STATUS_SUCCESS){uint8_t*d=cairo_image_surface_get_data(s);int stride=cairo_image_surface_get_stride(s);
        if(stride>0&&stride%4==0&&sangui_shm_service_tray_pixels(p,n,w,h,(uint64_t)stride/4,(uint32_t*)d,(uint64_t)stride*h/4)){
          cairo_surface_mark_dirty(s);if(out)cairo_surface_destroy(out);out=s;best=score;
        }else cairo_surface_destroy(s);
      }else cairo_surface_destroy(s);
    }g_variant_unref(bytes);
 }return out;
}
static char*name_owner(const char*name){
 if(!bus||!name||!*name)return NULL;
 GVariant*r=g_dbus_connection_call_sync(bus,"org.freedesktop.DBus","/org/freedesktop/DBus","org.freedesktop.DBus","GetNameOwner",g_variant_new("(s)",name),G_VARIANT_TYPE("(s)"),G_DBUS_CALL_FLAGS_NONE,350,NULL,NULL);
 if(!r)return NULL;const char*owner;g_variant_get(r,"(&s)",&owner);char*out=g_strdup(owner);g_variant_unref(r);return out;
}
static bool generic_id(const char*s){return !s||sangui_shm_service_tray_generic((const uint8_t*)s,strlen(s));}
static char*human_label(const char*s){
 if(!s||!g_utf8_validate(s,-1,NULL))return NULL;GString*out=g_string_new(NULL);
 for(const char*p=s;*p&&out->len<92;p=g_utf8_next_char(p)){
   gunichar c=g_utf8_get_char(p);if(g_unichar_iscntrl(c)||c==0x202e||c==0x202d)continue;if(c=='<'||c=='>'){g_string_free(out,TRUE);return NULL;}g_string_append_unichar(out,c);
 }
 char*label=g_strstrip(g_string_free(out,FALSE));if(generic_id(label)){g_free(label);return NULL;}return label;
}
static char*process_label(const char*owner){
 if(!bus||!owner)return NULL;
 GVariant*r=g_dbus_connection_call_sync(bus,"org.freedesktop.DBus","/org/freedesktop/DBus","org.freedesktop.DBus","GetConnectionUnixProcessID",g_variant_new("(s)",owner),G_VARIANT_TYPE("(u)"),G_DBUS_CALL_FLAGS_NONE,350,NULL,NULL);
 if(!r)return NULL;guint32 pid=0;g_variant_get(r,"(u)",&pid);g_variant_unref(r);if(!pid)return NULL;
 char path[80],comm[80]={0};snprintf(path,sizeof path,"/proc/%u/comm",pid);FILE*f=fopen(path,"r");if(!f)return NULL;if(!fgets(comm,sizeof comm,f)){fclose(f);return NULL;}fclose(f);g_strchomp(comm);char*label=human_label(comm);
 if(label){char*lower=g_ascii_strdown(label,-1),*id=g_strconcat(lower,".desktop",NULL);GDesktopAppInfo*a=g_desktop_app_info_new(id);if(a){char*name=human_label(g_app_info_get_display_name(G_APP_INFO(a)));if(name){g_free(label);label=name;}g_object_unref(a);}g_free(id);g_free(lower);}
 return label;
}
static char*item_alias(struct item*i){
 if(!bus||!i->owner||i->service[0]!=':')return NULL;GVariant*r=g_dbus_connection_call_sync(bus,"org.freedesktop.DBus","/org/freedesktop/DBus","org.freedesktop.DBus","ListNames",NULL,G_VARIANT_TYPE("(as)"),G_DBUS_CALL_FLAGS_NONE,350,NULL,NULL);
 if(!r)return NULL;GVariant*names=g_variant_get_child_value(r,0);GVariantIter it;const char*name;char*alias=NULL;int checked=0,matches=0;
 g_variant_iter_init(&it,names);
 while(checked<16&&g_variant_iter_next(&it,"&s",&name))if(g_str_has_prefix(name,"org.freedesktop.StatusNotifierItem-")||g_str_has_prefix(name,"org.kde.StatusNotifierItem-")){
   checked++;char*owner=name_owner(name);if(owner&&!strcmp(owner,i->owner)){matches++;if(matches==1)alias=g_strdup(name);else {g_clear_pointer(&alias,g_free);g_free(owner);break;}}g_free(owner);
 }
 g_variant_unref(names);g_variant_unref(r);return alias;
}
static const char*item_destination(struct item*i){return i->alias?i->alias:i->service;}
static const char*item_action_destination(const struct item*i){return i->owner&&g_dbus_is_unique_name(i->owner)?i->owner:NULL;}
static char*resolve_item_icon(const char*name,const char*theme){
 if(!name||!*name)return NULL;
 if(g_path_is_absolute(name))return g_file_test(name,G_FILE_TEST_IS_REGULAR)?g_strdup(name):NULL;
 if(!theme||!g_path_is_absolute(theme)||strchr(name,'/')||strstr(name,".."))return NULL;
 const char*dirs[]={"","hicolor/22x22/apps","hicolor/24x24/apps","hicolor/32x32/apps","hicolor/48x48/apps","hicolor/scalable/apps","22x22/apps","24x24/apps","32x32/apps","48x48/apps","scalable/apps"};
 const char*ext[]={"",".png",".svg",".xpm"};
 for(unsigned i=0;i<sizeof dirs/sizeof dirs[0];i++)for(unsigned j=0;j<sizeof ext/sizeof ext[0];j++){
   char*file=g_strconcat(name,ext[j],NULL),*path=g_build_filename(theme,dirs[i],file,NULL);g_free(file);if(g_file_test(path,G_FILE_TEST_IS_REGULAR))return path;g_free(path);
 }
 return NULL;
}
static void apply_properties(struct item*i,GVariant*dict){
 const char*name=NULL,*status=NULL,*stable=NULL,*title=NULL;
 g_variant_lookup(dict,"IconName","&s",&name);g_variant_lookup(dict,"Status","&s",&status);
 g_variant_lookup(dict,"Id","&s",&stable);g_variant_lookup(dict,"Title","&s",&title);
 char*human=NULL;GVariant*tooltip=g_variant_lookup_value(dict,"ToolTip",G_VARIANT_TYPE("(sa(iiay)ss)"));
 if(tooltip){const char*icon,*label,*description;GVariant*pix;g_variant_get(tooltip,"(&s@a(iiay)&s&s)",&icon,&pix,&label,&description);human=human_label(label);if(!human)human=human_label(description);g_variant_unref(pix);g_variant_unref(tooltip);}
 if(!human)human=human_label(title);if(!human&&i->app_name)human=g_strdup(i->app_name);if(!human)human=human_label(stable);
 if(!human&&!generic_id(i->service))human=human_label(i->service);
 g_free(i->title);i->title=human?human:g_strdup("Application");
 g_free(i->stable);i->stable=NULL;
 if(stable&&*stable&&strlen(stable)<192&&!generic_id(stable))i->stable=g_strdup(stable);
 else if(i->app_name){char*fold=g_utf8_casefold(i->app_name,-1);i->stable=g_strdup_printf("app:%s",fold);g_free(fold);}
 else if(human&&!generic_id(human)){char*fold=g_utf8_casefold(human,-1);i->stable=g_strdup_printf("app:%s",fold);g_free(fold);}
 else if(!generic_id(i->service))i->stable=g_strdup(i->service);
 const char*menu=NULL,*tp=NULL;g_variant_lookup(dict,"Menu","&o",&menu);g_variant_lookup(dict,"IconThemePath","&s",&tp);
 if(i->token==menu_item_token&&g_strcmp0(i->menu,menu))tray_menu_close();g_free(i->menu);g_free(i->theme_path);i->menu=g_strdup(menu);i->theme_path=g_strdup(tp);
 gboolean is_menu=FALSE;g_variant_lookup(dict,"ItemIsMenu","b",&is_menu);i->item_is_menu=is_menu;
 g_free(i->icon);g_free(i->status);i->icon=g_strdup(name?name:"");i->status=g_strdup(status?status:"Active");
 GVariant*p=g_variant_lookup_value(dict,"IconPixmap",G_VARIANT_TYPE("a(iiay)"));
 if(!strcmp(i->status,"NeedsAttention")){const char*attention=NULL;g_variant_lookup(dict,"AttentionIconName","&s",&attention);if(attention&&*attention){g_free(i->icon);i->icon=g_strdup(attention);}
   GVariant*a=g_variant_lookup_value(dict,"AttentionIconPixmap",G_VARIANT_TYPE("a(iiay)"));if(a&&g_variant_n_children(a)){if(p)g_variant_unref(p);p=a;}else if(a)g_variant_unref(a);}
 if(i->pix)cairo_surface_destroy(i->pix);i->pix=pixmap(p);if(p)g_variant_unref(p);
 if(i->icon_file)icons_invalidate_file(i->icon_file);g_free(i->icon_file);i->icon_file=resolve_item_icon(i->icon,i->theme_path);
}
struct refresh {char*s,*p;unsigned serial;int iface;};
static void request_properties(int n,int iface);
static void received(GObject*object,GAsyncResult*res,gpointer data){
 struct refresh*r=data;GVariant*reply=g_dbus_connection_call_finish(G_DBUS_CONNECTION(object),res,NULL);
 int idx=find(r->s,r->p);
 if(!closing&&idx>=0&&items[idx].serial==r->serial){
   struct item*i=&items[idx];GVariant*dict=reply?g_variant_get_child_value(reply,0):NULL;bool ok=dict&&g_variant_n_children(dict)>0;
   i->busy=false;
   if(ok){i->iface=r->iface;i->retries=0;i->retry_at=0;apply_properties(i,dict);changed=true;}
   else if(r->iface==0){request_properties(idx,1);}
   else {
     if(!i->alias){i->alias=item_alias(i);if(i->alias)request_properties(idx,0);}
     if(!i->busy){int delay=sangui_shm_service_tray_retry(i->retries);if(delay>=0){i->retry_at=g_get_monotonic_time()+delay*1000;i->retries++;}}
   }
   if(dict)g_variant_unref(dict);
   if(ok&&i->pending){i->pending=false;request_properties(idx,i->iface);}
 }
 if(reply)g_variant_unref(reply);g_free(r->s);g_free(r->p);g_free(r);
}
static void request_properties(int n,int iface){
 if(!bus||n<0||n>=count)return;struct item*i=&items[n];if(i->busy){i->pending=true;return;}i->busy=true;i->retry_at=0;
 struct refresh*r=g_new0(struct refresh,1);r->s=g_strdup(i->service);r->p=g_strdup(i->path);r->serial=i->serial=++generation;r->iface=iface;
 g_dbus_connection_call(bus,item_destination(i),i->path,"org.freedesktop.DBus.Properties","GetAll",g_variant_new("(s)",item_ifaces[iface]),G_VARIANT_TYPE("(a{sv})"),G_DBUS_CALL_FLAGS_NONE,900,NULL,received,r);
}
static void refresh(int n){if(n<0||n>=count)return;struct item*i=&items[n];i->retries=0;request_properties(n,i->iface);}
static bool split_registration(const char*sender,const char*value,char**service,char**path){
 *service=*path=NULL;if(!value)return false;int32_t span[2];
 int kind=sangui_shm_service_tray_registration((const uint8_t*)value,strlen(value),span,2);
 if(kind==2){*service=g_strdup(sender);*path=g_strdup(value);}
 else if(kind==1){*service=g_strndup(value,span[0]);*path=g_strdup(span[1]>=0?value+span[1]:"/StatusNotifierItem");}
 else return false;
 if(!*service||!g_dbus_is_name(*service)||!g_variant_is_object_path(*path)){g_clear_pointer(service,g_free);g_clear_pointer(path,g_free);return false;}return true;
}
static bool registration_owned(const char*sender,const char*service){
 if(!sender||!service)return false;if(!strcmp(sender,service))return true;if(service[0]==':')return false;
 char*owner=name_owner(service);bool ok=owner&&!strcmp(owner,sender);g_free(owner);return ok;
}
static void add(const char*sender,const char*value){
 if(count>=32)return;char*s=NULL,*p=NULL;if(!split_registration(sender,value,&s,&p))return;
 int old=find(s,p);if(old>=0){refresh(old);g_free(s);g_free(p);return;}
 char*owner=sender?g_strdup(sender):name_owner(s);if(bus&&!owner){g_free(s);g_free(p);return;}
 // Multiple aliases for the same object should never create two icons.
 for(int i=0;owner&&i<count;i++)if(items[i].owner&&!strcmp(items[i].owner,owner)&&!strcmp(items[i].path,p)&&(s[0]==':'||(items[i].service[0]==':'&&(!items[i].alias||!strcmp(items[i].alias,s))))){
   if(s[0]!=':'&&items[i].service[0]==':'&&!items[i].alias)items[i].alias=g_strdup(s);
   refresh(i);g_free(owner);g_free(s);g_free(p);return;
 }
 items[count]=(struct item){.service=s,.path=p,.owner=owner,.app_name=process_label(owner),.status=g_strdup("Active"),.token=++item_token};int n=count++;refresh(n);char*id=identifier(&items[n]);item_signal("StatusNotifierItemRegistered",id);g_free(id);prop_signal();changed=true;
}
static GVariant*property(GDBusConnection*c,const char*sender,const char*obj,const char*iface,const char*name,GError**err,gpointer d){
 (void)c;(void)sender;(void)obj;(void)iface;(void)err;(void)d;
 if(!strcmp(name,"RegisteredStatusNotifierItems"))return registered_for(!strcmp(iface,WATCH_FDO));
 if(!strcmp(name,"IsStatusNotifierHostRegistered"))return g_variant_new_boolean(TRUE);
 if(!strcmp(name,"ProtocolVersion"))return g_variant_new_int32(0);return NULL;
}
static void method(GDBusConnection*c,const char*sender,const char*obj,const char*iface,const char*name,GVariant*p,GDBusMethodInvocation*inv,gpointer d){
 (void)c;(void)obj;(void)iface;(void)d;const char*v;g_variant_get(p,"(&s)",&v);
 if(!strcmp(name,"RegisterStatusNotifierItem")){
   char*service=NULL,*path=NULL;
   if(!split_registration(sender,v,&service,&path)||!registration_owned(sender,service)){
     g_free(service);g_free(path);g_dbus_method_invocation_return_dbus_error(inv,"org.freedesktop.DBus.Error.InvalidArgs","StatusNotifierItem registration must identify the caller");return;
   }
   add(sender,v);g_free(service);g_free(path);
 }else if(!strcmp(name,"RegisterStatusNotifierHost"))host_signal();
 g_dbus_method_invocation_return_value(inv,NULL);
}
static const GDBusInterfaceVTable vtable={.method_call=method,.get_property=property};
static void sync_items(GObject*object,GAsyncResult*result,gpointer data){
 unsigned epoch=GPOINTER_TO_UINT(data);GVariant*r=g_dbus_connection_call_finish(G_DBUS_CONNECTION(object),result,NULL);if(!r)return;
 if(!watcher&&!closing&&epoch==watch_epoch){GVariant*v=NULL;g_variant_get(r,"(@v)",&v);GVariant*a=g_variant_get_variant(v);
 if(g_variant_is_of_type(a,G_VARIANT_TYPE("as"))){GVariantIter it;const char*s;g_variant_iter_init(&it,a);while(g_variant_iter_next(&it,"&s",&s))add(NULL,s);}
 g_variant_unref(a);g_variant_unref(v);}g_variant_unref(r);
}
static void watch_signal(GDBusConnection*c,const char*sender,const char*path,const char*iface,const char*signal,GVariant*p,gpointer d){
 (void)c;(void)sender;(void)path;(void)iface;(void)d;if(watcher||closing)return;
 const char*v=NULL;
 if(!strcmp(signal,"StatusNotifierItemRegistered")){g_variant_get(p,"(&s)",&v);add(NULL,v);}
 else if(!strcmp(signal,"StatusNotifierItemUnregistered")){g_variant_get(p,"(&s)",&v);char*s=NULL,*path2=NULL;if(split_registration(NULL,v,&s,&path2)){
   int i=find(s,path2);if(i<0){char*owner=name_owner(s);for(int j=0;owner&&j<count;j++)if(items[j].owner&&!strcmp(items[j].owner,owner)&&!strcmp(items[j].path,path2)){i=j;break;}g_free(owner);}
   if(i>=0)remove_at(i);g_free(s);g_free(path2);
 }}
}
static bool request_name(const char*name){
 GVariant*r=g_dbus_connection_call_sync(bus,"org.freedesktop.DBus","/org/freedesktop/DBus","org.freedesktop.DBus","RequestName",g_variant_new("(su)",name,4u),G_VARIANT_TYPE("(u)"),G_DBUS_CALL_FLAGS_NONE,500,NULL,NULL);
 guint32 code=0;if(r){g_variant_get(r,"(u)",&code);g_variant_unref(r);}return code==1||code==4;
}
static void release_name(const char*name){GVariant*r=g_dbus_connection_call_sync(bus,"org.freedesktop.DBus","/org/freedesktop/DBus","org.freedesktop.DBus","ReleaseName",g_variant_new("(s)",name),NULL,G_DBUS_CALL_FLAGS_NONE,500,NULL,NULL);if(r)g_variant_unref(r);}
static void connect_watcher(void){
 if(!bus||closing)return;watch_epoch++;
 if(watch_sub){g_dbus_connection_signal_unsubscribe(bus,watch_sub);watch_sub=0;}
 const char*self=g_dbus_connection_get_unique_name(bus);
 int external=-1;for(int j=0;j<2;j++){char*owner=name_owner(watch_names[j]);if(owner&&strcmp(owner,self)&&external<0)external=j;g_free(owner);}
 // Publish both interfaces before claiming either watcher name.
 if(external<0||own_mask){
   for(int j=0;j<2;j++)if(!object_id[j])object_id[j]=g_dbus_connection_register_object(bus,WATCH_PATH,info->interfaces[j],&vtable,NULL,NULL,NULL);
   for(int j=0;j<2;j++)if(object_id[j]&&request_name(watch_names[j]))own_mask|=1<<j;
   if(own_mask){watcher=true;watch_index=(own_mask&1)?0:1;prop_signal();host_signal();return;}
 }
 watcher=false;watch_index=external>=0?external:0;
 watch_sub=g_dbus_connection_signal_subscribe(bus,watch_names[watch_index],watch_names[watch_index],NULL,WATCH_PATH,NULL,G_DBUS_SIGNAL_FLAGS_NONE,watch_signal,NULL,NULL);
 g_dbus_connection_call(bus,watch_names[watch_index],WATCH_PATH,watch_names[watch_index],"RegisterStatusNotifierHost",g_variant_new("(s)",host_name[watch_index]),NULL,G_DBUS_CALL_FLAGS_NONE,1000,NULL,NULL,NULL);
 g_dbus_connection_call(bus,watch_names[watch_index],WATCH_PATH,"org.freedesktop.DBus.Properties","Get",g_variant_new("(ss)",watch_names[watch_index],"RegisteredStatusNotifierItems"),G_VARIANT_TYPE("(v)"),G_DBUS_CALL_FLAGS_NONE,1000,NULL,sync_items,GUINT_TO_POINTER(watch_epoch));
}
static bool item_sender(struct item*i,const char*sender,const char*path){return sender&&path&&i->owner&&!strcmp(i->owner,sender)&&!strcmp(i->path,path);}
static void item_changed(GDBusConnection*c,const char*sender,const char*path,const char*iface,const char*sig,GVariant*p,gpointer d){
 (void)c;(void)iface;(void)sig;(void)p;(void)d;
 for(int i=0;i<count;i++)if(item_sender(&items[i],sender,path))refresh(i);
}
static void owner_changed(GDBusConnection*c,const char*sender,const char*path,const char*iface,const char*sig,GVariant*p,gpointer d){
 (void)c;(void)sender;(void)path;(void)iface;(void)sig;(void)d;const char*name,*old,*now;g_variant_get(p,"(&s&s&s)",&name,&old,&now);
 if(*old&&strcmp(old,now)){
   for(int i=count-1;i>=0;i--)if(!strcmp(items[i].service,name)||(items[i].owner&&!strcmp(items[i].owner,name)))remove_at(i);
   for(int j=0;j<2;j++)if(!strcmp(name,watch_names[j])){
     const char*self=g_dbus_connection_get_unique_name(bus);if(!strcmp(old,self))own_mask&=~(1<<j);
     if(!own_mask&&(watcher||j==watch_index)){watcher=false;while(count)remove_at(count-1);connect_watcher();}
     else if(own_mask)watch_index=(own_mask&1)?0:1;
   }
 }
}
int tray_open(void){
 if(bus)return 0;closing=false;bus=g_bus_get_sync(G_BUS_TYPE_SESSION,NULL,NULL);if(!bus)return -1;
 info=g_dbus_node_info_new_for_xml(xml,NULL);if(!info){tray_close();return -1;}
 snprintf(host_name[0],sizeof host_name[0],"org.kde.StatusNotifierHost-%ld",(long)getpid());
 snprintf(host_name[1],sizeof host_name[1],"org.freedesktop.StatusNotifierHost-%ld",(long)getpid());
 for(int i=0;i<2;i++)request_name(host_name[i]);
 owner_sub=g_dbus_connection_signal_subscribe(bus,"org.freedesktop.DBus","org.freedesktop.DBus","NameOwnerChanged","/org/freedesktop/DBus",NULL,G_DBUS_SIGNAL_FLAGS_NONE,owner_changed,NULL,NULL);
 for(int i=0;i<2;i++)item_sub[i]=g_dbus_connection_signal_subscribe(bus,NULL,item_ifaces[i],NULL,NULL,NULL,G_DBUS_SIGNAL_FLAGS_NONE,item_changed,NULL,NULL);
 props_sub=g_dbus_connection_signal_subscribe(bus,NULL,"org.freedesktop.DBus.Properties","PropertiesChanged",NULL,NULL,G_DBUS_SIGNAL_FLAGS_NONE,item_changed,NULL,NULL);
 connect_watcher();return 0;
}
int tray_events(void){
 if(bus){for(int i=0;i<32&&g_main_context_pending(NULL);i++)g_main_context_iteration(NULL,FALSE);gint64 now=g_get_monotonic_time();
   for(int i=0;i<count;i++)if(items[i].retry_at&&items[i].retry_at<=now)request_properties(i,0);
 }bool r=changed;changed=false;return r;
}
int tray_active(void){return bus!=NULL;}
int tray_timeout(int timeout){if(!bus)return timeout;gint64 now=g_get_monotonic_time();for(int i=0;i<count;i++)if(items[i].retry_at){int delay=(int)MAX(0,(items[i].retry_at-now+999)/1000);if(timeout<0||delay<timeout)timeout=delay;}return timeout;}
static int item_hidden(struct item*i){
 if(previewing)return i->preview_group;
 return sangui_shm_service_tray_hidden(cfg_tray_forced_visible(i->stable),cfg_tray_hidden(i->stable),i->status&&!strcmp(i->status,"Passive"));
}
static int group_indices(int hidden,int out[32]){
 int32_t groups[32],ranks[32];for(int i=0;i<count;i++){groups[i]=item_hidden(&items[i]);ranks[i]=cfg_tray_rank(items[i].stable,hidden);}
 int n=sangui_shm_service_tray_order(groups,count,ranks,count,hidden,out,32);return n<0?0:n;
}
static int group_index(int hidden,int n){int ids[32],count=group_indices(hidden,ids);return n>=0&&n<count?ids[n]:-1;}
int tray_group_count(int hidden){int ids[32];return group_indices(hidden,ids);}
int tray_count(void){return tray_group_count(0);}
uint64_t tray_token(int hidden,int index){int i=group_index(hidden,index);return i>=0?items[i].token:0;}
int tray_token_index(int hidden,uint64_t token){int ids[32],n=group_indices(hidden,ids);for(int i=0;i<n;i++)if(token&&items[ids[i]].token==token)return i;return -1;}
const char*tray_group_name(int hidden,int index){int i=group_index(hidden,index);return i>=0&&items[i].title?items[i].title:"Application";}
int tray_move(int from_hidden,int from,int to_hidden,int to){
 int source=group_index(from_hidden,from);if(source<0||!items[source].stable)return -1;
 int ids[32],n=group_indices(to_hidden,ids);const char*order[32];int used=0;const char*moved=items[source].stable;
 int32_t eligible[32],positions[32];
 for(int i=0;i<n;i++)eligible[i]=items[ids[i]].stable&&strcmp(items[ids[i]].stable,moved);
 used=sangui_shm_service_tray_move(ids,n,eligible,n,source,to,positions,32);if(used<0)return -1;
 for(int i=0;i<used;i++)order[i]=items[positions[i]].stable;
 int r=cfg_tray_order(order,used,to_hidden,moved);if(!r)changed=true;return r;
}
void tray_draw_group(cairo_t*cr,int hidden,int n,int x,int y,int size){
 int idx=group_index(hidden,n);if(idx<0)return;struct item*i=&items[idx];bool ok=false;
 if(i->icon&&*i->icon){
    GIcon*icon=NULL;
    if(i->icon_file){GFile*f=g_file_new_for_path(i->icon_file);icon=g_file_icon_new(f);g_object_unref(f);}
    if(!icon)icon=g_themed_icon_new(i->icon);ok=icon_draw(cr,icon,x,y,size);g_object_unref(icon);
 }
 if(!ok&&i->pix){int w=cairo_image_surface_get_width(i->pix),h=cairo_image_surface_get_height(i->pix);cairo_save(cr);cairo_translate(cr,x,y);cairo_scale(cr,(double)size/w,(double)size/h);cairo_set_source_surface(cr,i->pix,0,0);cairo_paint(cr);cairo_restore(cr);ok=true;}
 if(!ok){uint32_t c=cfg_color(C_MUTED);cairo_set_source_rgb(cr,((c>>16)&255)/255.,((c>>8)&255)/255.,(c&255)/255.);cairo_rectangle(cr,x+4,y+4,size-8,size-8);cairo_stroke(cr);}
}
void tray_draw(cairo_t*cr,int n,int x,int y,int size){tray_draw_group(cr,0,n,x,y,size);}
#define MENU_IFACE "com.canonical.dbusmenu"
static char*menu_service,*menu_path;
static guint menu_subscription;
static int menu_stack[8],depth,nmenu;
static struct {int id;char*label;bool enabled,submenu,separator;int toggle;} menu_rows[32];
static void clear_menu_rows(void){for(int i=0;i<nmenu;i++)g_free(menu_rows[i].label);nmenu=0;if(!++menu_generation)++menu_generation;}
void tray_menu_close(void){if(menu_subscription&&bus)g_dbus_connection_signal_unsubscribe(bus,menu_subscription);menu_subscription=0;clear_menu_rows();g_clear_pointer(&menu_service,g_free);g_clear_pointer(&menu_path,g_free);depth=0;menu_item_token=0;}
uint64_t tray_menu_generation(void){return menu_generation;}
static void menu_updated(GDBusConnection*c,const char*sender,const char*path,const char*iface,const char*sig,GVariant*p,gpointer d){
 (void)c;(void)iface;(void)p;(void)d;
 if(menu_service&&menu_path&&sender&&path&&!strcmp(sender,menu_service)&&!strcmp(path,menu_path)&&(!strcmp(sig,"LayoutUpdated")||!strcmp(sig,"ItemsPropertiesUpdated"))){tray_menu_close();changed=true;}
}
static void parse_menu(GVariant*root){
 clear_menu_rows();gint32 id;GVariant*props=NULL,*children=NULL;g_variant_get(root,"(i@a{sv}@av)",&id,&props,&children);g_variant_unref(props);
 GVariantIter it;g_variant_iter_init(&it,children);GVariant*v;
 while(nmenu<32&&(v=g_variant_iter_next_value(&it))){
   GVariant*node=g_variant_get_variant(v);if(g_variant_is_of_type(node,G_VARIANT_TYPE("(ia{sv}av)"))){
     GVariant*p=NULL,*kids=NULL;gint32 child;g_variant_get(node,"(i@a{sv}@av)",&child,&p,&kids);
     const char*label=NULL,*type=NULL,*child_display=NULL;gboolean visible=TRUE,enabled=TRUE;gint32 toggle=-1;
     g_variant_lookup(p,"label","&s",&label);g_variant_lookup(p,"type","&s",&type);g_variant_lookup(p,"children-display","&s",&child_display);
     g_variant_lookup(p,"visible","b",&visible);g_variant_lookup(p,"enabled","b",&enabled);g_variant_lookup(p,"toggle-state","i",&toggle);
     bool separator=type&&!strcmp(type,"separator");
     if(visible&&(label||separator)){
       int j=nmenu++;menu_rows[j].id=child;menu_rows[j].enabled=enabled&&!separator;menu_rows[j].submenu=child_display&&!strcmp(child_display,"submenu");menu_rows[j].separator=separator;menu_rows[j].toggle=toggle;
       if(separator)menu_rows[j].label=g_strdup("");
       else {GString*txt=g_string_new(NULL);for(const char*c=label;*c;c++)if(*c!='_')g_string_append_c(txt,*c);menu_rows[j].label=g_string_free(txt,FALSE);}
     }g_variant_unref(p);g_variant_unref(kids);
   }g_variant_unref(node);g_variant_unref(v);
 }g_variant_unref(children);
}
static bool load_menu(int root){
 if(!bus||!menu_service||!menu_path)return false;
 GVariant*a=g_dbus_connection_call_sync(bus,menu_service,menu_path,MENU_IFACE,"AboutToShow",g_variant_new("(i)",root),NULL,G_DBUS_CALL_FLAGS_NONE,450,NULL,NULL);if(a)g_variant_unref(a);
 GVariant*r=g_dbus_connection_call_sync(bus,menu_service,menu_path,MENU_IFACE,"GetLayout",g_variant_new("(iias)",root,1,NULL),G_VARIANT_TYPE("(u(ia{sv}av))"),G_DBUS_CALL_FLAGS_NONE,900,NULL,NULL);
 if(!r)return false;guint32 rev;GVariant*node;g_variant_get(r,"(u@(ia{sv}av))",&rev,&node);parse_menu(node);g_variant_unref(node);g_variant_unref(r);return nmenu>0;
}
int tray_menu_count(void){return nmenu;}
const char*tray_menu_label(int i){return i>=0&&i<nmenu?menu_rows[i].label:"";}
int tray_menu_enabled(int i){return i>=0&&i<nmenu&&menu_rows[i].enabled;}
int tray_menu_submenu(int i){return i>=0&&i<nmenu&&menu_rows[i].submenu;}
int tray_menu_toggle(int i){return i>=0&&i<nmenu?menu_rows[i].toggle:-1;}
int tray_menu_separator(int i){return i>=0&&i<nmenu&&menu_rows[i].separator;}
int tray_menu_select(int i){
 if(!bus||!menu_service||!menu_path||!menu_item_token||i<0||i>=nmenu||!menu_rows[i].enabled)return 0;
 int id=menu_rows[i].id;
 if(menu_rows[i].submenu&&depth<7){if(load_menu(id)){menu_stack[++depth]=id;return 0;}return 0;}
 g_dbus_connection_call(bus,menu_service,menu_path,MENU_IFACE,"Event",g_variant_new("(isvu)",id,"clicked",g_variant_new_int32(0),(guint32)(g_get_monotonic_time()/1000)),NULL,G_DBUS_CALL_FLAGS_NONE,1000,NULL,NULL,NULL);
 return 1;
}
int tray_menu_back(void){if(depth>0){depth--;load_menu(menu_stack[depth]);return 0;}return 1;}
int tray_activate_group(int hidden,int n,int button,int x,int y){
 int idx=group_index(hidden,n);if(!bus||idx<0)return 0;struct item*i=&items[idx];const char*destination=item_action_destination(i);if(!destination)return 0;int command=sangui_shm_service_tray_button(button,i->item_is_menu);
 const char*m=(command&1)?"ContextMenu":(command&2)?"SecondaryActivate":"Activate";
 if((command&4)&&i->menu&&strcmp(i->menu,"/NO_DBUSMENU")){
   tray_menu_close();menu_item_token=i->token;menu_service=g_strdup(destination);menu_path=g_strdup(i->menu);menu_stack[0]=0;
   menu_subscription=g_dbus_connection_signal_subscribe(bus,menu_service,MENU_IFACE,NULL,menu_path,NULL,G_DBUS_SIGNAL_FLAGS_NONE,menu_updated,NULL,NULL);
   if(load_menu(0))return 1;tray_menu_close();
 }
 g_dbus_connection_call(bus,destination,i->path,item_ifaces[i->iface],m,g_variant_new("(ii)",x,y),NULL,G_DBUS_CALL_FLAGS_NONE,1000,NULL,NULL,NULL);return 0;
}
int tray_activate(int n,int button,int x,int y){return tray_activate_group(0,n,button,x,y);}
void tray_close(void){
 tray_menu_close();closing=true;watch_epoch++;
 if(bus){if(owner_sub)g_dbus_connection_signal_unsubscribe(bus,owner_sub);if(watch_sub)g_dbus_connection_signal_unsubscribe(bus,watch_sub);if(props_sub)g_dbus_connection_signal_unsubscribe(bus,props_sub);
   for(int i=0;i<2;i++){if(item_sub[i])g_dbus_connection_signal_unsubscribe(bus,item_sub[i]);if(own_mask&(1<<i))release_name(watch_names[i]);if(object_id[i])g_dbus_connection_unregister_object(bus,object_id[i]);if(host_name[i][0])release_name(host_name[i]);object_id[i]=item_sub[i]=0;}
   g_clear_object(&bus);
 }
 for(int i=0;i<count;i++)release_item(&items[i]);count=0;previewing=false;watcher=false;own_mask=0;watch_index=-1;owner_sub=watch_sub=props_sub=0;if(info)g_dbus_node_info_unref(info);info=NULL;
}

void tray_menu_preview(void){
 tray_menu_close();
 const char*names[]={"Open application","Notifications","Keep in tray","","Offline action","Preferences","Exit"};
 for(int i=0;i<7;i++){menu_rows[i].id=i+1;menu_rows[i].label=g_strdup(names[i]);menu_rows[i].enabled=i!=3&&i!=4;menu_rows[i].submenu=i==5;menu_rows[i].separator=i==3;menu_rows[i].toggle=i==2?1:-1;}
 nmenu=7;
}

void tray_menu_preview_count(int count){
 tray_menu_close();nmenu=CLAMP(count,0,32);for(int i=0;i<nmenu;i++){menu_rows[i].id=i+1;menu_rows[i].separator=i%5==4;menu_rows[i].enabled=!menu_rows[i].separator&&i%7!=6;menu_rows[i].submenu=i%9==8;menu_rows[i].toggle=i%6==2?1:-1;menu_rows[i].label=menu_rows[i].separator?g_strdup(""):g_strdup_printf("Fixture menu action %02d",i+1);}
}
void tray_overflow_preview(void){
 tray_close();previewing=true;
 const char*names[]={"Blender","Chromium","GIMP","Mousepad","FreeCAD","Htop","Inkscape","KiCad","VLC","Audacity"};
 const char*icons[]={"blender","chromium","gimp","org.xfce.mousepad","org.freecad.FreeCAD","htop","org.inkscape.Inkscape","kicad","vlc","audacity"};
 for(int i=0;i<10;i++){items[i].token=++item_token;items[i].service=g_strdup("org.example.Preview");items[i].path=g_strdup_printf("/Preview/%d",i);items[i].title=g_strdup(names[i]);items[i].stable=g_strdup(names[i]);items[i].icon=g_strdup(icons[i]);items[i].status=g_strdup("Active");items[i].preview_group=i>=4;}count=10;
}

void tray_overflow_preview_count(int n){
 tray_overflow_preview();n=CLAMP(n,0,28);if(n<=7){if(n==7)items[3].preview_group=1;for(int i=4+n;i<10;i++)items[i].preview_group=0;return;}
 for(int i=10;i<4+n;i++){items[i].token=++item_token;items[i].service=g_strdup("org.example.Preview");items[i].path=g_strdup_printf("/Preview/%d",i);items[i].title=g_strdup_printf("Fixture status icon %d",i);items[i].stable=g_strdup(items[i].title);items[i].icon=g_strdup(items[4+i%6].icon);items[i].status=g_strdup("Active");items[i].preview_group=1;}count=4+n;
}
