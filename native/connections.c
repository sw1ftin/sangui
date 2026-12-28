#include "connections.h"
#include <gio/gio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define NM "org.freedesktop.NetworkManager"
#define NM_ROOT "/org/freedesktop/NetworkManager"
#define NM_DEVICE NM ".Device"
#define NM_WIFI NM ".Device.Wireless"
#define NM_WIRED NM ".Device.Wired"
#define NM_AP NM ".AccessPoint"
#define BT "org.bluez"
#define BT_ADAPTER BT ".Adapter1"
#define BT_DEVICE BT ".Device1"
#define BT_BATTERY BT ".Battery1"
#define ROW_LIMIT 48
#define PATH_CAP 256
struct row {char path[PATH_CAP],profile[PATH_CAP],label[128],address[32];uint8_t ssid[32];size_t ssid_len;int32_t strength,connected,secured,actionable,battery,paired,device_icon;};
struct snapshot {char adapter[PATH_CAP],owner[128],wired_path[PATH_CAP],wired_iface[128];int count,radio,wired_connected,wired_primary,wired_speed,wifi_primary;struct row rows[ROW_LIMIT];};
struct job {int kind,action;unsigned generation;char adapter[PATH_CAP],owner[128];struct row target;};
struct result {struct snapshot view;int ok,denied;GDBusConnection *discovery;char discovery_path[PATH_CAP],discovery_owner[128];};
struct transport {GDBusConnection *bus;GCancellable *cancel;gint64 deadline;char owner[128];};
static int visible=-1,status,pending_refresh;
static uint32_t revision;
static unsigned generation;
static struct snapshot current;
static GCancellable *cancel;
static GDBusConnection *discovery_bus;
static char discovery_path[PATH_CAP],discovery_owner[128];
static guint discovery_timer,event_timer;
static int discovery_inflight;

