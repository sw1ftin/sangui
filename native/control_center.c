#define _POSIX_C_SOURCE 200809L
#include "control_center.h"
#include "audio_mixer.h"
#include "connections.h"
#include "service_policy.h"
#include <gio/gio.h>
#include <gio/gunixfdlist.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define UP "org.freedesktop.UPower"
#define UP_PATH "/org/freedesktop/UPower/devices/DisplayDevice"
#define UP_IF "org.freedesktop.UPower.Device"
#define NM "org.freedesktop.NetworkManager"
#define NM_PATH "/org/freedesktop/NetworkManager"
#define BT "org.bluez"
#define LOG "org.freedesktop.login1"
#define LOG_PATH "/org/freedesktop/login1"
#define LOG_IF LOG ".Manager"
static GDBusConnection *bus;
static guint signals[3];
static int mask, inhibitor=-1;
static int values[CC_FIELDS]={-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};
static uint32_t revision;
static int64_t battery_time=-1;
static int network_type=-1;
static char *bt_path, *backlight;
static GFileMonitor *backlight_monitor;
static GSubprocess *audio_events;
static GDataInputStream *audio_stream;
static GCancellable *audio_cancel;
static unsigned audio_generation;
static guint audio_debounce;

static void put(int field,int value) {
    if(values[field]!=value) { values[field]=value; revision++; }
}
static GVariant *call(const char *name,const char *path,const char *iface,const char *method,GVariant *args,const GVariantType *type) {
    if(!bus) return NULL;
    return g_dbus_connection_call_sync(bus,name,path,iface,method,args,type,
        G_DBUS_CALL_FLAGS_NO_AUTO_START,500,NULL,NULL);
}
static void put_battery_time(int64_t value){if(battery_time!=value){battery_time=value;revision++;}}
static void put_network_type(int value){if(network_type!=value){network_type=value;revision++;}}
static GVariant *properties(const char *name,const char *path,const char *iface){
    GVariant*r=call(name,path,"org.freedesktop.DBus.Properties","GetAll",g_variant_new("(s)",iface),G_VARIANT_TYPE("(a{sv})"));
    if(!r)return NULL;
    GVariant*d=g_variant_get_child_value(r,0);g_variant_unref(r);
    if(g_variant_get_size(d)>1024*1024){g_variant_unref(d);return NULL;}
    return d;
}
static GVariant *property(const char *name,const char *path,const char *iface,const char *key) {
    GVariant *r=call(name,path,"org.freedesktop.DBus.Properties","Get",g_variant_new("(ss)",iface,key),G_VARIANT_TYPE("(v)"));
    if(!r) return NULL;
    GVariant *outer=g_variant_get_child_value(r,0);
    GVariant *v=g_variant_get_variant(outer);
    g_variant_unref(outer);g_variant_unref(r);return v;
}
static int set_prop(const char *name,const char *path,const char *iface,const char *key,GVariant *v) {
    GVariant *r=call(name,path,"org.freedesktop.DBus.Properties","Set",g_variant_new("(ssv)",iface,key,v),G_VARIANT_TYPE("()"));
    if(!r)return -1;
    g_variant_unref(r);return 0;
}
static const char *profiles[]={"power-saver","balanced","performance"};
static void power(void) {
    GVariant*d=properties(UP,UP_PATH,UP_IF);gboolean present=FALSE;double percent=-1;guint32 state=0,type=0;gint64 time=0;
    if(d&&g_variant_lookup(d,"IsPresent","b",&present)&&present){
        g_variant_lookup(d,"Percentage","d",&percent);g_variant_lookup(d,"State","u",&state);g_variant_lookup(d,"Type","u",&type);
        // UPower reports seconds, 0 unknown; only battery state-appropriate values are presented.
        if(type==2&&(state==1||state==2))g_variant_lookup(d,state==1?"TimeToFull":"TimeToEmpty","x",&time);
    }
    put(CC_BATTERY,percent>=0&&percent<=100?(int)(percent+0.5):-1);
    put(CC_CHARGING,state>=1&&state<=6?(int)state:-1);
    put_battery_time(time>0&&time<=INT32_MAX?time:-1);
    if(d)g_variant_unref(d);
    const char *name="org.freedesktop.UPower.PowerProfiles",*path="/org/freedesktop/UPower/PowerProfiles";
    d=properties(name,path,name);
    if(!d){name="net.hadess.PowerProfiles";path="/net/hadess/PowerProfiles";d=properties(name,path,name);}
    int p=-1,flags=0;const char*active=NULL;
    if(d&&g_variant_lookup(d,"ActiveProfile","&s",&active))for(int i=0;i<3;i++)if(!strcmp(active,profiles[i]))p=i;
    GVariant*v=d?g_variant_lookup_value(d,"Profiles",G_VARIANT_TYPE("aa{sv}")):NULL;
    if(v){
        GVariantIter iter;GVariant*entry;g_variant_iter_init(&iter,v);
        while((entry=g_variant_iter_next_value(&iter))){
            const char*label=NULL;if(g_variant_lookup(entry,"Profile","&s",&label))for(int i=0;i<3;i++)if(!strcmp(label,profiles[i]))flags|=1<<i;
            g_variant_unref(entry);
        }
        g_variant_unref(v);
    }
    put(CC_PROFILE,p);put(CC_PROFILES,flags?flags:-1);
    if(d)g_variant_unref(d);
}
static void wifi(void) {
    GVariant*d=properties(NM,NM_PATH,NM);gboolean hw=FALSE,enabled=FALSE;
    int radio=d&&g_variant_lookup(d,"WirelessHardwareEnabled","b",&hw)&&hw&&g_variant_lookup(d,"WirelessEnabled","b",&enabled)?!!enabled:-1;
    const char*kind=NULL;int primary=-1;
    if(d&&g_variant_lookup(d,"PrimaryConnectionType","&s",&kind))
        primary=!strcmp(kind,"802-3-ethernet")?1:!strcmp(kind,"802-11-wireless")?2:0;
    put(CC_WIFI,radio);put_network_type(primary);if(d)g_variant_unref(d);
}
static void bluetooth(void) {
    g_clear_pointer(&bt_path,g_free);
    GVariant *r=call(BT,"/","org.freedesktop.DBus.ObjectManager","GetManagedObjects",NULL,G_VARIANT_TYPE("(a{oa{sa{sv}}})"));
    if(r) {
        GVariantIter *objects;const char *path;GVariant *interfaces;
        g_variant_get(r,"(a{oa{sa{sv}}})",&objects);
        while(g_variant_iter_next(objects,"{&o@a{sa{sv}}}",&path,&interfaces)) {
            GVariant *adapter=g_variant_lookup_value(interfaces,"org.bluez.Adapter1",G_VARIANT_TYPE("a{sv}"));
            gboolean powered;
            if(adapter&&g_variant_lookup(adapter,"Powered","b",&powered)) {
                if(!bt_path||strcmp(path,bt_path)<0) {g_free(bt_path);bt_path=g_strdup(path);put(CC_BLUETOOTH,powered);}
            }
            if(adapter)g_variant_unref(adapter);
            g_variant_unref(interfaces);
        }
        g_variant_iter_free(objects);g_variant_unref(r);
    }
    if(!bt_path)put(CC_BLUETOOTH,-1);
}
/* Small, bounded no-shell command for optional local tools. Never invoked periodically. */
static int command(const char *const *argv,char *out,size_t cap) {
    char *program=g_find_program_in_path(argv[0]);
    if(!program)return -1;
    int fd[2];if(pipe(fd)<0){g_free(program);return -1;}
    posix_spawn_file_actions_t actions;
    if(posix_spawn_file_actions_init(&actions)!=0){close(fd[0]);close(fd[1]);g_free(program);return -1;}
    posix_spawn_file_actions_adddup2(&actions,fd[1],STDOUT_FILENO);
    posix_spawn_file_actions_addopen(&actions,STDERR_FILENO,"/dev/null",O_WRONLY,0);
    posix_spawn_file_actions_addclose(&actions,fd[0]);posix_spawn_file_actions_addclose(&actions,fd[1]);
    pid_t pid;extern char **environ;
    int err=posix_spawn(&pid,program,&actions,NULL,(char *const*)argv,environ);
    posix_spawn_file_actions_destroy(&actions);close(fd[1]);g_free(program);
    if(err){close(fd[0]);return -1;}
    fcntl(fd[0],F_SETFL,O_NONBLOCK);
    gint64 end=g_get_monotonic_time()+600000;
    size_t n=0;int status=0,finished=0;
    while(g_get_monotonic_time()<end) {
        char buf[128];ssize_t got=read(fd[0],buf,sizeof buf);
        if(got>0&&out&&cap>0){size_t copy=(size_t)got<cap-1-n?(size_t)got:cap-1-n;memcpy(out+n,buf,copy);n+=copy;}
        if(waitpid(pid,&status,WNOHANG)==pid){finished=1;while((got=read(fd[0],buf,sizeof buf))>0&&out&&cap>0){size_t copy=(size_t)got<cap-1-n?(size_t)got:cap-1-n;memcpy(out+n,buf,copy);n+=copy;}break;}
        struct pollfd pollfd={fd[0],POLLIN,0};poll(&pollfd,1,20);
    }
    if(!finished){kill(pid,SIGKILL);while(waitpid(pid,&status,0)<0&&errno==EINTR){}}
    close(fd[0]);if(out&&cap)out[n]=0;
    return finished&&WIFEXITED(status)&&WEXITSTATUS(status)==0?0:-1;
}
static void audio(void) {
    char s[128];const char *const args[]={"wpctl","get-volume","@DEFAULT_AUDIO_SINK@",NULL};
    double n;
    if(command(args,s,sizeof s)||sscanf(s,"Volume: %lf",&n)!=1||!(n>=0&&n<=10)) {put(CC_AUDIO,-1);put(CC_MUTE,-1);return;}
    put(CC_AUDIO,n>1?100:(int)(n*100+0.5));put(CC_MUTE,strstr(s,"[MUTED]")!=NULL);
}
static gboolean audio_event_refresh(gpointer user) {
    (void)user;audio_debounce=0;if(mask&CC_AUDIO_MASK){audio();sangui_shm_mixer_refresh();}return G_SOURCE_REMOVE;
}
static void audio_read(GObject *source,GAsyncResult *r,gpointer user) {
    unsigned gen=GPOINTER_TO_UINT(user);gsize len=0;GError *error=NULL;
    char *line=g_data_input_stream_read_line_finish(G_DATA_INPUT_STREAM(source),r,&len,&error);
    if(gen==audio_generation&&audio_stream) {
        if(line) {
            if((strstr(line,"sink")||strstr(line,"source")||strstr(line,"server"))&&!audio_debounce)audio_debounce=g_timeout_add(100,audio_event_refresh,NULL);
            g_data_input_stream_read_line_async(audio_stream,G_PRIORITY_DEFAULT,audio_cancel,audio_read,user);
        } else {put(CC_AUDIO,-1);put(CC_MUTE,-1);}
    }
    g_free(line);g_clear_error(&error);
}
static void audio_start(void) {
    const char *argv[]={"pactl","subscribe",NULL};
    char *p=g_find_program_in_path("pactl");if(!p)return;g_free(p);
    audio_events=g_subprocess_newv(argv,G_SUBPROCESS_FLAGS_STDOUT_PIPE|G_SUBPROCESS_FLAGS_STDERR_SILENCE,NULL);
    if(!audio_events)return;
    audio_generation++;audio_cancel=g_cancellable_new();
    audio_stream=g_data_input_stream_new(g_subprocess_get_stdout_pipe(audio_events));
    g_data_input_stream_read_line_async(audio_stream,G_PRIORITY_DEFAULT,audio_cancel,audio_read,GUINT_TO_POINTER(audio_generation));
}
static void audio_stop(void) {
    audio_generation++;
    if(audio_debounce){g_source_remove(audio_debounce);audio_debounce=0;}
    if(audio_cancel)g_cancellable_cancel(audio_cancel);
    if(audio_events)g_subprocess_force_exit(audio_events);
    g_clear_object(&audio_stream);g_clear_object(&audio_cancel);g_clear_object(&audio_events);
}
static long read_number(const char *dir,const char *file) {
    if(!dir)return -1;
    char *path=g_build_filename(dir,file,NULL), *text=NULL;
    long n=-1;if(g_file_get_contents(path,&text,NULL,NULL)) {char *end;errno=0;long v=strtol(text,&end,10);if(!errno&&end!=text&&v>=0)n=v;}
    g_free(path);g_free(text);return n;
}
static void brightness(void) {
    long max=read_number(backlight,"max_brightness"), current=read_number(backlight,"brightness");
    put(CC_BRIGHTNESS,max>0&&current>=0&&current<=max?(int)(100.0*current/max+0.5):-1);
}
static void backlight_change(GFileMonitor *m,GFile *f,GFile *other,GFileMonitorEvent ev,gpointer user) {
    (void)m;(void)f;(void)other;(void)ev;(void)user;brightness();
}
static void brightness_start(void) {
    GDir *dir=g_dir_open("/sys/class/backlight",0,NULL);
    if(dir){const char *n;while((n=g_dir_read_name(dir))) {
        char *path=g_build_filename("/sys/class/backlight",n,NULL);
        if(read_number(path,"max_brightness")>0&&(!backlight||strcmp(path,backlight)<0)){g_free(backlight);backlight=path;}else g_free(path);
    }g_dir_close(dir);}
    if(backlight){char *path=g_build_filename(backlight,"brightness",NULL);GFile *file=g_file_new_for_path(path);backlight_monitor=g_file_monitor_file(file,0,NULL,NULL);
        if(backlight_monitor)g_signal_connect(backlight_monitor,"changed",G_CALLBACK(backlight_change),NULL);
        g_object_unref(file);g_free(path);}
}
static void brightness_stop(void) {
    if(backlight_monitor)g_file_monitor_cancel(backlight_monitor);
    g_clear_object(&backlight_monitor);g_clear_pointer(&backlight,g_free);
}
static int caffeine_available(void) {
    GVariant *r=call("org.freedesktop.DBus","/org/freedesktop/DBus","org.freedesktop.DBus","NameHasOwner",g_variant_new("(s)",LOG),G_VARIANT_TYPE("(b)"));
    gboolean has=FALSE;if(r){g_variant_get(r,"(b)",&has);g_variant_unref(r);}
    return has;
}
static void caffeine_off(void) {
    if(inhibitor>=0){close(inhibitor);inhibitor=-1;}
    put(CC_CAFFEINE,(mask&CC_CAFFEINE_MASK)&&caffeine_available()?0:-1);
}
static int caffeine_on(void) {
    if(!bus)return -1;
    if(inhibitor>=0)return 0;
    GUnixFDList *list=NULL;
    GVariant *r=g_dbus_connection_call_with_unix_fd_list_sync(bus,LOG,LOG_PATH,LOG_IF,"Inhibit",g_variant_new("(ssss)","idle:sleep","Sangui","User-enabled caffeine","block"),G_VARIANT_TYPE("(h)"),G_DBUS_CALL_FLAGS_NO_AUTO_START,500,NULL,&list,NULL,NULL);
    if(!r||!list){if(r)g_variant_unref(r);g_clear_object(&list);return -1;}
    gint handle;g_variant_get(r,"(h)",&handle);inhibitor=g_unix_fd_list_get(list,handle,NULL);
    g_variant_unref(r);g_object_unref(list);
    if(inhibitor<0)return -1;
    put(CC_CAFFEINE,1);return 0;
}
void sangui_shm_cc_refresh(int wanted) {
    wanted&=mask;
    if(wanted&CC_POWER_MASK)power();
    if(wanted&CC_WIFI_MASK)wifi();
    if(wanted&CC_BT_MASK)bluetooth();
    if(wanted&CC_AUDIO_MASK)audio();
    if(wanted&CC_BRIGHTNESS_MASK)brightness();
}
static void signal_change(GDBusConnection *c,const gchar *sender,const gchar *path,const gchar *iface,const gchar *signal,GVariant *params,gpointer user) {
    (void)c;(void)sender;(void)iface;(void)user;
    if(!strcmp(signal,"NameOwnerChanged")){
        const char *name,*old,*new_owner;g_variant_get(params,"(&s&s&s)",&name,&old,&new_owner);(void)old;
        if(!strcmp(name,UP)||!strcmp(name,"net.hadess.PowerProfiles")||!strcmp(name,"org.freedesktop.UPower.PowerProfiles"))sangui_shm_cc_refresh(CC_POWER_MASK);
        else if(!strcmp(name,NM)){sangui_shm_cc_refresh(CC_WIFI_MASK);sangui_shm_conn_event(0);}
        else if(!strcmp(name,BT)){sangui_shm_cc_refresh(CC_BT_MASK);sangui_shm_conn_event(1);}
        else if(!strcmp(name,LOG)&&(mask&CC_CAFFEINE_MASK)){if(!*new_owner)caffeine_off();else if(inhibitor<0)put(CC_CAFFEINE,0);}
    } else if(path&&g_str_has_prefix(path,"/org/freedesktop/UPower"))sangui_shm_cc_refresh(CC_POWER_MASK);
    else if(path&&g_str_has_prefix(path,"/net/hadess/PowerProfiles"))sangui_shm_cc_refresh(CC_POWER_MASK);
    else if(path&&g_str_has_prefix(path,NM_PATH)){if(!strcmp(path,NM_PATH))sangui_shm_cc_refresh(CC_WIFI_MASK);sangui_shm_conn_event(0);}
    else if(path&&g_str_has_prefix(path,"/org/bluez")){if(!strstr(path,"/dev_"))sangui_shm_cc_refresh(CC_BT_MASK);sangui_shm_conn_event(1);}
    else if(!strcmp(signal,"InterfacesAdded")||!strcmp(signal,"InterfacesRemoved")){const char*object=NULL;if(g_variant_is_of_type(params,G_VARIANT_TYPE("(oa{sa{sv}})"))||g_variant_is_of_type(params,G_VARIANT_TYPE("(oas)")))g_variant_get_child(params,0,"&o",&object);if(object&&g_str_has_prefix(object,"/org/bluez")){if(!strstr(object,"/dev_"))sangui_shm_cc_refresh(CC_BT_MASK);sangui_shm_conn_event(1);}}
}
void sangui_shm_cc_enable(int next) {
    next&=63;if(next==mask)return;
    int old=mask;mask=next;
    if(next&&!bus) {
        bus=g_bus_get_sync(G_BUS_TYPE_SYSTEM,NULL,NULL);
        if(bus){
            signals[0]=g_dbus_connection_signal_subscribe(bus,NULL,"org.freedesktop.DBus.Properties","PropertiesChanged",NULL,NULL,0,signal_change,NULL,NULL);
            signals[1]=g_dbus_connection_signal_subscribe(bus,"org.freedesktop.DBus","org.freedesktop.DBus","NameOwnerChanged","/org/freedesktop/DBus",NULL,0,signal_change,NULL,NULL);
            signals[2]=g_dbus_connection_signal_subscribe(bus,BT,"org.freedesktop.DBus.ObjectManager",NULL,NULL,NULL,0,signal_change,NULL,NULL);
        }
    }
    if((next&CC_AUDIO_MASK)&&!(old&CC_AUDIO_MASK))audio_start();
    if(!(next&CC_AUDIO_MASK)){audio_stop();put(CC_AUDIO,-1);put(CC_MUTE,-1);}
    if((next&CC_BRIGHTNESS_MASK)&&!(old&CC_BRIGHTNESS_MASK))brightness_start();
    if(!(next&CC_BRIGHTNESS_MASK)){brightness_stop();put(CC_BRIGHTNESS,-1);}
    if(!(next&CC_POWER_MASK)){for(int i=CC_BATTERY;i<=CC_PROFILES;i++)put(i,-1);put_battery_time(-1);}
    if(!(next&CC_WIFI_MASK)){put(CC_WIFI,-1);put_network_type(-1);}
    if(!(next&CC_BT_MASK)){put(CC_BLUETOOTH,-1);g_clear_pointer(&bt_path,g_free);}
    if(!(next&CC_CAFFEINE_MASK))caffeine_off();
    else if(!(old&CC_CAFFEINE_MASK))put(CC_CAFFEINE,caffeine_available()?0:-1);
    if(!next&&bus){for(int i=0;i<3;i++)g_dbus_connection_signal_unsubscribe(bus,signals[i]);g_clear_object(&bus);}
    sangui_shm_cc_refresh(next&~old);
}
int64_t sangui_shm_cc_battery_time(void){return battery_time;}
int sangui_shm_cc_network_type(void){return network_type;}
int sangui_shm_cc_active(void){return mask!=0;}
uint32_t sangui_shm_cc_revision(void){return revision;}
void sangui_shm_cc_snapshot(int *out,uint64_t len){if(out)for(uint64_t i=0;i<len&&i<CC_FIELDS;i++)out[i]=values[i];}
int sangui_shm_cc_action(int field,int value) {
    if(field<0||field>=CC_FIELDS)return -1;
    int command_id=sangui_shm_service_cc_command(field,value,values[field],values[CC_PROFILES],bt_path!=NULL,backlight!=NULL);
    int result=-1;
    if(command_id==1){if(value)result=caffeine_on();else{caffeine_off();result=0;}}
    else if(command_id==2){result=set_prop(NM,NM_PATH,NM,"WirelessEnabled",g_variant_new_boolean(value));wifi();sangui_shm_conn_event(0);}
    else if(command_id==3){result=set_prop(BT,bt_path,"org.bluez.Adapter1","Powered",g_variant_new_boolean(value));bluetooth();sangui_shm_conn_event(1);}
    else if(command_id==4){
        const char *name="org.freedesktop.UPower.PowerProfiles",*path="/org/freedesktop/UPower/PowerProfiles";
        GVariant *present=property(name,path,name,"ActiveProfile");
        if(!present){name="net.hadess.PowerProfiles";path="/net/hadess/PowerProfiles";}else g_variant_unref(present);
        result=set_prop(name,path,name,"ActiveProfile",g_variant_new_string(profiles[value]));power();
    } else if(command_id==5){
        char n[8];snprintf(n,sizeof n,"%d%%",value);const char *const argv[]={"wpctl","set-volume","@DEFAULT_AUDIO_SINK@",n,NULL};result=command(argv,NULL,0);audio();
    } else if(command_id==6){
        const char *const argv[]={"wpctl","set-mute","@DEFAULT_AUDIO_SINK@",value?"1":"0",NULL};result=command(argv,NULL,0);audio();
    } else if(command_id==7){
        char n[8];snprintf(n,sizeof n,"%d%%",value);const char *const argv[]={"brightnessctl","-d",strrchr(backlight,'/')+1,"set",n,NULL};result=command(argv,NULL,0);brightness();
    }
    return result;
}
