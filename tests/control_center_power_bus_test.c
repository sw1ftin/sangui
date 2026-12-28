#define _POSIX_C_SOURCE 200809L
#include "../native/control_center.h"
#include <assert.h>
#include <gio/gio.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>
#define UP "org.freedesktop.UPower"
#define UP_PATH "/org/freedesktop/UPower/devices/DisplayDevice"
#define PPD "org.freedesktop.UPower.PowerProfiles"
#define PPD_PATH "/org/freedesktop/UPower/PowerProfiles"
#define NM "org.freedesktop.NetworkManager"
#define NM_PATH "/org/freedesktop/NetworkManager"
static const char*profile="balanced";
static int marker(const char*key){const char*p=getenv(key);return p&&g_file_test(p,G_FILE_TEST_EXISTS);}
static GVariant*get_prop(GDBusConnection*b,const gchar*sender,const gchar*path,const gchar*iface,const gchar*name,GError**error,gpointer u){
 (void)b;(void)sender;(void)iface;(void)error;(void)u;
 if(!strcmp(path,UP_PATH)){
  if(!strcmp(name,"IsPresent"))return g_variant_new_boolean(!marker("SANGUI_POWER_DESKTOP"));
  if(!strcmp(name,"Type"))return g_variant_new_uint32(2);
  if(!strcmp(name,"Percentage"))return g_variant_new_double(76.4);
  if(!strcmp(name,"State"))return g_variant_new_uint32(marker("SANGUI_POWER_CHARGING")?1:2);
  if(!strcmp(name,"TimeToEmpty"))return g_variant_new_int64(marker("SANGUI_POWER_UNKNOWN")?0:12000);
  if(!strcmp(name,"TimeToFull"))return g_variant_new_int64(marker("SANGUI_POWER_UNKNOWN")?-1:3600);
 }
 if(!strcmp(path,PPD_PATH)){
  if(!strcmp(name,"ActiveProfile"))return g_variant_new_string(profile);
  if(!strcmp(name,"Profiles")){GVariantBuilder all,d;g_variant_builder_init(&all,G_VARIANT_TYPE("aa{sv}"));
   const char*names[]={"power-saver","balanced"};for(int i=0;i<2;i++){g_variant_builder_init(&d,G_VARIANT_TYPE_VARDICT);g_variant_builder_add(&d,"{sv}","Profile",g_variant_new_string(names[i]));g_variant_builder_add_value(&all,g_variant_builder_end(&d));}return g_variant_builder_end(&all);}
 }
 if(!strcmp(path,NM_PATH)){
  if(!strcmp(name,"WirelessHardwareEnabled"))return g_variant_new_boolean(TRUE);
  if(!strcmp(name,"WirelessEnabled"))return g_variant_new_boolean(marker("SANGUI_PRIMARY_WIFI"));
  if(!strcmp(name,"PrimaryConnectionType"))return g_variant_new_string(marker("SANGUI_PRIMARY_OTHER")?"vpn":marker("SANGUI_PRIMARY_WIFI")?"802-11-wireless":"802-3-ethernet");
 }
 return NULL;
}
static gboolean set_prop(GDBusConnection*b,const gchar*sender,const gchar*path,const gchar*iface,const gchar*name,GVariant*v,GError**error,gpointer u){
 (void)b;(void)sender;(void)iface;(void)error;(void)u;
 if(strcmp(path,PPD_PATH)||strcmp(name,"ActiveProfile"))return FALSE;
 const char*n=g_variant_get_string(v,NULL);if(!strcmp(n,"power-saver"))profile="power-saver";else if(!strcmp(n,"balanced"))profile="balanced";else return FALSE;
 return TRUE;
}
static const GDBusInterfaceVTable table={.get_property=get_prop,.set_property=set_prop};
static void server(int ready){
 GDBusConnection*b=g_bus_get_sync(G_BUS_TYPE_SYSTEM,NULL,NULL);assert(b);
 const char*names[]={UP,PPD,NM};for(int i=0;i<3;i++){GVariant*r=g_dbus_connection_call_sync(b,"org.freedesktop.DBus","/org/freedesktop/DBus","org.freedesktop.DBus","RequestName",g_variant_new("(su)",names[i],0),G_VARIANT_TYPE("(u)"),0,1000,NULL,NULL);assert(r);g_variant_unref(r);}
 const char*xml="<node><interface name='" UP ".Device'><property name='IsPresent' type='b' access='read'/><property name='Type' type='u' access='read'/><property name='Percentage' type='d' access='read'/><property name='State' type='u' access='read'/><property name='TimeToEmpty' type='x' access='read'/><property name='TimeToFull' type='x' access='read'/></interface><interface name='" PPD "'><property name='ActiveProfile' type='s' access='readwrite'/><property name='Profiles' type='aa{sv}' access='read'/></interface><interface name='" NM "'><property name='PrimaryConnectionType' type='s' access='read'/><property name='WirelessHardwareEnabled' type='b' access='read'/><property name='WirelessEnabled' type='b' access='read'/></interface></node>";
 GDBusNodeInfo*i=g_dbus_node_info_new_for_xml(xml,NULL);assert(i);
 const char*paths[]={UP_PATH,PPD_PATH,NM_PATH};for(int j=0;j<3;j++)assert(g_dbus_connection_register_object(b,paths[j],i->interfaces[j],&table,NULL,NULL,NULL));
 assert(write(ready,"x",1)==1);close(ready);GMainLoop*loop=g_main_loop_new(NULL,FALSE);g_main_loop_run(loop);
}
int main(void){
 const char*private=getenv("SANGUI_PRIVATE_POWER_BUS");assert(private&&!strcmp(private,"1"));const char*address=getenv("DBUS_SESSION_BUS_ADDRESS");assert(address);assert(setenv("DBUS_SYSTEM_BUS_ADDRESS",address,1)==0);
 char*tmp=g_dir_make_tmp("sangui-power-test-XXXXXX",NULL);assert(tmp);
 const char*keys[]={"SANGUI_POWER_DESKTOP","SANGUI_POWER_CHARGING","SANGUI_POWER_UNKNOWN","SANGUI_PRIMARY_WIFI","SANGUI_PRIMARY_OTHER"};char*markers[5];for(int i=0;i<5;i++){markers[i]=g_build_filename(tmp,keys[i],NULL);assert(setenv(keys[i],markers[i],1)==0);}
 int fds[2];assert(pipe(fds)==0);pid_t child=fork();assert(child>=0);
 if(!child){close(fds[0]);server(fds[1]);_exit(0);}close(fds[1]);char ch;assert(read(fds[0],&ch,1)==1);close(fds[0]);
 assert(sangui_shm_cc_battery_time()==-1&&sangui_shm_cc_network_type()==-1);
 sangui_shm_cc_enable(CC_POWER_MASK|CC_WIFI_MASK);
 int row[CC_FIELDS];sangui_shm_cc_snapshot(row,CC_FIELDS);
 assert(row[CC_BATTERY]==76&&row[CC_CHARGING]==2&&row[CC_PROFILE]==1&&row[CC_PROFILES]==3);
 assert(sangui_shm_cc_battery_time()==12000&&sangui_shm_cc_network_type()==1&&row[CC_WIFI]==0);
 uint32_t rev=sangui_shm_cc_revision();assert(g_file_set_contents(markers[1],"1",1,NULL));sangui_shm_cc_refresh(CC_POWER_MASK);
 assert(sangui_shm_cc_battery_time()==3600&&sangui_shm_cc_revision()!=rev);
 assert(g_file_set_contents(markers[2],"1",1,NULL));sangui_shm_cc_refresh(CC_POWER_MASK);assert(sangui_shm_cc_battery_time()==-1);
 assert(sangui_shm_cc_action(CC_PROFILE,2)<0&&sangui_shm_cc_action(CC_PROFILE,0)==0);
 assert(g_file_set_contents(markers[0],"1",1,NULL));sangui_shm_cc_refresh(CC_POWER_MASK);sangui_shm_cc_snapshot(row,CC_FIELDS);
 assert(row[CC_BATTERY]==-1&&row[CC_CHARGING]==-1&&row[CC_PROFILES]==3&&row[CC_PROFILE]==0&&sangui_shm_cc_battery_time()==-1);
 assert(g_file_set_contents(markers[3],"1",1,NULL));sangui_shm_cc_refresh(CC_WIFI_MASK);sangui_shm_cc_snapshot(row,CC_FIELDS);assert(row[CC_WIFI]==1&&sangui_shm_cc_network_type()==2);
 assert(g_file_set_contents(markers[4],"1",1,NULL));sangui_shm_cc_refresh(CC_WIFI_MASK);assert(sangui_shm_cc_network_type()==0);
 sangui_shm_cc_enable(0);assert(sangui_shm_cc_battery_time()==-1&&sangui_shm_cc_network_type()==-1);
 kill(child,SIGTERM);waitpid(child,NULL,0);for(int i=0;i<5;i++){unlink(markers[i]);g_free(markers[i]);}rmdir(tmp);g_free(tmp);
 puts("Private UPower/PPD/NM: positive reported time only, no battery desktop preserves advertised profiles, explicit selection and actual primary network type");
}
