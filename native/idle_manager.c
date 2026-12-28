#define _GNU_SOURCE
#include "idle_manager.h"
#include "idle_engine.h"
#include "config.h"
#include "ipc.h"
#include "lock_bridge.h"
#include "control_center.h"
#include "ext-idle-notify-v1-client-protocol.h"
#include <gio/gio.h>
#include <wayland-client.h>
#include <errno.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define UP "org.freedesktop.UPower"
#define UP_PATH "/org/freedesktop/UPower"
#define LOG "org.freedesktop.login1"
#define LOG_PATH "/org/freedesktop/login1"
#define LOG_IF "org.freedesktop.login1.Manager"
extern int32_t sangui_shm_idle_timeout(int32_t,int32_t,int32_t,int32_t,int32_t);
static struct {
 struct wl_display *display;struct wl_registry *registry;struct wl_seat *seat;struct ext_idle_notifier_v1 *notifier;
 struct ext_idle_notification_v1 *timer[3];uint32_t seat_id,notifier_id;bool ambiguous,broken,resumed;
 GDBusConnection *bus;guint power_sub,owner_sub,log_sub;
 int cfg[7],source,status;bool configured,power_dirty,gate_dirty,caffeine;
 uint64_t power_due;
 struct idle_engine engine;
} I={.source=-1};
static uint64_t now_ms(void){struct timespec t;if(clock_gettime(CLOCK_MONOTONIC,&t))return 0;return (uint64_t)t.tv_sec*1000+t.tv_nsec/1000000;}
static GVariant*call(const char*name,const char*path,const char*iface,const char*method,GVariant*params,const GVariantType*reply){
 return I.bus&&!g_dbus_connection_is_closed(I.bus)?g_dbus_connection_call_sync(I.bus,name,path,iface,method,params,reply,G_DBUS_CALL_FLAGS_NO_AUTO_START,500,NULL,NULL):NULL;
}
static int property_bool(const char*name,const char*path,const char*iface,const char*property){
 GVariant*r=call(name,path,"org.freedesktop.DBus.Properties","Get",g_variant_new("(ss)",iface,property),G_VARIANT_TYPE("(v)"));
 if(!r)return -1;GVariant*v=NULL;g_variant_get(r,"(v)",&v);
 int result=v&&g_variant_is_of_type(v,G_VARIANT_TYPE_BOOLEAN)?g_variant_get_boolean(v):-1;
 if(v)g_variant_unref(v);g_variant_unref(r);return result;
}
static int power_source(void){return property_bool(UP,UP_PATH,UP,"OnBattery");}
static bool active_session(void){
 GVariant*r=call(LOG,LOG_PATH,LOG_IF,"GetSessionByPID",g_variant_new("(u)",(guint32)getpid()),G_VARIANT_TYPE("(o)"));
 if(!r)return false;const char*path;g_variant_get(r,"(&o)",&path);
 bool active=property_bool(LOG,path,"org.freedesktop.login1.Session","Active")==1&&property_bool(LOG,path,"org.freedesktop.login1.Session","Remote")==0;
 g_variant_unref(r);return active;
}
static bool caffeine_on(void){int state[CC_FIELDS];sangui_shm_cc_snapshot(state,CC_FIELDS);return state[CC_CAFFEINE]==1;}
static bool blocked(void){
 if(caffeine_on())return true;
 GVariant*r=call(LOG,LOG_PATH,LOG_IF,"ListInhibitors",NULL,G_VARIANT_TYPE("(a(ssssuu))"));
 if(!r)return true;GVariant*list=g_variant_get_child_value(r,0);GVariantIter iter;g_variant_iter_init(&iter,list);
 const char*what,*who,*why,*mode;guint32 uid,pid;bool inhibit=false;
 while(g_variant_iter_next(&iter,"(&s&s&s&suu)",&what,&who,&why,&mode,&uid,&pid)){
   (void)who;(void)why;(void)uid;(void)pid;
   if(strcmp(mode,"block")&&strcmp(mode,"block-weak"))continue;
   char**parts=g_strsplit(what,":",-1);
   for(int i=0;parts[i];i++)if(!strcmp(parts[i],"idle")||!strcmp(parts[i],"sleep"))inhibit=true;
   g_strfreev(parts);if(inhibit)break;
 }
 g_variant_unref(list);g_variant_unref(r);return inhibit;
}
static int dispatch(void*data,int action){
 (void)data;
 if(action==IDLE_DISPLAY_ON)return ipc_idle_dpms(1);
 if(!ipc_idle_supported())return -1;
 if(action==IDLE_LOCK)return sangui_lock_launch_observed();
 if(!sangui_lock_confirmed())return -1;
 if(action==IDLE_DISPLAY_OFF)return ipc_idle_dpms(0);
 if(action==IDLE_SUSPEND){
   GVariant*r=call(LOG,LOG_PATH,LOG_IF,"CanSuspend",NULL,G_VARIANT_TYPE("(s)"));
   if(!r)return -1;const char*answer;g_variant_get(r,"(&s)",&answer);bool allowed=!strcmp(answer,"yes");g_variant_unref(r);
   if(!allowed||!ipc_idle_supported()||!sangui_lock_confirmed())return -1;
   r=call(LOG,LOG_PATH,LOG_IF,"Suspend",g_variant_new("(b)",FALSE),G_VARIANT_TYPE("()"));
   if(!r)return -1;g_variant_unref(r);return 0;
 }
 return -1;
}
static void idled(void*d,struct ext_idle_notification_v1*n){(void)n;int index=(int)(intptr_t)d;idle_engine_idled(&I.engine,index);}
static void resumed(void*d,struct ext_idle_notification_v1*n){(void)d;(void)n;I.resumed=true;}
static const struct ext_idle_notification_v1_listener notification_listener={.idled=idled,.resumed=resumed};
static void destroy_timers(void){for(int i=0;i<3;i++){if(I.timer[i])ext_idle_notification_v1_destroy(I.timer[i]);I.timer[i]=NULL;}}
static void rearm(void){
 idle_engine_resumed(&I.engine,now_ms(),dispatch,NULL);destroy_timers();I.resumed=false;
 if(!I.display||!I.notifier||!I.seat||I.ambiguous||I.broken||I.source<0||I.caffeine)return;
 for(int i=0;i<3;i++){
   int seconds=sangui_shm_idle_timeout(I.cfg[0],I.source,i,I.cfg[i+1],I.cfg[i+4]);
   if(!seconds)continue;
   I.timer[i]=ext_idle_notifier_v1_get_idle_notification(I.notifier,(uint32_t)seconds*1000,I.seat);
   if(!I.timer[i]||ext_idle_notification_v1_add_listener(I.timer[i],&notification_listener,(void*)(intptr_t)i)<0){I.broken=true;destroy_timers();break;}
 }
}
static void global(void*d,struct wl_registry*r,uint32_t name,const char*iface,uint32_t version){
 (void)d;
 if(!strcmp(iface,"ext_idle_notifier_v1")&&!I.notifier&&version>=1){I.notifier=wl_registry_bind(r,name,&ext_idle_notifier_v1_interface,1);I.notifier_id=name;}
 else if(!strcmp(iface,"wl_seat")){
   if(I.seat){I.ambiguous=true;I.broken=true;return;}
   I.seat=wl_registry_bind(r,name,&wl_seat_interface,1);I.seat_id=name;
 }
}
static void removed(void*d,struct wl_registry*r,uint32_t name){(void)d;(void)r;if(name==I.notifier_id||name==I.seat_id)I.broken=true;}
static const struct wl_registry_listener registry_listener={.global=global,.global_remove=removed};
static void change(GDBusConnection*b,const gchar*sender,const gchar*path,const gchar*iface,const gchar*signal,GVariant*params,gpointer data){
 (void)b;(void)sender;(void)path;(void)iface;(void)signal;(void)params;
 if((intptr_t)data==1)I.power_dirty=true;else I.gate_dirty=true;
}
static void close_adapter(void){
 idle_engine_resumed(&I.engine,now_ms(),dispatch,NULL);destroy_timers();
 if(I.notifier)ext_idle_notifier_v1_destroy(I.notifier);if(I.seat)wl_seat_destroy(I.seat);if(I.registry)wl_registry_destroy(I.registry);if(I.display)wl_display_disconnect(I.display);
 I.notifier=NULL;I.seat=NULL;I.registry=NULL;I.display=NULL;I.notifier_id=I.seat_id=0;
 if(I.bus){if(I.power_sub)g_dbus_connection_signal_unsubscribe(I.bus,I.power_sub);if(I.owner_sub)g_dbus_connection_signal_unsubscribe(I.bus,I.owner_sub);if(I.log_sub)g_dbus_connection_signal_unsubscribe(I.bus,I.log_sub);g_clear_object(&I.bus);}
 I.power_sub=I.owner_sub=I.log_sub=0;I.source=-1;I.broken=I.ambiguous=I.resumed=false;
}
void idle_manager_close(void){close_adapter();I.configured=false;I.status=0;}
bool idle_manager_active(void){return I.display!=NULL;}
int idle_manager_status(void){return I.status;}
static void open_adapter(void){
 if(!ipc_idle_supported()){I.status=-1;return;}
 I.bus=g_bus_get_sync(G_BUS_TYPE_SYSTEM,NULL,NULL);if(!I.bus){I.status=-1;return;}
 I.display=wl_display_connect(NULL);if(!I.display){close_adapter();I.status=-1;return;}
 I.registry=wl_display_get_registry(I.display);
 if(!I.registry||wl_registry_add_listener(I.registry,&registry_listener,NULL)<0||wl_display_roundtrip(I.display)<0||!I.notifier||!I.seat||I.broken){close_adapter();I.status=-1;return;}
 I.power_sub=g_dbus_connection_signal_subscribe(I.bus,UP,"org.freedesktop.DBus.Properties","PropertiesChanged",UP_PATH,UP,G_DBUS_SIGNAL_FLAGS_NONE,change,(void*)1,NULL);
 I.owner_sub=g_dbus_connection_signal_subscribe(I.bus,"org.freedesktop.DBus","org.freedesktop.DBus","NameOwnerChanged","/org/freedesktop/DBus",UP,G_DBUS_SIGNAL_FLAGS_NONE,change,(void*)1,NULL);
 I.log_sub=g_dbus_connection_signal_subscribe(I.bus,LOG,"org.freedesktop.DBus.Properties","PropertiesChanged",LOG_PATH,LOG_IF,G_DBUS_SIGNAL_FLAGS_NONE,change,NULL,NULL);
 I.source=power_source();I.caffeine=caffeine_on();I.power_due=now_ms()+30000;I.power_dirty=I.gate_dirty=false;
 rearm();I.status=I.source<0?-2:I.caffeine?3:I.source+1;
}
static void step(void){
 idle_engine_restore_tick(&I.engine,now_ms(),dispatch,NULL);
 if(!I.display)return;if(I.broken||!ipc_idle_supported()||g_dbus_connection_is_closed(I.bus)){close_adapter();I.status=-1;return;}
 uint64_t now=now_ms();bool caffeine=caffeine_on();
 if(I.power_dirty||now>=I.power_due){
   I.power_dirty=false;I.power_due=now+30000;int source=power_source();
   if(source!=I.source){I.source=source;rearm();}
 }
 if(caffeine!=I.caffeine){I.caffeine=caffeine;rearm();}
 if(I.resumed){I.resumed=false;idle_engine_resumed(&I.engine,now_ms(),dispatch,NULL);}
 I.status=I.source<0?-2:I.caffeine?3:I.source+1;
 if(I.source<0||I.caffeine)return;
 bool pending=idle_engine_pending(&I.engine);
 bool confirmed=sangui_lock_confirmed();
 if(!pending&&!I.engine.screen_off)return;
 /* Restore our own display-off state promptly if the lock ends or an inhibitor begins. */
 if(!pending&&!I.gate_dirty&&confirmed)return;
 I.gate_dirty=false;
 if(pending){int current=power_source();if(current!=I.source){I.source=current;rearm();return;}}
 struct idle_gate gate={.enabled=I.cfg[0],.ready=I.notifier&&I.seat&&!I.ambiguous,.active=active_session(),.blocked=blocked(),.confirmed=confirmed};
 idle_engine_tick(&I.engine,gate,now,dispatch,NULL);
}
void idle_manager_sync(void){
 idle_engine_restore_tick(&I.engine,now_ms(),dispatch,NULL);
 int config[7];for(int i=0;i<7;i++)config[i]=cfg_idle_setting(i);
 if(!I.configured||memcmp(config,I.cfg,sizeof config)){
   close_adapter();memcpy(I.cfg,config,sizeof config);I.configured=true;I.status=0;
   if(I.cfg[0])open_adapter();
 }
 if(!I.display)return;
 if(wl_display_dispatch_pending(I.display)<0){close_adapter();I.status=-1;return;}
 /* Drain the actual Wayland fd before evaluating due actions. */
 struct pollfd fd={.fd=wl_display_get_fd(I.display),.events=POLLIN};
 if(poll(&fd,1,0)>0){
   if(fd.revents&(POLLERR|POLLHUP|POLLNVAL)||((fd.revents&POLLIN)&&wl_display_dispatch(I.display)<0)){close_adapter();I.status=-1;return;}
 }
 step();
}
static void sooner(int*timeout,uint64_t ms){int t=ms>2147483647u?2147483647:(int)ms;if(*timeout<0||t<*timeout)*timeout=t;}
static void restore_timeout(int*timeout){
 uint64_t restore=idle_engine_restore_due(&I.engine),now=now_ms();
 if(restore!=UINT64_MAX)sooner(timeout,restore>now?restore-now:0);
}
int idle_manager_poll(struct pollfd*fds,int*timeout){
 restore_timeout(timeout);
 if(!I.display)return 0;int n=0;short events=POLLIN;
 if(wl_display_flush(I.display)<0){if(errno!=EAGAIN){close_adapter();I.status=-1;restore_timeout(timeout);return 0;}events|=POLLOUT;}
 fds[n++]=(struct pollfd){.fd=wl_display_get_fd(I.display),.events=events};
 int fd=sangui_lock_observer_fd();if(fd>=0)fds[n++]=(struct pollfd){.fd=fd,.events=POLLIN};
 uint64_t now=now_ms();sooner(timeout,I.power_due>now?I.power_due-now:0);
 if(idle_engine_pending(&I.engine))sooner(timeout,100);
 return n;
}
void idle_manager_after_poll(const struct pollfd*fds,int n){
 if(!I.display||n<1)return;
 if(fds[0].revents&(POLLERR|POLLHUP|POLLNVAL)||((fds[0].revents&POLLIN)&&wl_display_dispatch(I.display)<0)){close_adapter();I.status=-1;return;}
 step();
}