static int path_copy(char*out,const char*path){
 if(!path||!*path||strlen(path)>=PATH_CAP||!g_variant_is_object_path(path))return 0;
 g_strlcpy(out,path,PATH_CAP);return 1;
}
static GVariant*call(struct transport*t,const char*service,const char*path,const char*iface,const char*method,GVariant*args,const GVariantType*type){
 if(args)g_variant_ref_sink(args);
 gint64 left=t->deadline-g_get_monotonic_time();
 GVariant*r=NULL;
 if(t->bus&&left>0&&!g_cancellable_is_cancelled(t->cancel))r=g_dbus_connection_call_sync(t->bus,(!strcmp(service,NM)||!strcmp(service,BT))?t->owner:service,path,iface,method,args,type,G_DBUS_CALL_FLAGS_NO_AUTO_START,(int)MAX(1,MIN(700,left/1000)),t->cancel,NULL);
 if(args)g_variant_unref(args);
 if(r&&g_variant_get_size(r)>1024*1024){g_variant_unref(r);r=NULL;}return r;
}
static int resolve_owner(struct transport*t,int kind){
 GVariant*r=call(t,"org.freedesktop.DBus","/org/freedesktop/DBus","org.freedesktop.DBus","GetNameOwner",g_variant_new("(s)",kind==0?NM:BT),G_VARIANT_TYPE("(s)"));
 if(!r)return 0;const char*owner;g_variant_get(r,"(&s)",&owner);int ok=g_dbus_is_unique_name(owner)&&strlen(owner)<sizeof t->owner;
 if(ok)g_strlcpy(t->owner,owner,sizeof t->owner);g_variant_unref(r);return ok;
}
static GVariant*dict(struct transport*t,const char*name,const char*path,const char*iface){
 GVariant*r=call(t,name,path,"org.freedesktop.DBus.Properties","GetAll",g_variant_new("(s)",iface),G_VARIANT_TYPE("(a{sv})"));
 if(!r)return NULL;GVariant*d=g_variant_get_child_value(r,0);g_variant_unref(r);return d;
}
static int bool_value(GVariant*d,const char*k){gboolean v;return d&&g_variant_lookup(d,k,"b",&v)?!!v:-1;}
static int byte_value(GVariant*d,const char*k){guint8 v;return d&&g_variant_lookup(d,k,"y",&v)&&v<=100?v:-1;}
static int uint_value(GVariant*d,const char*k,guint32*out){return d&&g_variant_lookup(d,k,"u",out);}
static const char*text_value(GVariant*d,const char*k){const char*v=NULL;return d&&g_variant_lookup(d,k,"&s",&v)?v:NULL;}
static const char*path_value(GVariant*d,const char*k){const char*v=NULL;return d&&g_variant_lookup(d,k,"&o",&v)?v:NULL;}
static int ssid(GVariant*d,const char*k,uint8_t*out,size_t*n){
 GVariant*a=d?g_variant_lookup_value(d,k,G_VARIANT_TYPE("ay")):NULL;if(!a)return 0;
 gsize len=0;const uint8_t*p=g_variant_get_fixed_array(a,&len,1);
 int ok=p&&len>0&&len<=32;if(ok){memcpy(out,p,len);*n=len;}g_variant_unref(a);return ok;
}
static void label(char*out,const char*bytes,gssize len){
 char*valid=g_utf8_make_valid(bytes?bytes:"",bytes?len:0);size_t n=0;
 for(const char*p=valid;*p;){const char*q=g_utf8_next_char(p);gunichar c=g_utf8_get_char(p);if(g_unichar_isprint(c)&&n+(size_t)(q-p)<128){memcpy(out+n,p,(size_t)(q-p));n+=(size_t)(q-p);}p=q;}
 out[n]=0;g_free(valid);
}
static GVariant*managed(struct transport*t){
 GVariant*r=call(t,BT,"/","org.freedesktop.DBus.ObjectManager","GetManagedObjects",NULL,G_VARIANT_TYPE("(a{oa{sa{sv}}})"));
 if(!r)return NULL;GVariant*d=g_variant_get_child_value(r,0);g_variant_unref(r);return d;
}
static int bt_icon(GVariant*d){
 const char*icon=text_value(d,"Icon");if(!icon)return 0;
 if(!strcmp(icon,"audio-headset")||!strcmp(icon,"audio-headphones"))return 1;
 if(!strcmp(icon,"input-mouse"))return 2;
 if(!strcmp(icon,"audio-speakers"))return 3;
 if(!strcmp(icon,"input-keyboard"))return 4;
 if(!strcmp(icon,"phone"))return 5;
 return 0;
}
static int read_bt(struct transport*t,struct snapshot*s){
 GVariant*a=managed(t);if(!a)return -1;
 GVariantIter i;const char*path;GVariant*ifs;g_variant_iter_init(&i,a);
 while(g_variant_iter_next(&i,"{&o@a{sa{sv}}}",&path,&ifs)){
  GVariant*d=g_variant_lookup_value(ifs,BT_ADAPTER,G_VARIANT_TYPE_VARDICT);int powered=bool_value(d,"Powered");
  if(powered>=0&&(!*s->adapter||strcmp(path,s->adapter)<0)&&path_copy(s->adapter,path))s->radio=powered;
  if(d)g_variant_unref(d);g_variant_unref(ifs);
 }
 if(!*s->adapter){g_variant_unref(a);return -1;}
 if(s->radio!=1){g_variant_unref(a);return 0;}
 g_variant_iter_init(&i,a);
 while(s->count<ROW_LIMIT&&g_variant_iter_next(&i,"{&o@a{sa{sv}}}",&path,&ifs)){
  GVariant*d=g_variant_lookup_value(ifs,BT_DEVICE,G_VARIANT_TYPE_VARDICT);
  if(d){
   struct row row={.strength=-1,.connected=bool_value(d,"Connected"),.secured=-1,.actionable=0,.battery=-1,.paired=bool_value(d,"Paired"),.device_icon=bt_icon(d)};
   const char*adapter=path_value(d,"Adapter"),*addr=text_value(d,"Address");
   if(adapter&&!strcmp(adapter,s->adapter)&&addr&&*addr&&strlen(addr)<sizeof row.address&&row.connected>=0&&row.paired>=0&&path_copy(row.path,path)){
    g_strlcpy(row.address,addr,sizeof row.address);
    const char*name=text_value(d,"Alias");if(!name||!*name)name=text_value(d,"Name");if(!name||!*name)name=addr;
    label(row.label,name,-1);row.actionable=row.paired==1||row.connected==1;
    GVariant*b=g_variant_lookup_value(ifs,BT_BATTERY,G_VARIANT_TYPE_VARDICT);row.battery=byte_value(b,"Percentage");if(b)g_variant_unref(b);
    if(*row.label)s->rows[s->count++]=row;
   }
   g_variant_unref(d);
  }
  g_variant_unref(ifs);
 }
 g_variant_unref(a);return 0;
}
struct profile {char path[PATH_CAP];uint8_t ssid[32];size_t length;int secured;};
static int read_profiles(struct transport*t,const char*device,struct profile*out,int cap){
 GVariant*r=dict(t,NM,device,NM_DEVICE);if(!r)return 0;
 GVariant*paths=g_variant_lookup_value(r,"AvailableConnections",G_VARIANT_TYPE("ao"));if(!paths){g_variant_unref(r);return 0;}GVariantIter i;const char*p;int count=0,seen=0;g_variant_iter_init(&i,paths);
 while(count<cap&&seen++<64&&g_variant_iter_next(&i,"&o",&p)){
  GVariant*v=call(t,NM,p,NM ".Settings.Connection","GetSettings",NULL,G_VARIANT_TYPE("(a{sa{sv}})"));if(!v)continue;
  GVariant*d=g_variant_get_child_value(v,0),*wifi=g_variant_lookup_value(d,"802-11-wireless",G_VARIANT_TYPE_VARDICT),*sec=g_variant_lookup_value(d,"802-11-wireless-security",G_VARIANT_TYPE_VARDICT);
  struct profile profile={0};if(wifi&&ssid(wifi,"ssid",profile.ssid,&profile.length)&&path_copy(profile.path,p)){
   profile.secured=sec!=NULL||text_value(wifi,"security")!=NULL;out[count++]=profile;
  }
  if(wifi)g_variant_unref(wifi);if(sec)g_variant_unref(sec);g_variant_unref(d);g_variant_unref(v);
 }
 g_variant_unref(paths);g_variant_unref(r);return count;
}
static int same_ssid(const struct row*a,const struct row*b){return a->ssid_len==b->ssid_len&&a->secured==b->secured&&!memcmp(a->ssid,b->ssid,a->ssid_len);}
static int primary_flag(const char*primary,const char*active){
 if(!primary||!active||!g_variant_is_object_path(primary)||!g_variant_is_object_path(active))return -1;
 if(!strcmp(primary,"/")||!strcmp(active,"/"))return 0;
 return !strcmp(primary,active);
}
static int wired_rank(int state,int primary){return primary==1&&state==1?3:state==1?2:state==0?1:0;}
static void read_wired(struct transport*t,struct snapshot*s,const char*path,GVariant*d,const char*primary){
 const char*iface=text_value(d,"Interface");guint32 state=0;char name[128]={0};
 if(!iface||!uint_value(d,"State",&state)||state<10||state>120)return;
 label(name,iface,-1);if(!*name)return;
 int connected=state==100,main=primary_flag(primary,path_value(d,"ActiveConnection"));
 int rank=wired_rank(connected,main),old=wired_rank(s->wired_connected,s->wired_primary);
 if(rank<old||(rank==old&&*s->wired_path&&strcmp(path,s->wired_path)>=0)||!path_copy(s->wired_path,path))return;
 s->wired_connected=connected;s->wired_primary=connected?main:(main<0?-1:0);s->wired_speed=-1;
 g_strlcpy(s->wired_iface,name,sizeof s->wired_iface);
 if(connected){GVariant*w=dict(t,NM,path,NM_WIRED);guint32 speed=0;if(uint_value(w,"Speed",&speed)&&speed>0&&speed<=INT32_MAX)s->wired_speed=(int32_t)speed;if(w)g_variant_unref(w);}
}
static int read_wifi(struct transport*t,struct snapshot*s){
 s->wired_connected=s->wired_primary=s->wired_speed=s->wifi_primary=-1;
 GVariant*m=dict(t,NM,NM_ROOT,NM);s->radio=bool_value(m,"WirelessEnabled");
 int hardware=bool_value(m,"WirelessHardwareEnabled");if(hardware==0)s->radio=-1;
 char primary[PATH_CAP]={0};path_copy(primary,path_value(m,"PrimaryConnection"));if(m)g_variant_unref(m);
 const char*main=*primary?primary:NULL;
 GVariant*r=call(t,NM,NM_ROOT,NM,"GetDevices",NULL,G_VARIANT_TYPE("(ao)"));if(!r)return -1;
 GVariant*paths=g_variant_get_child_value(r,0);GVariantIter i;const char*p;char active[PATH_CAP]="/";int seen=0,wifi_rank=0,has_wifi=0;g_variant_iter_init(&i,paths);
 // Observe wired interfaces even when wireless radio is off or absent.
 while(seen++<16&&g_variant_iter_next(&i,"&o",&p)){
  GVariant*d=dict(t,NM,p,NM_DEVICE);guint32 type=0;
  if(uint_value(d,"DeviceType",&type)&&type==1)read_wired(t,s,p,d,main);
  if(type==2){
   has_wifi=1;
   if(s->radio==1){
    int flag=primary_flag(main,path_value(d,"ActiveConnection"));
    GVariant*w=dict(t,NM,p,NM_WIFI);const char*ap=path_value(w,"ActiveAccessPoint");
    int rank=flag==1?3:ap&&strcmp(ap,"/")?2:1;
    if(ap&&rank>wifi_rank&&path_copy(s->adapter,p)&&path_copy(active,ap)){wifi_rank=rank;s->wifi_primary=flag;}
    if(w)g_variant_unref(w);
   }
  }
  if(d)g_variant_unref(d);
 }
 g_variant_unref(paths);g_variant_unref(r);
 if(!has_wifi)s->radio=-1;
 if(s->radio!=1)return 0;
 if(!*s->adapter){s->radio=-1;return 0;}
 r=call(t,NM,s->adapter,NM_WIFI,"GetAllAccessPoints",NULL,G_VARIANT_TYPE("(ao)"));if(!r)return -1;
 paths=g_variant_get_child_value(r,0);seen=0;g_variant_iter_init(&i,paths);
 while(seen++<64&&g_variant_iter_next(&i,"&o",&p)){
  GVariant*d=dict(t,NM,p,NM_AP);guint32 flags=0,wpa=0,rsn=0;
  struct row row={.strength=byte_value(d,"Strength"),.connected=!strcmp(p,active),.secured=-1,.actionable=0,.battery=-1,.paired=-1};
  if(d&&path_copy(row.path,p)&&ssid(d,"Ssid",row.ssid,&row.ssid_len)&&uint_value(d,"Flags",&flags)&&uint_value(d,"WpaFlags",&wpa)&&uint_value(d,"RsnFlags",&rsn)){
   row.secured=(flags&1)||wpa||rsn;label(row.label,(const char*)row.ssid,row.ssid_len);
   if(*row.label){int existing=-1;for(int j=0;j<s->count;j++)if(same_ssid(&row,&s->rows[j]))existing=j;
    if(existing>=0){struct row*old=&s->rows[existing];if(row.connected||(!old->connected&&row.strength>old->strength))*old=row;}
    else if(s->count<ROW_LIMIT)s->rows[s->count++]=row;
   }
  }
  if(d)g_variant_unref(d);
 }
 g_variant_unref(paths);g_variant_unref(r);
 struct profile profiles[ROW_LIMIT];int count=read_profiles(t,s->adapter,profiles,ROW_LIMIT);
 for(int j=0;j<s->count;j++){struct row*row=&s->rows[j];for(int k=0;k<count;k++){struct profile*profile=&profiles[k];
  if(profile->length==row->ssid_len&&profile->secured==row->secured&&!memcmp(profile->ssid,row->ssid,row->ssid_len)&&(!*row->profile||strcmp(profile->path,row->profile)<0))g_strlcpy(row->profile,profile->path,sizeof row->profile);
 }row->actionable=row->connected||*row->profile||row->secured==0;}
 return 0;
}
static int cmp_rows(const void*a,const void*b){const struct row*x=a,*y=b;if(x->connected!=y->connected)return y->connected-x->connected;if(x->paired!=y->paired)return y->paired-x->paired;if(x->strength!=y->strength)return y->strength-x->strength;return strcmp(x->label,y->label);}
static int read_view(struct transport*t,int kind,struct snapshot*s){
 int r=kind==0?read_wifi(t,s):read_bt(t,s);if(r==0){g_strlcpy(s->owner,t->owner,sizeof s->owner);qsort(s->rows,s->count,sizeof s->rows[0],cmp_rows);}return r;
}
static int identity(const struct row*a,const struct row*b,int kind){
 if(strcmp(a->path,b->path)||a->connected!=b->connected||!b->actionable)return 0;
 return kind==1?!strcmp(a->address,b->address)&&a->paired==b->paired:
 same_ssid(a,b)&&!strcmp(a->profile,b->profile);
}
static int call_ok(struct transport*t,const char*service,const char*path,const char*iface,const char*method,GVariant*args,const GVariantType*type){
 GVariant*r=call(t,service,path,iface,method,args,type);if(!r)return 0;g_variant_unref(r);return 1;
}
static void stop_finished(GObject*source,GAsyncResult*async,gpointer kept){
 GVariant*r=g_dbus_connection_call_finish(G_DBUS_CONNECTION(source),async,NULL);if(r)g_variant_unref(r);
 g_object_unref(kept);
}
static void stop_session(GDBusConnection*b,const char*owner,const char*path){
 if(b&&*path&&g_dbus_is_unique_name(owner))g_dbus_connection_call(b,owner,path,BT_ADAPTER,"StopDiscovery",NULL,G_VARIANT_TYPE("()"),G_DBUS_CALL_FLAGS_NO_AUTO_START,1000,NULL,stop_finished,g_object_ref(b));
}
static void stop_owned(void){
 if(discovery_timer){g_source_remove(discovery_timer);discovery_timer=0;}
 if(discovery_bus){stop_session(discovery_bus,discovery_owner,discovery_path);g_clear_object(&discovery_bus);discovery_path[0]=0;discovery_owner[0]=0;revision++;}
}
static gboolean stop_timer(gpointer unused){(void)unused;discovery_timer=0;stop_owned();return G_SOURCE_REMOVE;}
static int perform(struct transport*t,struct job*j,struct result*r){
 struct snapshot*fresh=g_new0(struct snapshot,1);int ok=read_view(t,j->kind,fresh)==0&&fresh->radio==1&&!strcmp(fresh->adapter,j->adapter)&&!strcmp(fresh->owner,j->owner);
 if(!ok||g_cancellable_is_cancelled(t->cancel)){g_free(fresh);return 0;}
 if(j->action==1){
  if(j->kind==0)ok=call_ok(t,NM,fresh->adapter,NM_WIFI,"RequestScan",g_variant_new("(@a{sv})",g_variant_new_array(G_VARIANT_TYPE("{sv}"),NULL,0)),G_VARIANT_TYPE("()"));
  else{
   /* Start may have been accepted even if cancellation happens while waiting. Own sender only. */
   GVariant*v=g_dbus_connection_call_sync(t->bus,t->owner,fresh->adapter,BT_ADAPTER,"StartDiscovery",NULL,G_VARIANT_TYPE("()"),G_DBUS_CALL_FLAGS_NO_AUTO_START,1000,NULL,NULL);
   ok=v!=NULL;if(v){g_variant_unref(v);r->discovery=g_object_ref(t->bus);path_copy(r->discovery_path,fresh->adapter);g_strlcpy(r->discovery_owner,t->owner,sizeof r->discovery_owner);}
   else stop_session(t->bus,t->owner,fresh->adapter);
  }
 }else{
  struct row*target=NULL;for(int i=0;i<fresh->count;i++)if(identity(&j->target,&fresh->rows[i],j->kind)){target=&fresh->rows[i];break;}
  if(!target)ok=0;
  else if(j->kind==1)ok=call_ok(t,BT,target->path,BT_DEVICE,target->connected?"Disconnect":"Connect",NULL,G_VARIANT_TYPE("()"));
  else if(target->connected)ok=call_ok(t,NM,fresh->adapter,NM_DEVICE,"Disconnect",NULL,G_VARIANT_TYPE("()"));
  else if(*target->profile)ok=call_ok(t,NM,NM_ROOT,NM,"ActivateConnection",g_variant_new("(ooo)",target->profile,fresh->adapter,target->path),G_VARIANT_TYPE("(o)"));
  else if(target->secured==0){
   GVariantBuilder opts;g_variant_builder_init(&opts,G_VARIANT_TYPE_VARDICT);g_variant_builder_add(&opts,"{sv}","persist",g_variant_new_string("volatile"));
   ok=call_ok(t,NM,NM_ROOT,NM,"AddAndActivateConnection2",g_variant_new("(@a{sa{sv}}oo@a{sv})",g_variant_new_array(G_VARIANT_TYPE("{sa{sv}}"),NULL,0),fresh->adapter,target->path,g_variant_builder_end(&opts)),G_VARIANT_TYPE("(ooa{sv})"));
  }else ok=0;
 }
 g_free(fresh);return ok;
}
static void free_result(gpointer data){struct result*r=data;if(r){if(r->discovery){stop_session(r->discovery,r->discovery_owner,r->discovery_path);g_object_unref(r->discovery);}g_free(r);}}
static void work(GTask*task,gpointer source,gpointer data,GCancellable*c){
 (void)source;struct job*j=data;struct result*r=g_new0(struct result,1);
 struct transport t={.bus=g_bus_get_sync(G_BUS_TYPE_SYSTEM,c,NULL),.cancel=c,.deadline=g_get_monotonic_time()+4000000};
 if(t.bus&&resolve_owner(&t,j->kind)){if(j->action>=0)r->denied=!perform(&t,j,r);t.deadline=g_get_monotonic_time()+4000000;r->ok=!g_cancellable_is_cancelled(c)&&read_view(&t,j->kind,&r->view)==0;}if(t.bus)g_object_unref(t.bus);
 g_task_return_pointer(task,r,free_result);
}
static void start(int action,const struct row*target);
static void complete(GObject*source,GAsyncResult*async,gpointer unused){
 (void)source;(void)unused;GTask*task=G_TASK(async);struct job*j=g_task_get_task_data(task);struct result*r=g_task_propagate_pointer(task,NULL);
 if(j->kind==1&&j->action==1)discovery_inflight=0;
 if(r&&visible==j->kind&&generation==j->generation){
  g_clear_object(&cancel);
  if(r->discovery){stop_owned();discovery_bus=g_steal_pointer(&r->discovery);path_copy(discovery_path,r->discovery_path);g_strlcpy(discovery_owner,r->discovery_owner,sizeof discovery_owner);discovery_timer=g_timeout_add_seconds(15,stop_timer,NULL);}
  if(r->ok){current=r->view;status=r->denied?3:2;}else{memset(&current,0,sizeof current);status=4;}
  revision++;if(pending_refresh){pending_refresh=0;start(-1,NULL);}
 }
 free_result(r);
}
static void start(int action,const struct row*target){
 cancel=g_cancellable_new();GTask*t=g_task_new(NULL,cancel,complete,NULL);g_task_set_check_cancellable(t,FALSE);
 struct job*j=g_new0(struct job,1);j->kind=visible;j->generation=generation;j->action=action;g_strlcpy(j->adapter,current.adapter,sizeof j->adapter);g_strlcpy(j->owner,current.owner,sizeof j->owner);if(target)j->target=*target;
 g_task_set_task_data(t,j,g_free);status=1;revision++;g_task_run_in_thread(t,work);g_object_unref(t);
}
void sangui_shm_conn_enable(int kind){
 if(kind<0||kind>1)kind=-1;if(kind==visible)return;
 visible=kind;generation++;pending_refresh=0;if(event_timer){g_source_remove(event_timer);event_timer=0;}if(cancel)g_cancellable_cancel(cancel);g_clear_object(&cancel);stop_owned();memset(&current,0,sizeof current);status=0;revision++;
 if(visible>=0)start(-1,NULL);
}
void sangui_shm_conn_refresh(void){if(visible<0)return;if(status==1){pending_refresh=1;return;}start(-1,NULL);}
static gboolean event_refresh(gpointer unused){(void)unused;event_timer=0;sangui_shm_conn_refresh();return G_SOURCE_REMOVE;}
void sangui_shm_conn_event(int kind){if(visible==kind&&!event_timer)event_timer=g_timeout_add(120,event_refresh,NULL);}
uint32_t sangui_shm_conn_revision(void){return revision;}
int sangui_shm_conn_status(void){return status;}
int sangui_shm_conn_count(void){return visible>=0?current.count:0;}
int sangui_shm_conn_discovering(void){return visible==1&&discovery_bus!=NULL;}
int sangui_shm_conn_row(int i,int32_t*out,uint64_t len){
 if(!out||len<6||i<0||i>=sangui_shm_conn_count())return 0;struct row*r=&current.rows[i];out[0]=r->strength;out[1]=r->connected;out[2]=r->secured;out[3]=r->actionable;out[4]=r->battery;out[5]=r->paired;if(len>=7)out[6]=r->device_icon;return 1;
}
int sangui_shm_conn_network(int32_t*out,uint64_t len){
 if(!out||len<4||visible!=0||!*current.owner)return 0;
 out[0]=current.wired_connected;out[1]=current.wired_primary;out[2]=current.wired_speed;out[3]=current.wifi_primary;if(len>=5)out[4]=current.radio;return 1;
}
int sangui_shm_conn_wired_label(uint8_t*out,uint64_t len){
 if(!out||visible!=0||!*current.owner)return -1;
 size_t n=strlen(current.wired_iface);if(n>len)return -1;
 memcpy(out,current.wired_iface,n);return (int)n;
}
int sangui_shm_conn_label(int i,uint8_t*out,uint64_t len){if(!out||i<0||i>=sangui_shm_conn_count())return -1;size_t n=strlen(current.rows[i].label);if(n>len)return -1;memcpy(out,current.rows[i].label,n);return(int)n;}
int sangui_shm_conn_action(int i,int action,uint32_t rev){
 if(visible<0||rev!=revision)return -1;
 if(action==2&&visible==1&&i==-1&&discovery_bus){stop_owned();return 0;}
 if(status!=2&&status!=3)return -1;
 if(action==1&&i==-1&&current.radio==1&&*current.adapter&&!discovery_bus&&!discovery_inflight){if(visible==1)discovery_inflight=1;start(1,NULL);return 0;}
 if(action!=0||i<0||i>=current.count||!current.rows[i].actionable)return -1;
 start(0,&current.rows[i]);return 0;
}
