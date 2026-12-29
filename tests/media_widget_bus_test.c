#include "../native/media_widget.h"
#include <assert.h>
#include <stdbool.h>
#include <string.h>
#define NAME "org.mpris.MediaPlayer2.TestSangui"
#define PATH "/org/mpris/MediaPlayer2"
#define PLAYER "org.mpris.MediaPlayer2.Player"
static bool paused,called,stopped=true;
static GVariant *prop(GDBusConnection *c,const gchar *sender,const gchar *path,const gchar *iface,const gchar *name,GError **error,gpointer data) {
    (void)c;(void)sender;(void)path;(void)iface;(void)error;(void)data;
    if(!strcmp(name,"PlaybackStatus"))return g_variant_new_string(stopped?"Stopped":paused?"Paused":"Playing");
    if(!strcmp(name,"Metadata")){
        GVariantBuilder b;g_variant_builder_init(&b,G_VARIANT_TYPE("a{sv}"));
        g_variant_builder_add(&b,"{sv}","xesam:title",g_variant_new_string("Fixture track"));
        return g_variant_builder_end(&b);
    }
    return g_variant_new_boolean(TRUE);
}
static void method(GDBusConnection *c,const gchar *sender,const gchar *path,const gchar *iface,const gchar *name,GVariant *args,GDBusMethodInvocation *inv,gpointer data){
    (void)sender;(void)iface;(void)args;(void)data;
    if(!strcmp(name,"Pause")){
        called=true;paused=true;
        GVariantBuilder b;g_variant_builder_init(&b,G_VARIANT_TYPE("a{sv}"));
        g_variant_builder_add(&b,"{sv}","PlaybackStatus",g_variant_new_string("Paused"));
        g_dbus_connection_emit_signal(c,NULL,path,"org.freedesktop.DBus.Properties","PropertiesChanged",
            g_variant_new("(sa{sv}as)",PLAYER,&b,NULL),NULL);
    }
    g_dbus_method_invocation_return_value(inv,NULL);
}
static void spin(int expected){
    gint64 end=g_get_monotonic_time()+3*G_TIME_SPAN_SECOND;
    while(g_get_monotonic_time()<end&&sangui_shm_media_status()!=expected){
        while(g_main_context_iteration(NULL,FALSE)){}
        g_usleep(1000);
    }
    assert(sangui_shm_media_status()==expected);
}
int main(void){
    const gchar *xml="<node><interface name='" PLAYER "'>"
        "<property name='Metadata' type='a{sv}' access='read'/>"
        "<property name='PlaybackStatus' type='s' access='read'/>"
        "<property name='CanControl' type='b' access='read'/>"
        "<property name='CanPlay' type='b' access='read'/>"
        "<property name='CanPause' type='b' access='read'/>"
        "<property name='CanGoPrevious' type='b' access='read'/>"
        "<property name='CanGoNext' type='b' access='read'/>"
        "<method name='Pause'/></interface></node>";
    GError *err=NULL;GDBusConnection *bus=g_bus_get_sync(G_BUS_TYPE_SESSION,NULL,&err);assert(bus&&!err);
    GDBusNodeInfo *node=g_dbus_node_info_new_for_xml(xml,&err);assert(node&&!err);
    static const GDBusInterfaceVTable table={.method_call=method,.get_property=prop};
    guint object=g_dbus_connection_register_object(bus,PATH,node->interfaces[0],&table,NULL,NULL,&err);assert(object&&!err);
    guint owner=g_bus_own_name_on_connection(bus,NAME,G_BUS_NAME_OWNER_FLAGS_NONE,NULL,NULL,NULL,NULL);
    sangui_shm_media_enable(1);spin(29);
    stopped=false;GVariantBuilder changed;g_variant_builder_init(&changed,G_VARIANT_TYPE("a{sv}"));g_variant_builder_add(&changed,"{sv}","PlaybackStatus",g_variant_new_string("Playing"));
    g_dbus_connection_emit_signal(bus,NULL,PATH,"org.freedesktop.DBus.Properties","PropertiesChanged",g_variant_new("(sa{sv}as)",PLAYER,&changed,NULL),NULL);spin(31);
    uint8_t title[256]={0};
    assert(sangui_shm_media_info(0,title,sizeof title)==13&&!strcmp((char*)title,"Fixture track"));
    uint32_t rev=sangui_shm_media_revision();
    sangui_shm_media_action(2);spin(61);
    assert(called&&sangui_shm_media_revision()>rev);
    g_bus_unown_name(owner);spin(0);
    sangui_shm_media_enable(0);assert(!sangui_shm_media_active());
    g_dbus_connection_unregister_object(bus,object);g_dbus_node_info_unref(node);g_object_unref(bus);
}
