#define _POSIX_C_SOURCE 200809L
#include "../native/brightness_devices.h"
#include <assert.h>
#include <gio/gio.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static char *device(const char* root,const char* cls,const char* name,const char* value,const char* max){
 char*p=g_build_filename(root,cls,name,NULL);assert(!g_mkdir_with_parents(p,0700));
 char*b=g_build_filename(p,"brightness",NULL),*m=g_build_filename(p,"max_brightness",NULL);
 assert(g_file_set_contents(b,value,-1,NULL)&&g_file_set_contents(m,max,-1,NULL));g_free(b);g_free(m);return p;
}
static void remove_device(char*p){char*b=g_build_filename(p,"brightness",NULL),*m=g_build_filename(p,"max_brightness",NULL);unlink(b);unlink(m);rmdir(p);g_free(b);g_free(m);g_free(p);}
static int calls;
static int fake_dispatch(const char*const*argv,void*data){
 const char*kind=data;assert(!strcmp(argv[0],"brightnessctl")&&!strcmp(argv[1],"-c")&&!strcmp(argv[2],kind)&&!strcmp(argv[3],"-d")&&!strcmp(argv[5],"set")&&!argv[7]);
 if(!strcmp(kind,"backlight")){assert(!strcmp(argv[4],"intel_backlight")&&!strcmp(argv[6],"1"));}
 else {assert(!strcmp(argv[4],"platform::kbd_backlight")&&!strcmp(argv[6],"0"));}
 calls++;return 0;
}
int main(void){
 char*root=g_dir_make_tmp("sangui-brightness-devices-XXXXXX",NULL);assert(root);
 char*i=device(root,"backlight","intel_backlight","2\n","3\n");
 char*k=device(root,"leds","platform::kbd_backlight","1\n","2\n");
 char*other=device(root,"leds","input0::capslock","1\n","1\n");
 char*bad=device(root,"backlight","bad*name","1\n","1\n");
 char*mal=device(root,"backlight","malformed","1junk\n","2\n");
 struct brightness_devices listed;assert(brightness_devices_read(root,&listed)==2&&listed.count==2);
 const struct brightness_device *display=&listed.rows[0],*keyboard=&listed.rows[1];
 assert(display->kind==1&&display->value==2&&display->max==3&&!strcmp(display->name,"intel_backlight"));
 assert(keyboard->kind==3&&keyboard->value==1&&keyboard->max==2&&!strcmp(keyboard->name,"platform::kbd_backlight"));
 assert(brightness_device_apply(root,display,0,fake_dispatch,"backlight")<0&&calls==0);
 assert(!brightness_device_apply(root,display,1,fake_dispatch,"backlight")&&calls==1);
 assert(!brightness_device_apply(root,keyboard,0,fake_dispatch,"leds")&&calls==2);
 assert(brightness_device_apply(root,display,4,fake_dispatch,"backlight")<0&&calls==2);
 char*move=g_build_filename(root,"old",NULL);assert(!rename(i,move));char*replacement=device(root,"backlight","intel_backlight","2\n","3\n");
 assert(brightness_device_apply(root,display,1,fake_dispatch,"backlight")<0&&calls==2);
 remove_device(replacement);remove_device(move);g_free(i);remove_device(k);remove_device(other);remove_device(bad);remove_device(mal);
 char*b=g_build_filename(root,"backlight",NULL),*l=g_build_filename(root,"leds",NULL);rmdir(b);rmdir(l);rmdir(root);g_free(b);g_free(l);g_free(root);
 puts("brightness: exact observed kernel backlight and keyboard LED, bounded raw writes, rejected stale identity and non-keyboard/malformed devices");
}
