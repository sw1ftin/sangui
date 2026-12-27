#define _POSIX_C_SOURCE 200809L
#include "notifications_bus.h"
#include <string.h>
#include <glib/gstdio.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#define SERVICE "org.freedesktop.Notifications"
#define OBJ "/org/freedesktop/Notifications"
#define DBUS "org.freedesktop.DBus"
#define DBUS_PATH "/org/freedesktop/DBus"
#define MAX_MSG (256u*1024u)
#define QUEUE 16u

static const char xml[]="<node><interface name='" SERVICE "'>"
 "<method name='GetCapabilities'><arg type='as' direction='out'/></method>"
 "<method name='GetServerInformation'><arg type='s' direction='out'/><arg type='s' direction='out'/><arg type='s' direction='out'/><arg type='s' direction='out'/></method>"
 "<method name='Notify'><arg type='s' direction='in'/><arg type='u' direction='in'/><arg type='s' direction='in'/><arg type='s' direction='in'/><arg type='s' direction='in'/><arg type='as' direction='in'/><arg type='a{sv}' direction='in'/><arg type='i' direction='in'/><arg type='u' direction='out'/></method>"
 "<method name='CloseNotification'><arg type='u' direction='in'/></method>"
 "<signal name='NotificationClosed'><arg type='u'/><arg type='u'/></signal>"
 "<signal name='ActionInvoked'><arg type='u'/><arg type='s'/></signal>"
 "</interface></node>";

