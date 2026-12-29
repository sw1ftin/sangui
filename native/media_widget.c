#include "media_widget.h"
#include "media_art.h"
#include "service_policy.h"
#include <stdbool.h>
#include <string.h>
#define MPRIS_PREFIX "org.mpris.MediaPlayer2."
#define MPRIS_INTERFACE "org.mpris.MediaPlayer2.Player"
#define MPRIS_PATH "/org/mpris/MediaPlayer2"
#define MAX_PLAYERS 8

static void copy_text(char out[256],const char *text) {
    size_t n=0;
    for(const char *p=text;p&&*p&&n<252;p=g_utf8_next_char(p)) {
        gunichar c=g_utf8_get_char_validated(p,-1);
        if(c==(gunichar)-1||c==(gunichar)-2)break;
        if(g_unichar_iscntrl(c)){out[n++]=' ';continue;}
        if(c>=0x202a&&c<=0x202e)continue;
        if(c>=0x2066&&c<=0x2069)continue;
        n+=(size_t)g_unichar_to_utf8(c,out+n);
    }
    out[n]='\0';
}
void media_snapshot(GVariant *props,struct MediaSnapshot *out) {
    memset(out,0,sizeof *out);if(!props)return;
    const char *status=NULL,*title=NULL;
    g_variant_lookup(props,"PlaybackStatus","&s",&status);
    if(status)out->status=sangui_shm_service_media_status((const uint8_t*)status,strlen(status));
    GVariant *m=g_variant_lookup_value(props,"Metadata",G_VARIANT_TYPE("a{sv}"));
    if(m){
        if(g_variant_lookup(m,"xesam:title","&s",&title))copy_text(out->title,title);
        const char*uri=NULL;if(g_variant_lookup(m,"mpris:artUrl","&s",&uri)&&g_str_has_prefix(uri,"file://")&&strlen(uri)<sizeof out->art_uri)g_strlcpy(out->art_uri,uri,sizeof out->art_uri);
        GVariant *artists=g_variant_lookup_value(m,"xesam:artist",G_VARIANT_TYPE("as"));
        if(artists&&g_variant_n_children(artists)){
            GVariant *first=g_variant_get_child_value(artists,0);
            copy_text(out->artist,g_variant_get_string(first,NULL));g_variant_unref(first);
        }
        if(artists)g_variant_unref(artists);
        g_variant_unref(m);
    }
    gboolean control=FALSE,previous=FALSE,next=FALSE,toggle=FALSE;
    g_variant_lookup(props,"CanControl","b",&control);
    g_variant_lookup(props,"CanGoPrevious","b",&previous);
    g_variant_lookup(props,"CanGoNext","b",&next);
    g_variant_lookup(props,out->status==2?"CanPause":"CanPlay","b",&toggle);
    out->can_previous=control&&previous;
    out->can_next=control&&next;
    out->can_toggle=control&&toggle;
}
struct player {char *name;GDBusProxy *proxy;struct MediaSnapshot info;unsigned token;};
struct pending {unsigned epoch,token;char *name;};
static struct player players[MAX_PLAYERS];
static GDBusConnection *bus;
static GCancellable *cancel;
static guint owner_signal;
static unsigned epoch,revision,token;
static bool enabled;
static int find(const char *name) {
    for(int i=0;i<MAX_PLAYERS;i++)if(players[i].name&&!strcmp(players[i].name,name))return i;
    return -1;
}
static void release(int n){
    if(players[n].proxy)g_object_unref(players[n].proxy);
    g_free(players[n].name);memset(&players[n],0,sizeof players[n]);revision++;
}
static int chosen(void) {
    static unsigned seen;static int selected=-1;
    if(seen==revision)return selected;
    seen=revision;int32_t states[MAX_PLAYERS];uint8_t names[MAX_PLAYERS][256]={{0}};
    for(int i=0;i<MAX_PLAYERS;i++){states[i]=players[i].proxy?players[i].info.status:-1;if(players[i].proxy)g_strlcpy((char*)names[i],players[i].name,sizeof names[i]);}
    selected=sangui_shm_service_media_selected(states,MAX_PLAYERS,(const uint8_t*)names,sizeof names,sizeof names[0]);return selected;
}
static void refresh(GDBusProxy *proxy,GVariant *changed,const gchar *const *invalidated,gpointer data) {
    (void)changed;(void)invalidated;(void)data;
    const char *name=g_dbus_proxy_get_name(proxy);int n=find(name);
    if(!enabled||n<0||proxy!=players[n].proxy)return;
    GVariantBuilder b;g_variant_builder_init(&b,G_VARIANT_TYPE("a{sv}"));
    const char *keys[]={"Metadata","PlaybackStatus","CanControl","CanPause","CanPlay","CanGoPrevious","CanGoNext"};
    for(unsigned i=0;i<G_N_ELEMENTS(keys);i++){
        GVariant *v=g_dbus_proxy_get_cached_property(proxy,keys[i]);
        if(v){g_variant_builder_add(&b,"{sv}",keys[i],v);g_variant_unref(v);}
    }
    GVariant *props=g_variant_ref_sink(g_variant_builder_end(&b));
    struct MediaSnapshot old=players[n].info;media_snapshot(props,&players[n].info);g_variant_unref(props);
    if(memcmp(&old,&players[n].info,sizeof old))revision++;
}
static void proxy_ready(GObject *source,GAsyncResult *result,gpointer data){
    (void)source;struct pending *p=data;
    GDBusProxy *proxy=g_dbus_proxy_new_finish(result,NULL);
    int n=find(p->name);
    if(enabled&&p->epoch==epoch&&n>=0&&p->token==players[n].token&&!players[n].proxy){
        gchar *owner=proxy?g_dbus_proxy_get_name_owner(proxy):NULL;
        if(owner){
            players[n].proxy=proxy;proxy=NULL;
            g_signal_connect(players[n].proxy,"g-properties-changed",G_CALLBACK(refresh),NULL);
            refresh(players[n].proxy,NULL,NULL,NULL);revision++;
        }else release(n);
        g_free(owner);
    }
    if(proxy)g_object_unref(proxy);
    g_free(p->name);g_free(p);
}
static void add_player(const char *name){
    if(!bus||!g_str_has_prefix(name,MPRIS_PREFIX)||find(name)>=0)return;
    int n=0;while(n<MAX_PLAYERS&&players[n].name)n++;
    if(n==MAX_PLAYERS)return;
    players[n].name=g_strdup(name);players[n].token=++token;
    struct pending *p=g_new0(struct pending,1);p->epoch=epoch;p->token=players[n].token;p->name=g_strdup(name);
    g_dbus_proxy_new(bus,G_DBUS_PROXY_FLAGS_DO_NOT_AUTO_START|G_DBUS_PROXY_FLAGS_GET_INVALIDATED_PROPERTIES,NULL,
        name,MPRIS_PATH,MPRIS_INTERFACE,cancel,proxy_ready,p);
}
static void owner_changed(GDBusConnection *connection,const gchar *sender,const gchar *path,
    const gchar *interface,const gchar *signal,GVariant *parameters,gpointer data) {
    (void)connection;(void)sender;(void)path;(void)interface;(void)signal;(void)data;
    const char *name,*old,*next;g_variant_get(parameters,"(&s&s&s)",&name,&old,&next);
    if(!enabled||!g_str_has_prefix(name,MPRIS_PREFIX))return;
    if(*old){int n=find(name);if(n>=0)release(n);}
    if(*next)add_player(name);
}
static void names_ready(GObject *obj,GAsyncResult *result,gpointer data) {
    GVariant *r=g_dbus_connection_call_finish(G_DBUS_CONNECTION(obj),result,NULL);
    if(r&&enabled&&GPOINTER_TO_UINT(data)==epoch){
        GVariant *names=g_variant_get_child_value(r,0);GVariantIter it;const char *name;
        g_variant_iter_init(&it,names);
        while(g_variant_iter_next(&it,"&s",&name))add_player(name);
        g_variant_unref(names);
    }
    if(r)g_variant_unref(r);
}
static void bus_ready(GObject *obj,GAsyncResult *result,gpointer data){
    (void)obj;GDBusConnection *c=g_bus_get_finish(result,NULL);
    if(c&&enabled&&GPOINTER_TO_UINT(data)==epoch){
        bus=c;c=NULL;
        owner_signal=g_dbus_connection_signal_subscribe(bus,"org.freedesktop.DBus","org.freedesktop.DBus","NameOwnerChanged",
            "/org/freedesktop/DBus","org.mpris.MediaPlayer2",G_DBUS_SIGNAL_FLAGS_MATCH_ARG0_NAMESPACE,owner_changed,NULL,NULL);
        g_dbus_connection_call(bus,"org.freedesktop.DBus","/org/freedesktop/DBus","org.freedesktop.DBus","ListNames",
            NULL,G_VARIANT_TYPE("(as)"),G_DBUS_CALL_FLAGS_NONE,1000,cancel,names_ready,GUINT_TO_POINTER(epoch));
    }
    if(c)g_object_unref(c);
}
void sangui_shm_media_enable(int32_t on){
    if(!!on==enabled)return;
    enabled=on!=0;epoch++;revision++;
    if(enabled){cancel=g_cancellable_new();g_bus_get(G_BUS_TYPE_SESSION,cancel,bus_ready,GUINT_TO_POINTER(epoch));return;}
    if(cancel){g_cancellable_cancel(cancel);g_clear_object(&cancel);}
    if(bus&&owner_signal)g_dbus_connection_signal_unsubscribe(bus,owner_signal);
    owner_signal=0;
    for(int i=0;i<MAX_PLAYERS;i++)if(players[i].name)release(i);
    g_clear_object(&bus);media_art_select("",0);
}
int32_t sangui_shm_media_active(void){return enabled||media_art_pending();}
uint32_t sangui_shm_media_revision(void){return revision+media_art_revision();}
int32_t sangui_shm_media_status(void){
    int n=chosen();if(n<0){media_art_select("",0);return 0;}
    struct MediaSnapshot *s=&players[n].info;
    if(s->status>0&&s->title[0])media_art_select(s->art_uri,players[n].token^g_str_hash(s->title)^g_str_hash(s->artist));else media_art_select("",0);
    return sangui_shm_service_media_bits(s->status,s->can_previous,s->can_toggle,s->can_next)|(s->status==1?32:0);
}
int32_t sangui_shm_media_info(int32_t field,uint8_t *out,uint64_t len){
    int n=chosen();if(n<0||!out||field<0||field>1)return 0;
    const char *s=field==0?players[n].info.title:players[n].info.artist;
    size_t sz=strlen(s);if(sz>len)return 0;
    memcpy(out,s,sz);return (int32_t)sz;
}
void sangui_shm_media_action(int32_t action){
    int n=chosen();if(n<0)return;struct MediaSnapshot *s=&players[n].info;
    static const char *methods[]={NULL,"Previous","Play","Pause","Next"};
    int command=sangui_shm_service_media_command(s->status,s->can_previous,s->can_toggle,s->can_next,action);
    const char *method=command>=1&&command<=4?methods[command]:NULL;
    if(method)g_dbus_proxy_call(players[n].proxy,method,NULL,G_DBUS_CALL_FLAGS_NO_AUTO_START,1000,cancel,NULL,NULL);
}
