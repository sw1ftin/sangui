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
#define NM "org.freedesktop.NetworkManager"
#define ROOT "/org/freedesktop/NetworkManager"
#define DEV ROOT "/Devices/1"
#define WIRED ROOT "/Devices/2"
#define WIRED_ACTIVE ROOT "/ActiveConnection/3"
#define WIFI_ACTIVE ROOT "/ActiveConnection/2"
#define HOME ROOT "/AccessPoint/1"
#define CAFE ROOT "/AccessPoint/2"
#define HOTEL ROOT "/AccessPoint/3"
#define PROFILE ROOT "/Settings/1"
static const char*active="/";
static int scan,save,open_connect,disconnected;
static int marker(const char*key){const char*p=getenv(key);return p&&g_file_test(p,G_FILE_TEST_EXISTS);}
static GVariant* bytes(const char*s){return g_variant_new_fixed_array(G_VARIANT_TYPE_BYTE,s,strlen(s),1);}
static GVariant* paths(const char*const*p,int n){GVariantBuilder b;g_variant_builder_init(&b,G_VARIANT_TYPE("ao"));for(int i=0;i<n;i++)g_variant_builder_add(&b,"o",p[i]);return g_variant_builder_end(&b);}
static GVariant* property(GDBusConnection*b,const gchar*sender,const gchar*path,const gchar*iface,const gchar*name,GError**error,gpointer u){
 (void)b;(void)sender;(void)error;(void)u;
 if(!strcmp(path,ROOT)&&!strcmp(name,"WirelessEnabled"))return g_variant_new_boolean(!marker("SANGUI_WIFI_OFF"));
 if(!strcmp(path,ROOT)&&!strcmp(name,"WirelessHardwareEnabled")){if(marker("SANGUI_WIFI_UNKNOWN")){g_set_error_literal(error,G_IO_ERROR,G_IO_ERROR_NOT_SUPPORTED,"Hardware state unavailable");return NULL;}return g_variant_new_boolean(!marker("SANGUI_WIFI_ABSENT"));}
 if(!strcmp(path,ROOT)&&!strcmp(name,"PrimaryConnection"))return g_variant_new_object_path(marker("SANGUI_WIFI_PRIMARY")?WIFI_ACTIVE:marker("SANGUI_WIRED_DOWN")?"/":WIRED_ACTIVE);
 if(!strcmp(path,WIRED)){
  if(!strcmp(name,"DeviceType"))return g_variant_new_uint32(1);
  if(!strcmp(name,"State"))return g_variant_new_uint32(marker("SANGUI_WIRED_DOWN")?30:100);
  if(!strcmp(name,"ActiveConnection"))return g_variant_new_object_path(marker("SANGUI_WIRED_DOWN")?"/":WIRED_ACTIVE);
  if(!strcmp(name,"Interface"))return g_variant_new_string("enp3s0");
  if(!strcmp(name,"Speed"))return g_variant_new_uint32(marker("SANGUI_WIRED_SPEED_UNKNOWN")?0:1000);
  if(!strcmp(name,"AvailableConnections"))return paths(NULL,0);
 }
 if(!strcmp(path,DEV)&&!strcmp(name,"State"))return g_variant_new_uint32(strcmp(active,"/")?100:30);
 if(!strcmp(path,DEV)&&!strcmp(name,"ActiveConnection"))return g_variant_new_object_path(strcmp(active,"/")?WIFI_ACTIVE:"/");
 if(!strcmp(path,DEV)&&!strcmp(name,"Interface"))return g_variant_new_string("wlan0");
 if(!strcmp(path,DEV)&&!strcmp(name,"DeviceType"))return g_variant_new_uint32(2);
 if(!strcmp(path,DEV)&&!strcmp(name,"AvailableConnections"))return paths((const char*const[]){PROFILE},1);
 if(!strcmp(path,DEV)&&!strcmp(name,"ActiveAccessPoint"))return g_variant_new_object_path(active);
 if(!strcmp(iface,NM ".AccessPoint")){
  if(!strcmp(name,"Ssid"))return bytes(!strcmp(path,HOME)?(g_file_test(getenv("SANGUI_WIFI_STALE"),G_FILE_TEST_EXISTS)?"Replaced":"Home"):!strcmp(path,CAFE)?"Cafe":"Hotel");
  if(!strcmp(name,"Strength"))return g_variant_new_byte(!strcmp(path,HOME)?90:!strcmp(path,CAFE)?70:30);
  if(!strcmp(name,"Flags"))return g_variant_new_uint32(strcmp(path,CAFE)?1:0);
  if(!strcmp(name,"WpaFlags")||!strcmp(name,"RsnFlags"))return g_variant_new_uint32(0);
 }
 return NULL;
}
static void method(GDBusConnection*b,const gchar*sender,const gchar*path,const gchar*iface,const gchar*name,GVariant*args,GDBusMethodInvocation*inv,gpointer u){
 (void)b;(void)sender;(void)path;(void)iface;(void)u;
 if(!strcmp(name,"GetDevices")){g_dbus_method_invocation_return_value(inv,g_variant_new("(@ao)",marker("SANGUI_WIFI_ABSENT")?paths((const char*const[]){WIRED},1):paths((const char*const[]){DEV,WIRED},2)));return;}
 if(!strcmp(name,"GetAllAccessPoints")){g_dbus_method_invocation_return_value(inv,g_variant_new("(@ao)",paths((const char*const[]){HOME,CAFE,HOTEL},3)));return;}
 if(!strcmp(name,"GetSettings")){
  GVariantBuilder d,w,s;g_variant_builder_init(&d,G_VARIANT_TYPE("a{sa{sv}}"));
  g_variant_builder_init(&w,G_VARIANT_TYPE_VARDICT);g_variant_builder_add(&w,"{sv}","ssid",bytes("Home"));g_variant_builder_add(&d,"{s@a{sv}}","802-11-wireless",g_variant_builder_end(&w));
  g_variant_builder_init(&s,G_VARIANT_TYPE_VARDICT);g_variant_builder_add(&s,"{sv}","key-mgmt",g_variant_new_string("wpa-psk"));g_variant_builder_add(&d,"{s@a{sv}}","802-11-wireless-security",g_variant_builder_end(&s));
  g_dbus_method_invocation_return_value(inv,g_variant_new("(@a{sa{sv}})",g_variant_builder_end(&d)));return;
 }
 GVariant*out=NULL;
 if(!strcmp(name,"ActivateConnection")){const char*profile,*device,*ap;g_variant_get(args,"(&o&o&o)",&profile,&device,&ap);assert(!strcmp(profile,PROFILE)&&!strcmp(device,DEV)&&!strcmp(ap,HOME));active=HOME;save++;out=g_variant_new("(o)",ROOT "/ActiveConnection/1");}
 else if(!strcmp(name,"AddAndActivateConnection2")){const char*device,*ap,*persist;GVariant*settings,*opts;g_variant_get(args,"(@a{sa{sv}}&o&o@a{sv})",&settings,&device,&ap,&opts);assert(!strcmp(device,DEV)&&!strcmp(ap,CAFE)&&g_variant_n_children(settings)==0);assert(g_variant_lookup(opts,"persist","&s",&persist)&&!strcmp(persist,"volatile"));g_variant_unref(settings);g_variant_unref(opts);active=CAFE;open_connect++;out=g_variant_new("(oo@a{sv})",PROFILE,ROOT "/ActiveConnection/2",g_variant_new_array(G_VARIANT_TYPE("{sv}"),NULL,0));}
 else if(!strcmp(name,"Disconnect")){active="/";disconnected++;out=g_variant_new("()");}
 else if(!strcmp(name,"RequestScan")){GVariant*opts=g_variant_get_child_value(args,0);assert(!g_variant_n_children(opts));g_variant_unref(opts);scan++;out=g_variant_new("()");}
 else assert(!"unexpected NetworkManager method");
 char data[64];snprintf(data,sizeof data,"%d %d %d %d\n",scan,save,open_connect,disconnected);assert(g_file_set_contents(getenv("SANGUI_WIFI_COUNTER"),data,-1,NULL));g_dbus_method_invocation_return_value(inv,out);
}
static const GDBusInterfaceVTable table={.method_call=method,.get_property=property};
static void server(int ready){
 GDBusConnection*b=g_bus_get_sync(G_BUS_TYPE_SYSTEM,NULL,NULL);assert(b);
 GVariant*r=g_dbus_connection_call_sync(b,"org.freedesktop.DBus","/org/freedesktop/DBus","org.freedesktop.DBus","RequestName",g_variant_new("(su)",NM,0),G_VARIANT_TYPE("(u)"),0,1000,NULL,NULL);assert(r);g_variant_unref(r);
 const char*xml="<node><interface name='" NM "'><property name='WirelessEnabled' type='b' access='read'/><property name='WirelessHardwareEnabled' type='b' access='read'/><property name='PrimaryConnection' type='o' access='read'/><method name='GetDevices'><arg type='ao' direction='out'/></method><method name='ActivateConnection'><arg type='o' direction='in'/><arg type='o' direction='in'/><arg type='o' direction='in'/><arg type='o' direction='out'/></method><method name='AddAndActivateConnection2'><arg type='a{sa{sv}}' direction='in'/><arg type='o' direction='in'/><arg type='o' direction='in'/><arg type='a{sv}' direction='in'/><arg type='o' direction='out'/><arg type='o' direction='out'/><arg type='a{sv}' direction='out'/></method></interface><interface name='" NM ".Device'><property name='DeviceType' type='u' access='read'/><property name='State' type='u' access='read'/><property name='ActiveConnection' type='o' access='read'/><property name='Interface' type='s' access='read'/><property name='AvailableConnections' type='ao' access='read'/><method name='Disconnect'/></interface><interface name='" NM ".Device.Wireless'><property name='ActiveAccessPoint' type='o' access='read'/><method name='GetAllAccessPoints'><arg type='ao' direction='out'/></method><method name='RequestScan'><arg type='a{sv}' direction='in'/></method></interface><interface name='" NM ".AccessPoint'><property name='Ssid' type='ay' access='read'/><property name='Strength' type='y' access='read'/><property name='Flags' type='u' access='read'/><property name='WpaFlags' type='u' access='read'/><property name='RsnFlags' type='u' access='read'/></interface><interface name='" NM ".Settings.Connection'><method name='GetSettings'><arg type='a{sa{sv}}' direction='out'/></method></interface><interface name='" NM ".Device.Wired'><property name='Speed' type='u' access='read'/></interface></node>";
 GDBusNodeInfo*i=g_dbus_node_info_new_for_xml(xml,NULL);assert(i);
 assert(g_dbus_connection_register_object(b,ROOT,i->interfaces[0],&table,NULL,NULL,NULL));
 assert(g_dbus_connection_register_object(b,DEV,i->interfaces[1],&table,NULL,NULL,NULL));
 assert(g_dbus_connection_register_object(b,WIRED,i->interfaces[1],&table,NULL,NULL,NULL));
 assert(g_dbus_connection_register_object(b,WIRED,i->interfaces[5],&table,NULL,NULL,NULL));
 assert(g_dbus_connection_register_object(b,DEV,i->interfaces[2],&table,NULL,NULL,NULL));
 const char*ap[]={HOME,CAFE,HOTEL};for(int j=0;j<3;j++)assert(g_dbus_connection_register_object(b,ap[j],i->interfaces[3],&table,NULL,NULL,NULL));
 assert(g_dbus_connection_register_object(b,PROFILE,i->interfaces[4],&table,NULL,NULL,NULL));
 assert(write(ready,"x",1)==1);close(ready);GMainLoop*loop=g_main_loop_new(NULL,FALSE);g_main_loop_run(loop);
}
static void ready_status(int expected){gint64 until=g_get_monotonic_time()+8000000;while(sangui_shm_conn_status()==1&&g_get_monotonic_time()<until){while(g_main_context_iteration(NULL,FALSE)){}g_usleep(1000);}assert(sangui_shm_conn_status()==expected);}
static void ready(void){ready_status(2);}
static int find(const char*name){uint8_t b[128];for(int i=0;i<sangui_shm_conn_count();i++){int n=sangui_shm_conn_label(i,b,sizeof b);if(n==(int)strlen(name)&&!memcmp(b,name,n))return i;}return -1;}
int main(void){
 const char*private=getenv("SANGUI_PRIVATE_CONNECTION_BUS");assert(private&&!strcmp(private,"1"));const char*address=getenv("DBUS_SESSION_BUS_ADDRESS");assert(address);assert(setenv("DBUS_SYSTEM_BUS_ADDRESS",address,1)==0);
 char*tmp=g_dir_make_tmp("sangui-wifi-test-XXXXXX",NULL);assert(tmp);char*counter=g_build_filename(tmp,"counter",NULL);assert(setenv("SANGUI_WIFI_COUNTER",counter,1)==0);char*stale=g_build_filename(tmp,"stale",NULL);assert(setenv("SANGUI_WIFI_STALE",stale,1)==0);
 const char*keys[]={"SANGUI_WIFI_OFF","SANGUI_WIFI_ABSENT","SANGUI_WIFI_PRIMARY","SANGUI_WIRED_DOWN","SANGUI_WIRED_SPEED_UNKNOWN","SANGUI_WIFI_UNKNOWN"};char*markers[6];for(int i=0;i<6;i++){markers[i]=g_build_filename(tmp,keys[i],NULL);assert(setenv(keys[i],markers[i],1)==0);}
 int fds[2];assert(pipe(fds)==0);pid_t child=fork();assert(child>=0);
 if(!child){close(fds[0]);server(fds[1]);_exit(0);}
 close(fds[1]);char ch;assert(read(fds[0],&ch,1)==1);close(fds[0]);
 assert(sangui_shm_conn_action(-1,1,0)<0);sangui_shm_conn_enable(0);ready();assert(sangui_shm_conn_count()==3&&!g_file_test(counter,G_FILE_TEST_EXISTS));
 int32_t network[5];uint8_t iface[128];
 assert(sangui_shm_conn_network(network,5)==1&&network[0]==1&&network[1]==1&&network[2]==1000&&network[3]!=1&&network[4]==1);
 assert(sangui_shm_conn_wired_label(iface,sizeof iface)==6&&!memcmp(iface,"enp3s0",6));
 int32_t row[6];assert(sangui_shm_conn_row(find("Home"),row,6)==1&&row[0]==90&&row[2]==1&&row[3]==1);
 assert(sangui_shm_conn_row(find("Hotel"),row,6)==1&&row[2]==1&&row[3]==0);
 uint32_t rev=sangui_shm_conn_revision();assert(sangui_shm_conn_action(find("Hotel"),0,rev)<0&&sangui_shm_conn_action(find("Home"),0,rev-1)<0);
 assert(sangui_shm_conn_action(find("Home"),0,rev)==0);ready();assert(sangui_shm_conn_row(find("Home"),row,6)==1&&row[1]==1);
 assert(sangui_shm_conn_action(find("Home"),0,sangui_shm_conn_revision())==0);ready();assert(sangui_shm_conn_row(find("Home"),row,6)==1&&row[1]==0);
 assert(sangui_shm_conn_action(find("Cafe"),0,sangui_shm_conn_revision())==0);ready();assert(sangui_shm_conn_row(find("Cafe"),row,6)==1&&row[1]==1);
 assert(sangui_shm_conn_action(-1,1,sangui_shm_conn_revision())==0);ready();
 assert(g_file_set_contents(stale,"1",1,NULL));
 assert(sangui_shm_conn_action(find("Home"),0,sangui_shm_conn_revision())==0);ready_status(3);
 assert(find("Replaced")>=0&&find("Home")==-1);
 assert(g_file_set_contents(markers[2],"1",1,NULL));sangui_shm_conn_refresh();ready();
 assert(sangui_shm_conn_network(network,5)==1&&network[0]==1&&network[1]==0&&network[3]==1);
 unlink(markers[2]);
 assert(g_file_set_contents(markers[0],"1",1,NULL));sangui_shm_conn_refresh();ready();
 assert(sangui_shm_conn_count()==0&&sangui_shm_conn_network(network,5)==1&&network[0]==1&&network[1]==1&&network[4]==0);
 assert(sangui_shm_conn_action(-1,1,sangui_shm_conn_revision())<0);
 assert(g_file_set_contents(markers[1],"1",1,NULL));sangui_shm_conn_refresh();ready();
 assert(sangui_shm_conn_count()==0&&sangui_shm_conn_network(network,5)==1&&network[0]==1&&network[4]==-1);
 unlink(markers[0]);unlink(markers[1]);assert(g_file_set_contents(markers[5],"1",1,NULL));sangui_shm_conn_refresh();ready();
 assert(sangui_shm_conn_count()==0&&sangui_shm_conn_network(network,5)==1&&network[0]==1&&network[4]==-1);
 assert(sangui_shm_conn_action(-1,1,sangui_shm_conn_revision())<0);
 assert(g_file_set_contents(markers[4],"1",1,NULL));sangui_shm_conn_refresh();ready();
 assert(sangui_shm_conn_network(network,5)==1&&network[2]==-1);
 assert(g_file_set_contents(markers[3],"1",1,NULL));sangui_shm_conn_refresh();ready();
 assert(sangui_shm_conn_network(network,5)==1&&network[0]==0&&network[2]==-1);
 sangui_shm_conn_enable(-1);assert(sangui_shm_conn_count()==0&&sangui_shm_conn_action(-1,1,sangui_shm_conn_revision())<0);
 char*log=NULL;assert(g_file_get_contents(counter,&log,NULL,NULL)&&!strcmp(log,"1 1 1 1\n"));g_free(log);
 assert(sangui_shm_conn_network(network,5)==0);
 kill(child,SIGTERM);waitpid(child,NULL,0);for(int i=0;i<6;i++){unlink(markers[i]);g_free(markers[i]);}unlink(stale);g_free(stale);unlink(counter);rmdir(tmp);g_free(counter);g_free(tmp);
 puts("Private NM: wired primary/speed independently observed, Wi-Fi off/absent, cached APs, explicit saved/open connect and scan only");
}
