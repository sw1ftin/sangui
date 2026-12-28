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

static ssize_t bytes_at(int dir,const char*name,uint8_t*out,size_t limit){
 int fd=openat(dir,name,O_RDONLY|O_CLOEXEC|O_NOFOLLOW);if(fd<0)return -1;size_t total=0;
 while(total<limit){ssize_t n=read(fd,out+total,limit-total);if(n<0&&errno==EINTR)continue;if(n<0){close(fd);return -1;}if(n==0)break;total+=(size_t)n;}
 close(fd);return total==limit?-1:(ssize_t)total;
}
static bool drm_connector_name(const char*n){
 if(!name_valid(n)||strncmp(n,"card",4))return false;const char*p=n+4;if(!g_ascii_isdigit(*p))return false;
 while(g_ascii_isdigit(*p))p++;if(*p++!='-'||!*p)return false;
 if(g_str_has_prefix(p,"eDP-")||g_str_has_prefix(p,"LVDS-")||g_str_has_prefix(p,"DSI-"))return false;
 return true;
}
static int ddc_bus_number(const char*path){
 const char*n=strrchr(path,'/');n=n?n+1:path;if(strncmp(n,"i2c-",4))return -1;n+=4;if(!*n)return -1;int bus=0;
 for(;*n;n++){if(!g_ascii_isdigit(*n)||bus>6553)return -1;bus=bus*10+(*n-'0');}return bus<=65535?bus:-1;
}
static bool valid_edid(const uint8_t*data,ssize_t n){
 static const uint8_t header[]={0,255,255,255,255,255,255,0};
 if(n<128||n>1024||n%128||memcmp(data,header,sizeof header)||data[126]!=(uint8_t)(n/128-1))return false;
 for(ssize_t p=0;p<n;p+=128){unsigned sum=0;for(int i=0;i<128;i++)sum+=data[p+i];if(sum&255)return false;}return true;
}
static void edid_model(const uint8_t*data,char out[16]){
 for(int off=54;off<=108;off+=18){const uint8_t*d=data+off;if(d[0]||d[1]||d[2]||d[3]!=0xfc||d[4])continue;
  int n=0;for(int i=5;i<18;i++){unsigned c=d[i];if(c==10||c==0)break;if(c<32||c>126){n=0;break;}out[n++]=(char)c;}
  while(n>0&&out[n-1]==' ')n--;out[n]=0;if(n>0)return;
 }
}
static bool read_ddc(const char*root,const char*name,struct brightness_ddc*out){
 if(!root||!drm_connector_name(name))return false;
 char*path=g_build_filename(root,name,NULL);int fd=open(path,O_RDONLY|O_DIRECTORY|O_CLOEXEC);g_free(path);if(fd<0)return false;
 uint8_t status[32],edid[1025];ssize_t ns=bytes_at(fd,"status",status,sizeof status),ne=bytes_at(fd,"edid",edid,sizeof edid);
 if(ns!=9&&ns!=10){close(fd);return false;}if(memcmp(status,"connected",9)||(ns==10&&status[9]!='\n')||!valid_edid(edid,ne)){close(fd);return false;}
 char link[4096],again[4096];ssize_t n=readlinkat(fd,"ddc",link,sizeof link-1);if(n<=0||n==(ssize_t)sizeof link-1){close(fd);return false;}link[n]=0;
 int bus=ddc_bus_number(link);if(bus<0){close(fd);return false;}int b=openat(fd,"ddc",O_RDONLY|O_DIRECTORY|O_CLOEXEC);if(b<0){close(fd);return false;}
 struct stat cst,bst;bool valid=fstat(fd,&cst)==0&&fstat(b,&bst)==0;ssize_t second=readlinkat(fd,"ddc",again,sizeof again-1);valid=valid&&second==n&&!memcmp(link,again,(size_t)n);
 close(b);close(fd);if(!valid)return false;
 char*hash=g_compute_checksum_for_data(G_CHECKSUM_SHA256,edid,(gsize)ne);if(!hash)return false;
 *out=(struct brightness_ddc){.bus=(uint32_t)bus,.connector_device=(uint64_t)cst.st_dev,.connector_inode=(uint64_t)cst.st_ino,.bus_device=(uint64_t)bst.st_dev,.bus_inode=(uint64_t)bst.st_ino};
 g_strlcpy(out->connector,name,sizeof out->connector);g_strlcpy(out->edid_sha256,hash,sizeof out->edid_sha256);edid_model(edid,out->model);g_free(hash);return true;
}
static int compare_ddc(const void*a,const void*b){const struct brightness_ddc*x=a,*y=b;return strcmp(x->connector,y->connector);}
int brightness_ddc_read(const char*root,struct brightness_ddc_list*out){
 if(!root||!out)return -1;memset(out,0,sizeof *out);GDir*d=g_dir_open(root,0,NULL);if(!d)return 0;
 struct brightness_ddc candidates[SANGUI_BRIGHTNESS_LIMIT];int count=0,seen=0;const char*n;
 while((n=g_dir_read_name(d))){if(++seen>128){g_dir_close(d);return 0;}struct brightness_ddc row;if(read_ddc(root,n,&row)){if(count>=SANGUI_BRIGHTNESS_LIMIT){g_dir_close(d);return 0;}candidates[count++]=row;}}g_dir_close(d);
 for(int i=0;i<count;i++){bool ambiguous=false;for(int j=0;j<count;j++)if(i!=j&&(candidates[i].bus==candidates[j].bus||(candidates[i].bus_device==candidates[j].bus_device&&candidates[i].bus_inode==candidates[j].bus_inode))){ambiguous=true;break;}if(!ambiguous)out->rows[out->count++]=candidates[i];}
 qsort(out->rows,(size_t)out->count,sizeof out->rows[0],compare_ddc);return out->count;
}
int brightness_ddc_matches(const char*root,const struct brightness_ddc*target){
 if(!target||strnlen(target->edid_sha256,sizeof target->edid_sha256)!=64)return 0;
 struct brightness_ddc_list list;if(brightness_ddc_read(root,&list)<0)return 0;
 for(int i=0;i<list.count;i++){const struct brightness_ddc*r=&list.rows[i];if(name_valid(target->connector)&&!strcmp(r->connector,target->connector)&&r->bus==target->bus&&r->connector_device==target->connector_device&&r->connector_inode==target->connector_inode&&r->bus_device==target->bus_device&&r->bus_inode==target->bus_inode&&!strcmp(r->edid_sha256,target->edid_sha256))return 1;}
 return 0;
}