static bool forbidden(gunichar c){return g_unichar_iscntrl(c)||c==0x061c||c==0x200e||c==0x200f||(c>=0x202a&&c<=0x202e)||(c>=0x2066&&c<=0x2069)||c==0x2028||c==0x2029;}
static void clean(const char *s,char *out,size_t cap){
    size_t i=0;
    while(*s&&i<cap-1){const char *next=g_utf8_next_char(s);gunichar c=g_utf8_get_char(s);size_t n=(size_t)(next-s);
        if(forbidden(c)){out[i++]=' ';}else{if(n>=cap-i)break;memcpy(out+i,s,n);i+=n;}s=next;
    }out[i]=0;
}
static bool valid_key(const char *s){if(!*s||strlen(s)>=sizeof(((NoticeWire*)0)->keys[0]))return false;for(;*s;s=g_utf8_next_char(s))if(forbidden(g_utf8_get_char(s)))return false;return true;}
static bool sender_ok(const char *s){return s&&strlen(s)<sizeof(((NoticeWire*)0)->sender)&&g_dbus_is_unique_name(s);}
bool notice_wire_decode(GVariant *payload,const char *sender,NoticeWire *out){
    if(!out||!payload||!sender_ok(sender)||!g_variant_is_of_type(payload,G_VARIANT_TYPE("(susssasa{sv}i)"))||g_variant_get_size(payload)>MAX_MSG)return false;
    memset(out,0,sizeof *out);g_strlcpy(out->sender,sender,sizeof out->sender);
    const char *app,*icon,*summary,*body;GVariant *actions,*hints;
    g_variant_get(payload,"(&su&s&s&s@as@a{sv}i)",&app,&out->replace,&icon,&summary,&body,&actions,&hints,&out->timeout);
    (void)icon; /* Treat arbitrary image data and image paths as unsupported, not as file/URL input. */
    clean(app,out->app,sizeof out->app);clean(summary,out->summary,sizeof out->summary);clean(body,out->body,sizeof out->body);
    if(!*out->app)g_strlcpy(out->app,"Application",sizeof out->app);
    /* A desktop-entry hint is a grouping label, never authentication or a file path. */
    const char *entry=NULL;
    if(g_variant_lookup(hints,"desktop-entry","&s",&entry)&&entry&&*entry&&strlen(entry)<=127&&strspn(entry,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-")==strlen(entry)){
        char *fold=g_ascii_strdown(entry,-1),*tag=g_strconcat("desktop:",fold,NULL),*key=g_compute_checksum_for_string(G_CHECKSUM_SHA256,tag,-1);
        g_strlcpy(out->app_key,key,sizeof out->app_key);g_free(fold);g_free(tag);g_free(key);
    }else{
        char *fold=g_utf8_casefold(out->app,-1),*tag=g_strconcat("app:",fold,NULL),*key=g_compute_checksum_for_string(G_CHECKSUM_SHA256,tag,-1);
        g_strlcpy(out->app_key,key,sizeof out->app_key);g_free(fold);g_free(tag);g_free(key);
    }
    if(!*out->summary)g_strlcpy(out->summary,"Notification",sizeof out->summary);
    if(out->timeout<0)out->timeout=-1;
    guint8 urgency=1;if(g_variant_lookup(hints,"urgency","y",&urgency)&&urgency<=2)out->urgency=urgency;else out->urgency=1;
    gboolean b=FALSE;if(g_variant_lookup(hints,"resident","b",&b))out->resident=b;b=FALSE;if(g_variant_lookup(hints,"transient","b",&b))out->transient=b;
    GVariantIter iter;g_variant_iter_init(&iter,actions);const char *key,*label;
    while(out->action_count<NOTICE_WIRE_ACTIONS&&g_variant_iter_next(&iter,"&s",&key)&&g_variant_iter_next(&iter,"&s",&label)){
        if(!valid_key(key))continue;bool duplicate=false;
        for(int i=0;i<out->action_count;i++)if(!strcmp(out->keys[i],key))duplicate=true;
        if(duplicate)continue;int i=out->action_count++;g_strlcpy(out->keys[i],key,sizeof out->keys[i]);clean(label,out->labels[i],sizeof out->labels[i]);
        if(!*out->labels[i])g_strlcpy(out->labels[i],!strcmp(key,"default")?"Open":"Action",sizeof out->labels[i]);
    }
    g_variant_unref(actions);g_variant_unref(hints);return true;
}

typedef struct {int kind;NoticeWire data;GDBusMethodInvocation *call;} Pending;
static Pending pending[QUEUE];static unsigned front,count;
static GDBusConnection *bus;static GDBusNodeInfo *info;static guint object_id;static bool owned;static int status;
static void error(GDBusMethodInvocation *call,const char *name,const char *message){g_dbus_method_invocation_return_dbus_error(call,name,message);}
static void request(GDBusConnection *conn,const gchar *sender,const gchar *path,const gchar *iface,const gchar *method,GVariant *params,GDBusMethodInvocation *call,gpointer user){
    (void)conn;(void)path;(void)iface;(void)user;
    if(!owned){error(call,DBUS ".Error.Failed","Notifications unavailable");return;}
    if(!strcmp(method,"GetCapabilities")){
        const char *caps[]={"body","actions",NULL};
        g_dbus_method_invocation_return_value(call,g_variant_new("(^as)",caps));return;
    }
    if(!strcmp(method,"GetServerInformation")){
        g_dbus_method_invocation_return_value(call,g_variant_new("(ssss)","Sangui","Sangui","0.1.0","1.2"));return;
    }
    if(count==QUEUE){error(call,DBUS ".Error.LimitsExceeded","Notification queue full");return;}
    Pending *p=&pending[(front+count)%QUEUE];memset(p,0,sizeof *p);
    if(!strcmp(method,"Notify")){
        if(!notice_wire_decode(params,sender,&p->data)){error(call,DBUS ".Error.InvalidArgs","Invalid or oversized notification");return;}
        p->kind=1;
    }else if(!strcmp(method,"CloseNotification")&&sender_ok(sender)){
        p->kind=2;g_variant_get(params,"(u)",&p->data.replace);g_strlcpy(p->data.sender,sender,sizeof p->data.sender);
    }else{error(call,DBUS ".Error.UnknownMethod","Unsupported notification method");return;}
    p->call=g_object_ref(call);count++;
}
static const GDBusInterfaceVTable vt={.method_call=request};
static GVariant *name_call(const char *method,GVariant *args,const GVariantType *reply){
    return g_dbus_connection_call_sync(bus,DBUS,DBUS_PATH,DBUS,method,args,reply,G_DBUS_CALL_FLAGS_NO_AUTO_START,1000,NULL,NULL);
}
static void stop(void){
    if(object_id&&bus){g_dbus_connection_unregister_object(bus,object_id);object_id=0;}
    while(count){Pending *p=&pending[front];error(p->call,DBUS ".Error.Failed","Notifications stopped");g_object_unref(p->call);memset(p,0,sizeof *p);front=(front+1)%QUEUE;count--;}
    if(owned&&bus&&!g_dbus_connection_is_closed(bus)){GVariant *r=name_call("ReleaseName",g_variant_new("(s)",SERVICE),G_VARIANT_TYPE("(u)"));if(r)g_variant_unref(r);}
    owned=false;g_clear_pointer(&info,g_dbus_node_info_unref);g_clear_object(&bus);front=0;status=0;
}
int32_t sangui_shm_notice_enable(int32_t enabled){
    if(!enabled){stop();return 0;}
    if(owned&&!g_dbus_connection_is_closed(bus))return 1;
    stop();
    /* Explicitly enabled only; never cause a session bus autolaunch. */
    if(!g_getenv("DBUS_SESSION_BUS_ADDRESS"))return status=-1;
    bus=g_bus_get_sync(G_BUS_TYPE_SESSION,NULL,NULL);if(!bus)return status=-1;
    GVariant *r=name_call("NameHasOwner",g_variant_new("(s)",SERVICE),G_VARIANT_TYPE("(b)"));gboolean present=TRUE;
    if(!r){stop();return status=-1;}g_variant_get(r,"(b)",&present);g_variant_unref(r);
    if(present){stop();return status=-2;}
    info=g_dbus_node_info_new_for_xml(xml,NULL);if(!info){stop();return status=-1;}
    object_id=g_dbus_connection_register_object(bus,OBJ,info->interfaces[0],&vt,NULL,NULL,NULL);
    if(!object_id){stop();return status=-1;}
    /* DO_NOT_QUEUE=4, no ALLOW_REPLACEMENT or REPLACE_EXISTING. */
    r=name_call("RequestName",g_variant_new("(su)",SERVICE,4u),G_VARIANT_TYPE("(u)"));guint32 code=0;
    if(r){g_variant_get(r,"(u)",&code);g_variant_unref(r);}
    if(code!=1){stop();return status=code?-2:-1;}
    owned=true;return status=1;
}
int32_t sangui_shm_notice_status(void){if(owned&&g_dbus_connection_is_closed(bus)){stop();status=-1;}return status;}
int32_t sangui_shm_notice_next(void){return sangui_shm_notice_status()==1&&count?pending[front].kind:0;}
int32_t sangui_shm_notice_field(int32_t field,uint8_t *out,uint64_t cap){
    if(!count||!out||!cap)return 0;const NoticeWire *w=&pending[front].data;const char *s="";
    switch(field){case 0:s=w->sender;break;case 1:s=w->app;break;case 2:s=w->summary;break;case 3:s=w->body;break;case 12:s=w->app_key;break;default:
        if(field>=4&&field<4+2*w->action_count){int i=(field-4)/2;s=field%2?w->labels[i]:w->keys[i];}break;}
    size_t n=strlen(s);if(n>cap){n=(size_t)cap;while(n&&((unsigned char)s[n]&0xc0)==0x80)n--;}
    memcpy(out,s,n);return (int32_t)n;
}
uint32_t sangui_shm_notice_replace(void){return count?pending[front].data.replace:0;}
int32_t sangui_shm_notice_number(int32_t field){
    if(!count)return 0;NoticeWire *w=&pending[front].data;
    switch(field){case 0:return w->urgency;case 1:return w->timeout;case 2:return w->resident;case 3:return w->transient;case 4:return w->action_count;default:return 0;}
}
void sangui_shm_notice_finish(uint32_t id,int32_t accepted){
    if(!count)return;Pending *p=&pending[front];
    if(p->kind==1&&id&&accepted)g_dbus_method_invocation_return_value(p->call,g_variant_new("(u)",id));
    else if(p->kind==2&&accepted)g_dbus_method_invocation_return_value(p->call,NULL);
    else error(p->call,DBUS ".Error.InvalidArgs","Notification unavailable");
    g_object_unref(p->call);memset(p,0,sizeof *p);front=(front+1)%QUEUE;count--;
}
void sangui_shm_notice_signal(uint32_t id,int32_t reason,const uint8_t *sender,uint64_t sender_len,const uint8_t *key,uint64_t key_len){
    if(sangui_shm_notice_status()!=1||!id||!sender||sender_len>=256||!sender_len)return;
    char dest[256];memcpy(dest,sender,sender_len);dest[sender_len]=0;if(!sender_ok(dest)||strlen(dest)!=sender_len)return;
    if(reason>=1&&reason<=4){g_dbus_connection_emit_signal(bus,dest,OBJ,SERVICE,"NotificationClosed",g_variant_new("(uu)",id,(guint32)reason),NULL);}
    else if(!reason&&key&&key_len>0&&key_len<128){char action[128];memcpy(action,key,key_len);action[key_len]=0;
        if(strlen(action)!=key_len||!g_utf8_validate(action,-1,NULL)||!valid_key(action))return;
        g_dbus_connection_emit_signal(bus,dest,OBJ,SERVICE,"ActionInvoked",g_variant_new("(us)",id,action),NULL);
    }
}


// Only opaque per-app identity keys, never message text, are stored.
#define MUTE_BYTES (128u*65u)
static bool mute_data_valid(const uint8_t *text,size_t len){
    if(len>MUTE_BYTES||len%65!=0||(!text&&len))return false;
    for(size_t i=0;i<len;i++){
        uint8_t c=text[i];
        if(i%65==64){if(c!='\n')return false;}
        else if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;
    }
    return true;
}
static char *mute_path(void){return g_build_filename(g_get_user_config_dir(),"sangui","notification-mutes",NULL);}
int32_t sangui_shm_notice_mutes_read(uint8_t *out,uint64_t cap){
    if(!out||cap<MUTE_BYTES)return -1;
    char *path=mute_path();int fd=g_open(path,O_RDONLY|O_NOFOLLOW|O_NONBLOCK,0);g_free(path);
    if(fd<0)return errno==ENOENT?0:-1;
    struct stat st;if(fstat(fd,&st)!=0||!S_ISREG(st.st_mode)||st.st_size>MUTE_BYTES){close(fd);return -1;}
    size_t len=0;uint8_t extra;
    while(len<MUTE_BYTES){
        ssize_t n=read(fd,out+len,MUTE_BYTES-len);
        if(n<0){if(errno==EINTR)continue;close(fd);return -1;}if(n==0)break;len+=(size_t)n;
    }
    ssize_t tail=0;if(len==MUTE_BYTES){do{tail=read(fd,&extra,1);}while(tail<0&&errno==EINTR);}
    close(fd);return tail==0&&mute_data_valid(out,len)?(int32_t)len:-1;
}
int32_t sangui_shm_notice_mutes_write(const uint8_t *text,uint64_t len){
    if(len>MUTE_BYTES||!mute_data_valid(text,(size_t)len))return -1;
    char *path=mute_path(),*dir=g_path_get_dirname(path);
    gboolean ok=g_mkdir_with_parents(dir,0700)==0&&g_file_set_contents_full(path,len?(const char*)text:"",(gssize)len,G_FILE_SET_CONTENTS_CONSISTENT|G_FILE_SET_CONTENTS_DURABLE,0600,NULL);
    g_free(dir);g_free(path);return ok?0:-1;
}


// Observe logind only while the user has enabled the notification service.
// Missing owner/session/property, inactive session or invalidated state is private.
#define LOGIN "org.freedesktop.login1"
#define LOGIN_PATH "/org/freedesktop/login1"
#define LOGIN_SESSION LOGIN ".Session"
static GDBusProxy *login_session;
static bool login_signal_locked,login_owner_invalidated,local_lock;
bool notice_privacy_allowed(bool owner,bool active_known,bool active,bool lock_known,bool locked,bool signal_locked,bool local){
    return owner&&active_known&&active&&lock_known&&!locked&&!signal_locked&&!local;
}
static void login_signal(GDBusProxy*p,gchar*sender,gchar*name,GVariant*params,gpointer data){
    (void)p;(void)sender;(void)params;(void)data;
    if(!strcmp(name,"Lock"))login_signal_locked=true;
    else if(!strcmp(name,"Unlock"))login_signal_locked=false;
}
static void login_owner_changed(GObject *obj,GParamSpec*prop,gpointer data){
    (void)obj;(void)prop;(void)data;
    // An owner replacement destroys the observation's trust, requiring re-enable.
    login_owner_invalidated=true;
}
void sangui_shm_notice_privacy_stop(void){g_clear_object(&login_session);login_signal_locked=false;login_owner_invalidated=false;}
int32_t sangui_shm_notice_privacy_start(void){
    sangui_shm_notice_privacy_stop();
    GDBusConnection *system=g_bus_get_sync(G_BUS_TYPE_SYSTEM,NULL,NULL);
    if(!system)return -1;
    GVariant *r=g_dbus_connection_call_sync(system,LOGIN,LOGIN_PATH,LOGIN ".Manager","GetSessionByPID",g_variant_new("(u)",(guint32)getpid()),G_VARIANT_TYPE("(o)"),G_DBUS_CALL_FLAGS_NO_AUTO_START,1000,NULL,NULL);
    if(!r){g_object_unref(system);return -1;}
    const char*path;g_variant_get(r,"(&o)",&path);
    login_session=g_dbus_proxy_new_sync(system,G_DBUS_PROXY_FLAGS_DO_NOT_AUTO_START,NULL,LOGIN,path,LOGIN_SESSION,NULL,NULL);
    g_variant_unref(r);g_object_unref(system);
    if(!login_session)return -1;
    g_signal_connect(login_session,"g-signal",G_CALLBACK(login_signal),NULL);
    g_signal_connect(login_session,"notify::g-name-owner",G_CALLBACK(login_owner_changed),NULL);
    return 0;
}
int32_t sangui_shm_notice_privacy_unlocked(void){
    if(!login_session)return 0;
    gchar*owner=g_dbus_proxy_get_name_owner(login_session);
    GVariant*a=g_dbus_proxy_get_cached_property(login_session,"Active");
    GVariant*l=g_dbus_proxy_get_cached_property(login_session,"LockedHint");
    bool ak=a&&g_variant_is_of_type(a,G_VARIANT_TYPE_BOOLEAN),lk=l&&g_variant_is_of_type(l,G_VARIANT_TYPE_BOOLEAN);
    bool ok=notice_privacy_allowed(owner!=NULL&&!login_owner_invalidated,ak,ak&&g_variant_get_boolean(a),lk,lk&&g_variant_get_boolean(l),login_signal_locked,local_lock);
    g_free(owner);if(a)g_variant_unref(a);if(l)g_variant_unref(l);return ok;
}
void sangui_notice_local_lock(bool locked){local_lock=locked;}

// Drain bounded ready default-context events before any pointer action, even
// when a Wayland frame was already pending; never spin or dispatch while off.
void sangui_shm_notice_dispatch(void){
    if(sangui_shm_notice_status()!=1)return;
    for(int i=0;i<8&&g_main_context_pending(NULL);i++)g_main_context_iteration(NULL,FALSE);
}
