#define _POSIX_C_SOURCE 200809L
#include "file_chooser.h"
#include <assert.h>
#include <gio/gio.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#define PORTAL "org.freedesktop.portal.Desktop"
#define PATH "/org/freedesktop/portal/desktop"
#define CHOOSE "org.freedesktop.portal.FileChooser"
#define REQUEST "org.freedesktop.portal.Request"
static int mode,opened,closed;static char *uri,*handle;static guint request_id;static GDBusNodeInfo *request_info;static GDBusConnection *bus;
static void response(int code,const char*value){
 GVariantBuilder results;g_variant_builder_init(&results,G_VARIANT_TYPE("a{sv}"));
 if(value){const char *uris[]={value,NULL};g_variant_builder_add(&results,"{sv}","uris",g_variant_new_strv(uris,-1));}
 assert(g_dbus_connection_emit_signal(bus,NULL,handle,REQUEST,"Response",g_variant_new("(u@a{sv})",(guint)code,g_variant_builder_end(&results)),NULL));
}
static void close_method(GDBusConnection*c,const char*sender,const char*path,const char*iface,const char*method,GVariant*params,GDBusMethodInvocation*inv,gpointer data){
 (void)c;(void)sender;(void)path;(void)iface;(void)params;(void)data;assert(!strcmp(method,"Close"));closed++;g_dbus_method_invocation_return_value(inv,NULL);
}
static const GDBusInterfaceVTable close_vtable={.method_call=close_method};
static void chooser_method(GDBusConnection*c,const char*sender,const char*path,const char*iface,const char*method,GVariant*params,GDBusMethodInvocation*inv,gpointer data){
 (void)c;(void)path;(void)iface;(void)data;const char *parent=NULL,*title=NULL,*token=NULL;GVariant *opts=NULL;
 bool save=mode==4;assert(!strcmp(method,save?"SaveFile":"OpenFile"));g_variant_get(params,"(&s&s@a{sv})",&parent,&title,&opts);assert(!strcmp(parent,""));assert(*title);assert(g_variant_lookup(opts,"handle_token","&s",&token));
 if(save){const char *name=NULL;assert(g_variant_lookup(opts,"current_name","&s",&name)&&!strcmp(name,"new.png"));}
 else {gboolean directory=FALSE;assert(g_variant_lookup(opts,"directory","b",&directory));assert(directory==(mode==3));}
 if(request_id)g_dbus_connection_unregister_object(bus,request_id);
 g_free(handle);char *unique=g_strdup(sender+1);for(char*p=unique;*p;p++)if(*p=='.')*p='_';handle=g_strdup_printf(PATH "/request/%s/%s",unique,token);g_free(unique);g_variant_unref(opts);
 request_id=g_dbus_connection_register_object(bus,handle,request_info->interfaces[0],&close_vtable,NULL,NULL,NULL);assert(request_id);
 opened++;
 if(mode==0||mode==3||mode==4)response(0,uri); /* Fast backend, before method reply. */
 else if(mode==1)response(1,NULL);
 else if(mode==2)response(0,"https://example.invalid/file.png");
 g_dbus_method_invocation_return_value(inv,g_variant_new("(o)",handle));
}
static const GDBusInterfaceVTable chooser_vtable={.method_call=chooser_method};
static void wait_state(FileChooser*c,int expected){
 gint64 deadline=g_get_monotonic_time()+5*G_TIME_SPAN_SECOND;
 while(file_chooser_state(c)==FILE_CHOOSE_PENDING&&g_get_monotonic_time()<deadline){file_chooser_dispatch();g_usleep(1000);}
 assert(file_chooser_state(c)==expected);
}
static void drain(void){for(int i=0;i<100;i++){file_chooser_dispatch();if(!file_chooser_pending())break;g_usleep(1000);}}
int main(void){
 const char *xml="<node><interface name='" CHOOSE "'><method name='OpenFile'><arg type='s' direction='in'/><arg type='s' direction='in'/><arg type='a{sv}' direction='in'/><arg type='o' direction='out'/></method><method name='SaveFile'><arg type='s' direction='in'/><arg type='s' direction='in'/><arg type='a{sv}' direction='in'/><arg type='o' direction='out'/></method></interface></node>";
 GTestDBus *test=g_test_dbus_new(G_TEST_DBUS_NONE);g_test_dbus_up(test);bus=g_bus_get_sync(G_BUS_TYPE_SESSION,NULL,NULL);assert(bus);
 GVariant *name=g_dbus_connection_call_sync(bus,"org.freedesktop.DBus","/org/freedesktop/DBus","org.freedesktop.DBus","RequestName",g_variant_new("(su)",PORTAL,0),G_VARIANT_TYPE("(u)"),G_DBUS_CALL_FLAGS_NONE,1000,NULL,NULL);assert(name);g_variant_unref(name);
 GDBusNodeInfo *chooser_info=g_dbus_node_info_new_for_xml(xml,NULL);assert(chooser_info);
 request_info=g_dbus_node_info_new_for_xml("<node><interface name='" REQUEST "'><method name='Close'/><signal name='Response'><arg type='u'/><arg type='a{sv}'/></signal></interface></node>",NULL);assert(request_info);
 guint object=g_dbus_connection_register_object(bus,PATH,chooser_info->interfaces[0],&chooser_vtable,NULL,NULL,NULL);assert(object);
 char dir[]="/tmp/sangui-portal-fixture-XXXXXX";assert(mkdtemp(dir));char pic[512],save[512];snprintf(pic,sizeof pic,"%s/a b.png",dir);snprintf(save,sizeof save,"%s/new.png",dir);assert(g_file_set_contents(pic,"synthetic",-1,NULL));uri=g_filename_to_uri(pic,NULL,NULL);
 for(mode=0;mode<3;mode++){
   FileChooser*c=file_chooser_begin(FILE_CHOOSE_PNG,pic,"Choose PNG","");assert(c&&file_chooser_pending());wait_state(c,mode==0?FILE_CHOOSE_SELECTED:mode==1?FILE_CHOOSE_CANCELLED:FILE_CHOOSE_ERROR);
   if(mode==0)assert(!strcmp(file_chooser_path(c),pic));else assert(!file_chooser_path(c));file_chooser_free(c);drain();
 }
 mode=3;g_free(uri);uri=g_filename_to_uri(dir,NULL,NULL);FileChooser*c=file_chooser_begin(FILE_CHOOSE_DIRECTORY,dir,"Choose directory","");wait_state(c,FILE_CHOOSE_SELECTED);assert(!strcmp(file_chooser_path(c),dir));file_chooser_free(c);drain();
 mode=4;g_free(uri);uri=g_filename_to_uri(save,NULL,NULL);c=file_chooser_begin(FILE_CHOOSE_SAVE_PNG,save,"Save PNG","");wait_state(c,FILE_CHOOSE_SELECTED);assert(!strcmp(file_chooser_path(c),save));assert(access(save,F_OK));file_chooser_free(c);drain();
 mode=5;int before=opened,closes_before=closed;c=file_chooser_begin(FILE_CHOOSE_ANY,pic,"Cancel fixture","");gint64 deadline=g_get_monotonic_time()+5*G_TIME_SPAN_SECOND;while(opened==before&&g_get_monotonic_time()<deadline){file_chooser_dispatch();g_usleep(1000);}assert(opened==before+1);file_chooser_cancel(c);assert(file_chooser_state(c)==FILE_CHOOSE_CANCELLED);response(0,uri);file_chooser_free(c);
 deadline=g_get_monotonic_time()+5*G_TIME_SPAN_SECOND;while(closed==closes_before&&g_get_monotonic_time()<deadline){file_chooser_dispatch();g_usleep(1000);}assert(closed>closes_before);drain();
 assert(!file_chooser_pending());
 g_dbus_connection_unregister_object(bus,object);if(request_id)g_dbus_connection_unregister_object(bus,request_id);g_dbus_node_info_unref(chooser_info);g_dbus_node_info_unref(request_info);
 name=g_dbus_connection_call_sync(bus,"org.freedesktop.DBus","/org/freedesktop/DBus","org.freedesktop.DBus","ReleaseName",g_variant_new("(s)",PORTAL),G_VARIANT_TYPE("(u)"),G_DBUS_CALL_FLAGS_NONE,1000,NULL,NULL);assert(name);g_variant_unref(name);
 c=file_chooser_begin(FILE_CHOOSE_ANY,pic,"Unavailable","");wait_state(c,FILE_CHOOSE_UNAVAILABLE);file_chooser_free(c);drain();assert(!file_chooser_pending());
 g_free(uri);g_free(handle);g_object_unref(bus);g_test_dbus_down(test);g_object_unref(test);unlink(pic);rmdir(dir);
 puts("mock XDG FileChooser: early Response, cancellation, typed directory and SaveFile, remote URI rejection and unavailable portal passed");
}
