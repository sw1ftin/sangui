#define _POSIX_C_SOURCE 200809L
#include "brightness_devices.h"
#include <errno.h>
#include <fcntl.h>
#include <gio/gio.h>
#include <limits.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static bool name_valid(const char*n){
 size_t len=n?strnlen(n,96):0;if(!len||len>=96||n[0]=='.'||n[0]=='-')return false;
 for(size_t i=0;i<len;i++)if(!g_ascii_isalnum(n[i])&&!strchr("_.:+-",n[i]))return false;
 return true;
}
static bool keyboard_name(const char*n){
 const char*f=strrchr(n,':');if(!f)return false;f++;
 const char*prefix="kbd_backlight";size_t len=strlen(prefix);if(strncmp(f,prefix,len))return false;
 f+=len;if(!*f)return true;if(*f++!='-'||!*f)return false;
 for(;*f;f++)if(!g_ascii_isdigit(*f))return false;return true;
}
static int number_at(int fd,const char*name){
 char b[64];int child=openat(fd,name,O_RDONLY|O_CLOEXEC|O_NOFOLLOW);if(child<0)return -1;
 ssize_t n;do n=read(child,b,sizeof b-1);while(n<0&&errno==EINTR);close(child);
 if(n<=0||n==(ssize_t)sizeof b-1||memchr(b,0,(size_t)n))return -1;b[n]=0;
 if(!g_ascii_isdigit(b[0]))return -1;char*end;errno=0;long value=strtol(b,&end,10);
 if(errno||value<0||value>INT_MAX)return -1;
 while(*end&&g_ascii_isspace(*end))end++;return *end?-1:(int)value;
}
static const char*class_for(int kind){return kind==1?"backlight":kind==3?"leds":NULL;}
static bool read_device(const char*root,int kind,const char*name,struct brightness_device*out){
 const char*cls=class_for(kind);if(!root||!cls||!name_valid(name)||(kind==3&&!keyboard_name(name)))return false;
 char*path=g_build_filename(root,cls,name,NULL);int fd=open(path,O_RDONLY|O_DIRECTORY|O_CLOEXEC);g_free(path);if(fd<0)return false;
 struct stat st;int max=number_at(fd,"max_brightness"),value=kind==1?number_at(fd,"actual_brightness"):-1;
 if(value<0)value=number_at(fd,"brightness");bool valid=fstat(fd,&st)==0&&max>0&&value>=0&&value<=max;close(fd);
 if(!valid)return false;*out=(struct brightness_device){.kind=kind,.value=value,.max=max,.device=(uint64_t)st.st_dev,.inode=(uint64_t)st.st_ino};g_strlcpy(out->name,name,sizeof out->name);return true;
}
static int compare_device(const void*a,const void*b){const struct brightness_device*x=a,*y=b;if(x->kind!=y->kind)return x->kind-y->kind;return strcmp(x->name,y->name);}
int brightness_devices_read(const char*root,struct brightness_devices*out){
 if(!root||!out)return -1;memset(out,0,sizeof *out);
 for(int kind=1;kind<=3;kind+=2){char*path=g_build_filename(root,class_for(kind),NULL);GDir*d=g_dir_open(path,0,NULL);g_free(path);if(!d)continue;
  const char*name;int seen=0;while(seen++<128&&(name=g_dir_read_name(d))&&out->count<SANGUI_BRIGHTNESS_LIMIT){struct brightness_device row;if(!read_device(root,kind,name,&row))continue;
   bool duplicate=false;for(int i=0;i<out->count;i++)if(out->rows[i].device==row.device&&out->rows[i].inode==row.inode){duplicate=true;break;}
   if(!duplicate)out->rows[out->count++]=row;
  }g_dir_close(d);
 }
 qsort(out->rows,(size_t)out->count,sizeof out->rows[0],compare_device);return out->count;
}
int brightness_device_apply(const char*root,const struct brightness_device*target,int raw,brightness_dispatch dispatch,void*user){
 if(!target||!dispatch||!class_for(target->kind)||raw<0||raw>target->max||(target->kind==1&&!raw))return -1;
 struct brightness_device current;if(!read_device(root,target->kind,target->name,&current)||current.device!=target->device||current.inode!=target->inode||current.max!=target->max)return -1;
 char value[16];snprintf(value,sizeof value,"%d",raw);const char*const argv[]={"brightnessctl","-c",class_for(current.kind),"-d",current.name,"set",value,NULL};return dispatch(argv,user);
}
