#define _POSIX_C_SOURCE 200809L
#include "../native/brightness_transport.h"
#include <assert.h>
#include <gio/gio.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static void file(const char*path,const char*contents,int mode){assert(g_file_set_contents(path,contents,-1,NULL));assert(!chmod(path,mode));}
static void ready_status(int expected){gint64 until=g_get_monotonic_time()+8000000;while(sangui_shm_brightness_status()==1&&g_get_monotonic_time()<until){while(g_main_context_iteration(NULL,FALSE)){}g_usleep(1000);}assert(sangui_shm_brightness_status()==expected);}
static void ready(void){ready_status(2);}
static void edid(const char*path,unsigned variant){unsigned char b[128]={0,255,255,255,255,255,255,0};b[8]=(unsigned char)variant;unsigned sum=0;for(int i=0;i<127;i++)sum+=b[i];b[127]=(unsigned char)(0-sum);assert(g_file_set_contents(path,(const char*)b,sizeof b,NULL));}
int main(void){
 char*root=g_dir_make_tmp("sangui-brightness-transport-XXXXXX",NULL);assert(root);
 char*cls=g_build_filename(root,"class",NULL),*drm=g_build_filename(root,"drm",NULL),*bin=g_build_filename(root,"bin",NULL);
 char*k=g_build_filename(cls,"leds","platform::kbd_backlight",NULL),*b=g_build_filename(cls,"backlight","intel_backlight",NULL);
 assert(!g_mkdir_with_parents(k,0700)&&!g_mkdir_with_parents(b,0700)&&!g_mkdir_with_parents(drm,0700)&&!g_mkdir_with_parents(bin,0700));
 char*kb=g_build_filename(k,"brightness",NULL),*km=g_build_filename(k,"max_brightness",NULL),*bb=g_build_filename(b,"brightness",NULL),*bm=g_build_filename(b,"max_brightness",NULL);
 file(kb,"1\n",0600);file(km,"3\n",0600);file(bb,"2\n",0600);file(bm,"3\n",0600);
 char*tool=g_build_filename(bin,"brightnessctl",NULL),*log=g_build_filename(root,"writes",NULL);
 char*connector=g_build_filename(drm,"card0-DP-1",NULL),*bus=g_build_filename(root,"i2c-7",NULL);assert(!g_mkdir_with_parents(connector,0700)&&!g_mkdir_with_parents(bus,0700));
 char*status=g_build_filename(connector,"status",NULL),*ed=g_build_filename(connector,"edid",NULL),*link=g_build_filename(connector,"ddc",NULL);file(status,"connected\n",0600);edid(ed,1);assert(!symlink(bus,link));
 char*ddc=g_build_filename(bin,"ddcutil",NULL),*value=g_build_filename(root,"ddc-value",NULL);file(value,"50\n",0600);
 file(ddc,"#!/bin/sh\n[ \"$2\" = --bus ] && [ \"$3\" = 7 ] || exit 8\nif [ \"$1\" = getvcp ]; then [ \"$4\" = --terse ] && [ \"$5\" = 10 ] || exit 9; printf 'VCP 10 C %s 100\\n' \"$(cat \"$SANGUI_FIXTURE_DDC\")\"; exit 0; fi\n[ \"$1\" = setvcp ] && [ \"$4\" = 10 ] || exit 9\nprintf '%s\\n' \"$5\" > \"$SANGUI_FIXTURE_DDC\"\nprintf 'ddcutil %s %s\\n' \"$3\" \"$5\" >> \"$SANGUI_FIXTURE_LOG\"\n",0700);
 g_setenv("SANGUI_FIXTURE_DDC",value,TRUE);
 file(tool,"#!/bin/sh\n[ \"$1\" = -c ] && [ \"$3\" = -d ] && [ \"$5\" = set ] || exit 8\nprintf '%s\\n' \"$6\" > \"$SANGUI_FIXTURE_CLASS/$2/$4/brightness\"\nprintf '%s %s %s\\n' \"$2\" \"$4\" \"$6\" >> \"$SANGUI_FIXTURE_LOG\"\n",0700);
 char*path=g_strconcat(bin,":",g_getenv("PATH"),NULL);g_setenv("PATH",path,TRUE);g_free(path);g_setenv("SANGUI_FIXTURE_CLASS",cls,TRUE);g_setenv("SANGUI_FIXTURE_LOG",log,TRUE);
 sangui_brightness_test_roots(cls,drm);assert(sangui_shm_brightness_action(0,1,1,0)<0);sangui_shm_brightness_enable(1);sangui_shm_brightness_refresh();ready();assert(sangui_shm_brightness_count()==3&&!g_file_test(log,G_FILE_TEST_EXISTS)&&sangui_shm_brightness_revision()>=5);
 int32_t row[5];assert(sangui_shm_brightness_row(0,row,5)==1&&row[0]==1&&row[1]==2&&row[2]==3&&row[3]==1&&row[4]>0);
 uint32_t rev=sangui_shm_brightness_revision();assert(sangui_shm_brightness_action(0,row[4],0,rev)<0&&sangui_shm_brightness_action(0,row[4],1,rev-1)<0&&!g_file_test(log,G_FILE_TEST_EXISTS));
 assert(!sangui_shm_brightness_action(0,row[4],1,rev));ready();assert(sangui_shm_brightness_row(0,row,5)==1&&row[1]==1);
 assert(sangui_shm_brightness_row(1,row,5)==1&&row[0]==3&&row[1]==1);assert(!sangui_shm_brightness_action(1,row[4],0,sangui_shm_brightness_revision()));ready();assert(sangui_shm_brightness_row(1,row,5)==1&&row[1]==0);
 assert(sangui_shm_brightness_row(2,row,5)==1&&row[0]==2&&row[1]==50&&row[2]==100&&row[3]==1);
 uint8_t reply[128];int n=sangui_shm_brightness_reply(2,reply,sizeof reply);assert(n==strlen("VCP 10 C 50 100\n")&&!memcmp(reply,"VCP 10 C 50 100\n",(size_t)n));
 assert(!sangui_shm_brightness_action(2,row[4],60,sangui_shm_brightness_revision()));ready();assert(sangui_shm_brightness_row(2,row,5)==1&&row[1]==60);
 edid(ed,2);assert(!sangui_shm_brightness_action(2,row[4],40,sangui_shm_brightness_revision()));ready_status(3);assert(sangui_shm_brightness_error()==BRIGHT_ERROR_CHANGED);
 file(tool,"#!/bin/sh\nprintf 'Permission denied\\n' >&2\nexit 1\n",0700);
 assert(sangui_shm_brightness_row(0,row,5)==1&&row[1]==1);assert(!sangui_shm_brightness_action(0,row[4],2,sangui_shm_brightness_revision()));ready_status(3);assert(sangui_shm_brightness_error()==BRIGHT_ERROR_ACCESS&&sangui_shm_brightness_row(0,row,5)==1&&row[1]==1);
 unlink(tool);assert(!sangui_shm_brightness_action(0,row[4],2,sangui_shm_brightness_revision()));ready_status(3);assert(sangui_shm_brightness_error()==BRIGHT_ERROR_NO_BRIGHTNESSCTL);
 sangui_shm_brightness_enable(0);assert(!sangui_shm_brightness_count()&&sangui_shm_brightness_action(0,1,1,sangui_shm_brightness_revision())<0);char*text=NULL;assert(g_file_get_contents(log,&text,NULL,NULL)&&!strcmp(text,"backlight intel_backlight 1\nleds platform::kbd_backlight 0\nddcutil 7 60\n"));g_free(text);
 unlink(ddc);unlink(tool);g_setenv("PATH",bin,TRUE);sangui_shm_brightness_enable(1);ready();assert(sangui_shm_brightness_count()==3);
 for(int i=0;i<3;i++){int32_t fields[6];assert(sangui_shm_brightness_row(i,fields,6)==1&&!fields[3]);if(fields[0]==2)assert(fields[1]==-1&&fields[2]==-1&&fields[5]==BRIGHT_ERROR_NO_DDCUTIL);else assert(fields[5]==BRIGHT_ERROR_NO_BRIGHTNESSCTL);}
 assert(sangui_shm_brightness_action(0,1,1,sangui_shm_brightness_revision())<0);sangui_shm_brightness_enable(0);
 unlink(value);unlink(status);unlink(ed);unlink(link);rmdir(connector);rmdir(bus);g_free(ddc);g_free(value);g_free(status);g_free(ed);g_free(link);g_free(connector);g_free(bus);
 unlink(tool);unlink(log);unlink(kb);unlink(km);unlink(bb);unlink(bm);rmdir(k);rmdir(b);char*cp=g_build_filename(cls,"leds",NULL);rmdir(cp);g_free(cp);cp=g_build_filename(cls,"backlight",NULL);rmdir(cp);g_free(cp);rmdir(cls);rmdir(drm);rmdir(bin);rmdir(root);
 g_free(root);g_free(cls);g_free(drm);g_free(bin);g_free(k);g_free(b);g_free(kb);g_free(km);g_free(bb);g_free(bm);g_free(tool);g_free(log);
 puts("brightness: isolated asynchronous transport, no hidden action, real exact argv, stale/display-zero rejection, observed keyboard off and targeted DDC, missing tools read-only");
}