static int vcp_decimal(const char*s){size_t n=strlen(s);if(!n||n>5)return -1;int value=0;for(size_t i=0;i<n;i++){if(!g_ascii_isdigit(s[i]))return -1;value=value*10+s[i]-'0';}return value<=65535?value:-1;}
static bool vcp_value(const char*reply,struct brightness_ddc_value*out){
 size_t n=strnlen(reply,sizeof out->reply);if(!n||n>=sizeof out->reply)return false;
 char line[129];memcpy(line,reply,n+1);char*save=NULL,*tokens[5];char*p=strtok_r(line," \t\r\n\v\f",&save);int i=0;
 while(p&&i<5){tokens[i++]=p;p=strtok_r(NULL," \t\r\n\v\f",&save);}
 if(p||i!=5||strcmp(tokens[0],"VCP")||strcmp(tokens[1],"10")||strcmp(tokens[2],"C"))return false;
 int raw=vcp_decimal(tokens[3]),max=vcp_decimal(tokens[4]);if(raw<0||max<=0||raw>max)return false;
 *out=(struct brightness_ddc_value){.raw=raw,.max=max};memcpy(out->reply,reply,n+1);return true;
}
int brightness_ddc_probe(const char*root,const struct brightness_ddc*target,brightness_exchange exchange,void*user,struct brightness_ddc_value*out){
 if(!exchange||!out||!brightness_ddc_matches(root,target))return -1;
 char bus[16],reply[129]={0};snprintf(bus,sizeof bus,"%u",target->bus);const char*const argv[]={"ddcutil","getvcp","--bus",bus,"--terse","10",NULL};
 if(exchange(argv,reply,sizeof reply,user)<0||!brightness_ddc_matches(root,target)||!vcp_value(reply,out))return -1;return 0;
}
int brightness_ddc_apply(const char*root,const struct brightness_ddc*target,int raw,int observed_max,brightness_exchange exchange,void*user,struct brightness_ddc_value*out){
 if(!exchange||!out||raw<=0||observed_max<=0||raw>observed_max||observed_max>65535)return -1;
 struct brightness_ddc_value before;if(brightness_ddc_probe(root,target,exchange,user,&before)<0||before.max!=observed_max||!brightness_ddc_matches(root,target))return -1;
 char bus[16],value[16],reply[129]={0};snprintf(bus,sizeof bus,"%u",target->bus);snprintf(value,sizeof value,"%d",raw);const char*const argv[]={"ddcutil","setvcp","--bus",bus,"10",value,NULL};
 if(exchange(argv,reply,sizeof reply,user)<0)return -1;
 return brightness_ddc_probe(root,target,exchange,user,out);
}
