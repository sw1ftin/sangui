#define _POSIX_C_SOURCE 200809L
#include "../native/connections.h"
#include <assert.h>
#include <gio/gio.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include <signal.h>
#define BT "org.bluez"
#define ADAPTER "/org/bluez/hci0"
#define HEADSET "/org/bluez/hci0/dev_00_11_22_33_44_55"
#define OTHER "/org/bluez/hci0/dev_00_11_22_33_44_66"
static int connected,discovering,starts,stops;
static char *discovery_sender;
static void entry(GVariantBuilder*all,const char*path,const char*iface,GVariantBuilder*props){
 GVariantBuilder interfaces;g_variant_builder_init(&interfaces,G_VARIANT_TYPE("a{sa{sv}}"));
 g_variant_builder_add(&interfaces,"{s@a{sv}}",iface,g_variant_builder_end(props));
 g_variant_builder_add(all,"{o@a{sa{sv}}}",path,g_variant_builder_end(&interfaces));
}
static void method(GDBusConnection*b,const gchar*sender,const gchar*path,const gchar*iface,const gchar*name,GVariant*args,GDBusMethodInvocation*inv,gpointer u){
 (void)b;(void)sender;(void)iface;(void)args;(void)u;
 if(!strcmp(name,"GetManagedObjects")){
  GVariantBuilder objs,p,ifs,battery;g_variant_builder_init(&objs,G_VARIANT_TYPE("a{oa{sa{sv}}}"));
  g_variant_builder_init(&p,G_VARIANT_TYPE_VARDICT);g_variant_builder_add(&p,"{sv}","Powered",g_variant_new_boolean(TRUE));g_variant_builder_add(&p,"{sv}","Discovering",g_variant_new_boolean(discovering));entry(&objs,ADAPTER,"org.bluez.Adapter1",&p);
  g_variant_builder_init(&p,G_VARIANT_TYPE_VARDICT);g_variant_builder_add(&p,"{sv}","Adapter",g_variant_new_object_path(ADAPTER));g_variant_builder_add(&p,"{sv}","Alias",g_variant_new_string("Headphones"));g_variant_builder_add(&p,"{sv}","Icon",g_variant_new_string("audio-headset"));g_variant_builder_add(&p,"{sv}","Address",g_variant_new_string(g_file_test(getenv("SANGUI_BT_STALE"),G_FILE_TEST_EXISTS)?"00:11:22:33:44:99":"00:11:22:33:44:55"));g_variant_builder_add(&p,"{sv}","Paired",g_variant_new_boolean(TRUE));g_variant_builder_add(&p,"{sv}","Connected",g_variant_new_boolean(connected));
  g_variant_builder_init(&ifs,G_VARIANT_TYPE("a{sa{sv}}"));g_variant_builder_add(&ifs,"{s@a{sv}}","org.bluez.Device1",g_variant_builder_end(&p));
  g_variant_builder_init(&battery,G_VARIANT_TYPE_VARDICT);g_variant_builder_add(&battery,"{sv}","Percentage",g_variant_new_byte(76));g_variant_builder_add(&ifs,"{s@a{sv}}","org.bluez.Battery1",g_variant_builder_end(&battery));g_variant_builder_add(&objs,"{o@a{sa{sv}}}",HEADSET,g_variant_builder_end(&ifs));
  g_variant_builder_init(&p,G_VARIANT_TYPE_VARDICT);g_variant_builder_add(&p,"{sv}","Adapter",g_variant_new_object_path(ADAPTER));g_variant_builder_add(&p,"{sv}","Alias",g_variant_new_string("Unpaired device"));g_variant_builder_add(&p,"{sv}","Address",g_variant_new_string("00:11:22:33:44:66"));g_variant_builder_add(&p,"{sv}","Paired",g_variant_new_boolean(FALSE));g_variant_builder_add(&p,"{sv}","Connected",g_variant_new_boolean(FALSE));entry(&objs,OTHER,"org.bluez.Device1",&p);
  g_dbus_method_invocation_return_value(inv,g_variant_new("(@a{oa{sa{sv}}})",g_variant_builder_end(&objs)));return;
 }
 if(!strcmp(path,HEADSET)&&!strcmp(name,"Connect"))connected=1;
 else if(!strcmp(path,HEADSET)&&!strcmp(name,"Disconnect"))connected=0;
 else if(!strcmp(path,ADAPTER)&&!strcmp(name,"StartDiscovery")){assert(!discovery_sender&&g_dbus_is_unique_name(sender));discovery_sender=g_strdup(sender);discovering=1;starts++;}
 else if(!strcmp(path,ADAPTER)&&!strcmp(name,"StopDiscovery")){assert(discovery_sender&&!strcmp(sender,discovery_sender));g_clear_pointer(&discovery_sender,g_free);discovering=0;stops++;}
 else {assert(!"unexpected connection method");}
 const char*out=getenv("SANGUI_CONNECTION_COUNTER");assert(out);char text[64];snprintf(text,sizeof text,"%d %d %d\n",starts,stops,connected);assert(g_file_set_contents(out,text,-1,NULL));
 g_dbus_method_invocation_return_value(inv,g_variant_new("()"));
}
static const GDBusInterfaceVTable table={.method_call=method};
static void server(int ready){
 GDBusConnection*b=g_bus_get_sync(G_BUS_TYPE_SYSTEM,NULL,NULL);assert(b);
 GVariant*r=g_dbus_connection_call_sync(b,"org.freedesktop.DBus","/org/freedesktop/DBus","org.freedesktop.DBus","RequestName",g_variant_new("(su)",BT,0),G_VARIANT_TYPE("(u)"),0,1000,NULL,NULL);assert(r);g_variant_unref(r);
 const char*xml="<node><interface name='org.freedesktop.DBus.ObjectManager'><method name='GetManagedObjects'><arg type='a{oa{sa{sv}}}' direction='out'/></method></interface><interface name='org.bluez.Adapter1'><method name='StartDiscovery'/><method name='StopDiscovery'/></interface><interface name='org.bluez.Device1'><method name='Connect'/><method name='Disconnect'/></interface></node>";
 GDBusNodeInfo*i=g_dbus_node_info_new_for_xml(xml,NULL);assert(i);
 assert(g_dbus_connection_register_object(b,"/",i->interfaces[0],&table,NULL,NULL,NULL));
 assert(g_dbus_connection_register_object(b,ADAPTER,i->interfaces[1],&table,NULL,NULL,NULL));
 assert(g_dbus_connection_register_object(b,HEADSET,i->interfaces[2],&table,NULL,NULL,NULL));
 assert(g_dbus_connection_register_object(b,OTHER,i->interfaces[2],&table,NULL,NULL,NULL));
 assert(write(ready,"x",1)==1);close(ready);GMainLoop*loop=g_main_loop_new(NULL,FALSE);g_main_loop_run(loop);
}
static void ready_status(int expected){
 gint64 until=g_get_monotonic_time()+8000000;
 while(sangui_shm_conn_status()==1&&g_get_monotonic_time()<until){while(g_main_context_iteration(NULL,FALSE)){}g_usleep(1000);}
 assert(sangui_shm_conn_status()==expected);
}
static void ready(void){ready_status(2);}
int main(void){
 const char*private=getenv("SANGUI_PRIVATE_CONNECTION_BUS");assert(private&&!strcmp(private,"1"));const char*address=getenv("DBUS_SESSION_BUS_ADDRESS");assert(address);assert(setenv("DBUS_SYSTEM_BUS_ADDRESS",address,1)==0);
 char*tmp=g_dir_make_tmp("sangui-conn-test-XXXXXX",NULL);assert(tmp);char*counter=g_build_filename(tmp,"counter",NULL);assert(setenv("SANGUI_CONNECTION_COUNTER",counter,1)==0);char*stale=g_build_filename(tmp,"stale",NULL);assert(setenv("SANGUI_BT_STALE",stale,1)==0);
 int fds[2];assert(pipe(fds)==0);pid_t child=fork();assert(child>=0);
 if(!child){close(fds[0]);server(fds[1]);_exit(0);}
 close(fds[1]);char ch;assert(read(fds[0],&ch,1)==1);close(fds[0]);
 assert(sangui_shm_conn_status()==0&&sangui_shm_conn_count()==0);
 assert(sangui_shm_conn_action(-1,1,0)<0);
 sangui_shm_conn_enable(1);ready();assert(sangui_shm_conn_count()==2&&!g_file_test(counter,G_FILE_TEST_EXISTS));
 int32_t row[7];uint8_t label[128];assert(sangui_shm_conn_row(0,row,7)==1&&row[1]==0&&row[3]==1&&row[4]==76&&row[5]==1&&row[6]==1);
 assert(sangui_shm_conn_label(0,label,sizeof label)==10&&!memcmp(label,"Headphones",10));
 assert(sangui_shm_conn_row(1,row,7)==1&&row[3]==0&&row[4]==-1&&row[5]==0&&row[6]==0);
 uint32_t rev=sangui_shm_conn_revision();assert(sangui_shm_conn_action(1,0,rev)<0&&sangui_shm_conn_action(0,0,rev-1)<0);
 assert(sangui_shm_conn_action(0,0,rev)==0);ready();assert(sangui_shm_conn_row(0,row,6)==1&&row[1]==1);
 assert(sangui_shm_conn_action(0,0,sangui_shm_conn_revision())==0);ready();assert(sangui_shm_conn_row(0,row,6)==1&&row[1]==0);
 assert(g_file_set_contents(stale,"1",1,NULL));
 assert(sangui_shm_conn_action(0,0,sangui_shm_conn_revision())==0);ready_status(3);
 assert(sangui_shm_conn_row(0,row,6)==1&&row[1]==0);
 assert(sangui_shm_conn_action(-1,1,sangui_shm_conn_revision())==0);ready();assert(sangui_shm_conn_discovering()==1);
 sangui_shm_conn_enable(-1);assert(sangui_shm_conn_status()==0&&sangui_shm_conn_count()==0);
 gint64 until=g_get_monotonic_time()+3000000;char*log=NULL;
 while(g_get_monotonic_time()<until){while(g_main_context_iteration(NULL,FALSE)){}g_clear_pointer(&log,g_free);g_file_get_contents(counter,&log,NULL,NULL);if(log&&!strcmp(log,"1 1 0\n"))break;g_usleep(1000);}
 if(!log||strcmp(log,"1 1 0\n"))fprintf(stderr,"Discovery transcript: %s\n",log?log:"missing");
 assert(log&&!strcmp(log,"1 1 0\n"));g_free(log);
 kill(child,SIGTERM);waitpid(child,NULL,0);unlink(stale);g_free(stale);unlink(counter);rmdir(tmp);g_free(counter);g_free(tmp);
 puts("Private BlueZ: actual battery only, explicit paired connect/disconnect and owned discovery cleanup; no hidden actions");
}
