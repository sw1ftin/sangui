#define _GNU_SOURCE
#include "shortcuts.h"
#include <json-c/json.h>
#include <glib.h>
#include <stdbool.h>
#include <string.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/time.h>

/* Wire fields are text only, not a command, pathname, markup or script. */
static struct json_object*field(struct json_object*o,const char*name){
 struct json_object*v=NULL;
 return o&&json_object_object_get_ex(o,name,&v)?v:NULL;
}
static bool integer(struct json_object*o,const char*name,int32_t min,int32_t max,int32_t*out){
 struct json_object*v=field(o,name);
 if(!json_object_is_type(v,json_type_int))return false;
 int64_t n=json_object_get_int64(v);
 if(n<min||n>max)return false;
 *out=(int32_t)n;return true;
}
static bool flag(struct json_object*o,const char*name){
 struct json_object*v=field(o,name);
 return json_object_is_type(v,json_type_boolean)&&json_object_get_boolean(v);
}
static void safe_text(char*out,size_t cap,struct json_object*v){
 if(!json_object_is_type(v,json_type_string))return;
 const char*raw=json_object_get_string(v);
 size_t n=(size_t)json_object_get_string_len(v);
 /* Bound work even for long, hostile text. Truncated UTF-8 is repaired. */
 if(n>cap*4)n=cap*4;
 char*text=g_utf8_make_valid(raw,(gssize)n);
 size_t used=0;
 for(const char*p=text;*p;){
   const char*q=g_utf8_next_char(p);
   gunichar c=g_utf8_get_char(p);
   bool replaced=g_unichar_iscntrl(c)||g_unichar_type(c)==G_UNICODE_FORMAT||c==0x2028||c==0x2029;
   size_t len=replaced?1:(size_t)(q-p);
   if(used+len>=cap)break;
   if(replaced)out[used]=' ';else memcpy(out+used,p,len);
   used+=len;p=q;
 }
 out[used]=0;g_strstrip(out);g_free(text);
}
static void safe_arg(ShortcutRecord*r,struct json_object*v){
 if(!json_object_is_type(v,json_type_string))return;
 const char*s=json_object_get_string(v);
 size_t len=(size_t)json_object_get_string_len(v);
 if(!len||len>=sizeof r->safe_arg||strlen(s)!=len)return;
 if(!strcmp(r->dispatcher,"workspace")||!strcmp(r->dispatcher,"movetoworkspace")||
    !strcmp(r->dispatcher,"movetoworkspacesilent")||!strcmp(r->dispatcher,"focusmonitor")){
   size_t i=(s[0]=='+'||s[0]=='-')?1:0;
   if(i==len||len-i>6)return;
   for(;i<len;i++)if(s[i]<'0'||s[i]>'9')return;
 }else if(!strcmp(r->dispatcher,"movefocus")||!strcmp(r->dispatcher,"movewindow")||
          !strcmp(r->dispatcher,"swapwindow")||!strcmp(r->dispatcher,"movewindoworgroup")){
   if(len!=1||!strchr("lrud",s[0]))return;
 }else return;
 memcpy(r->safe_arg,s,len+1);
}
static bool parse_record(struct json_object*o,ShortcutRecord*r){
 if(!json_object_is_type(o,json_type_object)||!integer(o,"modmask",0,255,&r->mask))return false;
 r->keycode=-1;
 if(field(o,"keycode")&&!integer(o,"keycode",-1,65535,&r->keycode))return false;
 safe_text(r->key,sizeof r->key,field(o,"key"));
 safe_text(r->submap,sizeof r->submap,field(o,"submap"));
 safe_text(r->dispatcher,sizeof r->dispatcher,field(o,"dispatcher"));
 safe_text(r->description,sizeof r->description,field(o,"description"));
 r->flags=(flag(o,"release")?SHORTCUT_RELEASE:0)|(flag(o,"repeat")?SHORTCUT_REPEAT:0)|
  (flag(o,"locked")?SHORTCUT_LOCKED:0)|(flag(o,"mouse")?SHORTCUT_MOUSE:0)|
  ((flag(o,"catch_all")||flag(o,"catchall"))?SHORTCUT_CATCH_ALL:0)|
  (flag(o,"longPress")?SHORTCUT_LONG_PRESS:0)|(flag(o,"non_consuming")?SHORTCUT_NON_CONSUMING:0);
 struct json_object*u=field(o,"submap_universal");
 if(flag(o,"submap_universal")||(json_object_is_type(u,json_type_string)&&!strcmp(json_object_get_string(u),"true")))r->flags|=SHORTCUT_UNIVERSAL;
 if((!*r->key&&r->keycode<=0&&!(r->flags&SHORTCUT_CATCH_ALL))||!*r->dispatcher)return false;
 safe_arg(r,field(o,"arg"));
 return true;
}
int shortcuts_parse(const char*wire,size_t length,ShortcutSnapshot*out){
 if(!out)return -1;
 memset(out,0,sizeof *out);
 if(!wire||!length||length>SHORTCUT_MAX_REPLY||memchr(wire,0,length))return -1;
 struct json_tokener*t=json_tokener_new_ex(24);if(!t)return -1;
 json_tokener_set_flags(t,JSON_TOKENER_STRICT|JSON_TOKENER_VALIDATE_UTF8);
 struct json_object*a=json_tokener_parse_ex(t,wire,(int)length);
 enum json_tokener_error error=json_tokener_get_error(t);
 size_t end=json_tokener_get_parse_end(t);
 json_tokener_free(t);
 while(end<length&&(wire[end]==' '||wire[end]=='\n'||wire[end]=='\r'||wire[end]=='\t'))end++;
 if(error!=json_tokener_success||end!=length||!json_object_is_type(a,json_type_array)){
   if(a)json_object_put(a);
   return -1;
 }
 size_t count=json_object_array_length(a);
 for(size_t i=0;i<count;i++){
   if(out->count>=SHORTCUT_MAX_COUNT){out->truncated=1;break;}
   ShortcutRecord r={0};
   if(!parse_record(json_object_array_get_idx(a,i),&r)){out->omitted++;continue;}
   out->records[out->count++]=r;
 }
 json_object_put(a);
 return 0;
}

