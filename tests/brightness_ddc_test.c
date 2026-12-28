#define _POSIX_C_SOURCE 200809L
#include "../native/brightness_devices.h"
#include <assert.h>
#include <gio/gio.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void write_edid(const char*path,unsigned variant){
 unsigned char bytes[128]={0,255,255,255,255,255,255,0};bytes[8]=(unsigned char)variant;bytes[57]=0xfc;memcpy(bytes+59,"Desk Monitor\n",13);unsigned sum=0;for(int i=0;i<127;i++)sum+=bytes[i];bytes[127]=(unsigned char)(0-sum);
 assert(g_file_set_contents(path,(const char*)bytes,sizeof bytes,NULL));
}
struct exchange {int reads,writes,raw,max;const char*edid;int mutate;};
static int fake_exchange(const char*const*argv,char*out,size_t cap,void*data){
 struct exchange*x=data;assert(!strcmp(argv[0],"ddcutil")&&!strcmp(argv[2],"--bus")&&!strcmp(argv[3],"7"));
 if(!strcmp(argv[1],"getvcp")){assert(!strcmp(argv[4],"--terse")&&!strcmp(argv[5],"10")&&!argv[6]);x->reads++;if(x->mutate)write_edid(x->edid,4);assert(snprintf(out,cap,"VCP 10 C %d %d\n",x->raw,x->max)>0);return 0;}
 assert(!strcmp(argv[1],"setvcp")&&!strcmp(argv[4],"10")&&!argv[6]);x->writes++;x->raw=atoi(argv[5]);return 0;
}
int main(void){
 char*root=g_dir_make_tmp("sangui-brightness-ddc-XXXXXX",NULL);assert(root);
 char*drm=g_build_filename(root,"drm",NULL),*connector=g_build_filename(drm,"card0-DP-1",NULL),*bus=g_build_filename(root,"i2c-7",NULL);
 assert(!g_mkdir_with_parents(connector,0700)&&!g_mkdir_with_parents(bus,0700));
 char*status=g_build_filename(connector,"status",NULL),*edid=g_build_filename(connector,"edid",NULL),*ddc=g_build_filename(connector,"ddc",NULL);
 assert(g_file_set_contents(status,"connected\n",-1,NULL));write_edid(edid,1);assert(!symlink(bus,ddc));
 struct brightness_ddc_list found;assert(brightness_ddc_read(drm,&found)==1&&found.count==1);
 struct brightness_ddc observed=found.rows[0];assert(observed.bus==7&&!strcmp(observed.connector,"card0-DP-1")&&strlen(observed.edid_sha256)==64&&!strcmp(observed.model,"Desk Monitor"));
 assert(brightness_ddc_matches(drm,&observed));
 struct exchange exchange={.raw=50,.max=100,.edid=edid};struct brightness_ddc_value value;
 assert(!brightness_ddc_probe(drm,&observed,fake_exchange,&exchange,&value)&&value.raw==50&&value.max==100&&exchange.reads==1&&!exchange.writes);
 assert(brightness_ddc_apply(drm,&observed,0,100,fake_exchange,&exchange,&value)<0&&!exchange.writes);
 assert(brightness_ddc_apply(drm,&observed,60,99,fake_exchange,&exchange,&value)<0&&!exchange.writes);
 assert(!brightness_ddc_apply(drm,&observed,60,100,fake_exchange,&exchange,&value)&&exchange.writes==1&&value.raw==60);
 exchange.mutate=1;assert(brightness_ddc_apply(drm,&observed,40,100,fake_exchange,&exchange,&value)<0&&exchange.writes==1);
 exchange.mutate=0;write_edid(edid,1);
 char*ambiguous=g_build_filename(drm,"card0-HDMI-A-1",NULL);assert(!g_mkdir_with_parents(ambiguous,0700));
 char*as=g_build_filename(ambiguous,"status",NULL),*ae=g_build_filename(ambiguous,"edid",NULL),*ad=g_build_filename(ambiguous,"ddc",NULL);
 assert(g_file_set_contents(as,"connected\n",-1,NULL)&&!symlink(bus,ad));write_edid(ae,3);
 assert(brightness_ddc_read(drm,&found)==0&&!brightness_ddc_matches(drm,&observed));
 unlink(as);unlink(ae);unlink(ad);rmdir(ambiguous);g_free(as);g_free(ae);g_free(ad);g_free(ambiguous);
 write_edid(edid,2);assert(!brightness_ddc_matches(drm,&observed));write_edid(edid,1);assert(brightness_ddc_matches(drm,&observed));
 assert(g_file_set_contents(status,"disconnected\n",-1,NULL));assert(!brightness_ddc_matches(drm,&observed)&&brightness_ddc_read(drm,&found)==0);
 assert(g_file_set_contents(status,"connected\n",-1,NULL));assert(g_file_set_contents(edid,"invalid",-1,NULL));assert(brightness_ddc_read(drm,&found)==0);write_edid(edid,1);
 assert(!unlink(ddc));char*bus2=g_build_filename(root,"i2c-8",NULL);assert(!g_mkdir_with_parents(bus2,0700)&&!symlink(bus2,ddc));assert(!brightness_ddc_matches(drm,&observed));
 assert(brightness_ddc_read(drm,&found)==1&&found.rows[0].bus==8);
 unlink(ddc);unlink(edid);unlink(status);rmdir(connector);rmdir(drm);rmdir(bus);rmdir(bus2);rmdir(root);
 g_free(root);g_free(drm);g_free(connector);g_free(bus);g_free(bus2);g_free(status);g_free(edid);g_free(ddc);
 puts("brightness: DDC target identity bound to actual connected DRM connector, valid EDID and I2C device; stale EDID/bus/connection rejected");
}