/* Only a fixed read-only command can cross this transport. Truncated and
 * timed-out replies are rejected, never parsed as partial binding lists. */
int shortcuts_fetch_fd(int fd,ShortcutSnapshot*out){
 if(fd<0||!out)return -1;
 memset(out,0,sizeof *out);
 const char command[]="j/binds";
 struct timeval timeout={.tv_sec=0,.tv_usec=500000};
 if(setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof timeout)<0||
    setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&timeout,sizeof timeout)<0)return -1;
 size_t sent=0;
 while(sent<sizeof command-1){
   ssize_t n=send(fd,command+sent,sizeof command-1-sent,MSG_NOSIGNAL);
   if(n<0&&errno==EINTR)continue;
   if(n<=0)return -1;
   sent+=(size_t)n;
 }
 if(shutdown(fd,SHUT_WR)<0)return -1;
 char*wire=malloc(SHORTCUT_MAX_REPLY+1);if(!wire)return -1;
 size_t used=0;int result=-1;gint64 deadline=g_get_monotonic_time()+1000000;
 while(used<=SHORTCUT_MAX_REPLY){
   gint64 left=deadline-g_get_monotonic_time();if(left<=0)break;
   timeout.tv_sec=left/1000000;timeout.tv_usec=left%1000000;
   if(setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof timeout)<0)break;
   ssize_t n=read(fd,wire+used,SHORTCUT_MAX_REPLY+1-used);
   if(n<0&&errno==EINTR)continue;
   if(n<0)break;
   if(!n){result=shortcuts_parse(wire,used,out);break;}
   used+=(size_t)n;
 }
 free(wire);return result;
}
int shortcuts_fetch(ShortcutSnapshot*out){
 if(!out)return -1;
 memset(out,0,sizeof *out);
 const char*sig=getenv("HYPRLAND_INSTANCE_SIGNATURE"),*runtime=getenv("XDG_RUNTIME_DIR"),*niri=getenv("NIRI_SOCKET"),*mango=getenv("MANGO_INSTANCE_SIGNATURE");
 if(!sig||!*sig||!runtime||runtime[0]!='/'||(niri&&*niri)||(mango&&*mango))return -1;
 for(const char*p=sig;*p;p++)if(!g_ascii_isalnum(*p)&&*p!='_'&&*p!='-'&&*p!='.')return -1;
 if(!strcmp(sig,".")||!strcmp(sig,".."))return -1;
 struct sockaddr_un a={.sun_family=AF_UNIX};
 int n=snprintf(a.sun_path,sizeof a.sun_path,"%s/hypr/%s/.socket.sock",runtime,sig);
 if(n<0||(size_t)n>=sizeof a.sun_path)return -1;
 int fd=socket(AF_UNIX,SOCK_STREAM|SOCK_CLOEXEC,0);if(fd<0)return -1;
 struct timeval timeout={.tv_sec=0,.tv_usec=500000};
 int result=setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&timeout,sizeof timeout)==0&&
     connect(fd,(struct sockaddr*)&a,sizeof a)==0?shortcuts_fetch_fd(fd,out):-1;
 close(fd);return result;
}
static ShortcutSnapshot*current;
void sangui_shm_shortcuts_close(void){free(current);current=NULL;}
int32_t sangui_shm_shortcuts_load(void){
 sangui_shm_shortcuts_close();current=calloc(1,sizeof *current);
 return current?shortcuts_fetch(current):-1;
}
int32_t sangui_shm_shortcuts_fixture(void){
 sangui_shm_shortcuts_close();current=calloc(1,sizeof *current);if(!current)return -1;
 const char*rows="["
 "{\"modmask\":64,\"key\":\"Return\",\"description\":\"Open terminal\",\"dispatcher\":\"exec\",\"arg\":\"private-command\",\"submap\":\"reset\"},"
 "{\"modmask\":64,\"key\":\"Q\",\"description\":\"Close active window\",\"dispatcher\":\"__lua\",\"arg\":\"24\"},"
 "{\"modmask\":65,\"key\":\"Return\",\"description\":\"Open application launcher\",\"dispatcher\":\"exec\"},"
 "{\"modmask\":64,\"key\":\"Tab\",\"description\":\"Workspace overview\",\"dispatcher\":\"exec\"},"
 "{\"modmask\":64,\"key\":\"1\",\"dispatcher\":\"workspace\",\"arg\":\"1\"},"
 "{\"modmask\":65,\"key\":\"2\",\"dispatcher\":\"movetoworkspace\",\"arg\":\"2\"},"
 "{\"modmask\":0,\"key\":\"XF86AudioRaiseVolume\",\"description\":\"Volume up\",\"dispatcher\":\"exec\",\"repeat\":true},"
 "{\"modmask\":64,\"key\":\"Super_L\",\"description\":\"Start menu\",\"dispatcher\":\"exec\",\"release\":true},"
 "{\"modmask\":0,\"key\":\"L\",\"description\":\"Resize right\",\"dispatcher\":\"resizeactive\",\"submap\":\"resize\",\"repeat\":true},"
 "{\"modmask\":0,\"key\":\"Escape\",\"description\":\"Exit resize mode\",\"dispatcher\":\"submap\",\"submap\":\"resize\"},"
 "{\"modmask\":4,\"key\":\"\",\"keycode\":42,\"dispatcher\":\"__lua\"}]";
 return shortcuts_parse(rows,strlen(rows),current);
}
int32_t sangui_shm_shortcuts_count(void){return current?current->count:0;}
int32_t sangui_shm_shortcuts_omitted(void){return current?current->omitted:0;}
int32_t sangui_shm_shortcuts_truncated(void){return current?current->truncated:0;}
static const ShortcutRecord*entry(int32_t i){return current&&i>=0&&i<current->count?&current->records[i]:NULL;}
int32_t sangui_shm_shortcuts_number(int32_t i,int32_t field){
 const ShortcutRecord*r=entry(i);return !r?0:field==0?r->mask:field==1?r->keycode:r->flags;
}
static int32_t copy_text(uint8_t*out,uint64_t cap,const char*t){
 size_t n=strlen(t);if(n>cap){n=cap;while(n&&((unsigned char)t[n]&0xc0)==0x80)n--;}
 if(n)memcpy(out,t,n);
 return (int32_t)n;
}
int32_t sangui_shm_shortcuts_text(int32_t i,int32_t field,uint8_t*out,uint64_t cap){
 const ShortcutRecord*r=entry(i);if(!r||!out||cap>4096)return 0;
 const char*t=field==0?r->key:field==1?r->description:field==2?r->dispatcher:field==3?r->submap:r->safe_arg;
 return copy_text(out,cap,t);
}
int32_t sangui_shm_shortcuts_fold(const uint8_t*in,uint64_t n,uint8_t*out,uint64_t cap){
 if(!in||!out||n>2048||cap>4096||memchr(in,0,n)||!g_utf8_validate((const char*)in,n,NULL))return 0;
 char*t=g_utf8_casefold((const char*)in,n);int32_t result=copy_text(out,cap,t);g_free(t);return result;
}
