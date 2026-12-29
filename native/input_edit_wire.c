#define _GNU_SOURCE
#include "input_edit_wire.h"
#include "input_snapshot.h"
#include <errno.h>
#include <fcntl.h>
#include <glib.h>
#include <json-c/json.h>
#include <math.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

/* Typed options are shared by the private runtime wire and generated Lua export. */
static const char*const option[INPUT_OPTION_COUNT]={
 [INPUT_SENSITIVITY]="input.sensitivity",[INPUT_ACCEL]="input.accel_profile",
 [INPUT_NATURAL]="input.natural_scroll",[INPUT_TAP]="input.touchpad.tap_to_click",
 [INPUT_DWT]="input.touchpad.disable_while_typing",[INPUT_TOUCH_NATURAL]="input.touchpad.natural_scroll",
 [INPUT_TOUCH_SCROLL]="input.touchpad.scroll_factor",[INPUT_CLICKFINGER]="input.touchpad.clickfinger_behavior",
 [INPUT_REPEAT_RATE]="input.repeat_rate",[INPUT_REPEAT_DELAY]="input.repeat_delay"
};
static bool valid(int id,int v){
 switch(id){
 case INPUT_SENSITIVITY:return v>=-100&&v<=100;
 case INPUT_ACCEL:case INPUT_NATURAL:case INPUT_TAP:case INPUT_DWT:case INPUT_TOUCH_NATURAL:case INPUT_CLICKFINGER:return v==0||v==1;
 case INPUT_TOUCH_SCROLL:return v>=10&&v<=500;
 case INPUT_REPEAT_RATE:return v>=1&&v<=100;
 case INPUT_REPEAT_DELAY:return v>=100&&v<=2000;
 default:return false;
 }
}
static bool supported(int id){return id>=0&&id<INPUT_OPTION_COUNT&&option[id]!=NULL;}
static bool equal(InputEditPeer a,InputEditPeer b){return a.pid==b.pid&&a.uid==b.uid&&a.started==b.started;}
static uint64_t start_ticks(pid_t pid){
 char path[64],buf[4096];int n=snprintf(path,sizeof path,"/proc/%ld/stat",(long)pid);
 if(n<=0||(size_t)n>=sizeof path)return 0;
 int fd=open(path,O_RDONLY|O_CLOEXEC|O_NOFOLLOW|O_NONBLOCK);if(fd<0)return 0;
 ssize_t got=read(fd,buf,sizeof buf-1);close(fd);if(got<=0||got==(ssize_t)sizeof buf-1)return 0;
 buf[got]=0;char*p=strrchr(buf,')');if(!p||p[1]!=' ')return 0;p+=2;
 for(int field=3;field<22;field++){p=strchr(p,' ');if(!p||!*++p)return 0;}
 if(!g_ascii_isdigit(*p))return 0;
 char*end=NULL;errno=0;unsigned long long v=strtoull(p,&end,10);
 return errno||!end||*end!=' '?0:(uint64_t)v;
}
static bool peer(int fd,InputEditPeer*out){
 struct ucred cred;socklen_t n=sizeof cred;
 if(getsockopt(fd,SOL_SOCKET,SO_PEERCRED,&cred,&n)<0||n!=sizeof cred||cred.uid!=geteuid()||cred.pid<=0)return false;
 uint64_t started=start_ticks(cred.pid);if(!started)return false;
 *out=(InputEditPeer){cred.pid,cred.uid,started};return true;
}
static bool ready(int fd,short events,gint64 end){
 for(;;){gint64 left=end-g_get_monotonic_time();if(left<=0)return false;
  struct pollfd p={.fd=fd,.events=events};int n=poll(&p,1,(int)((left+999)/1000));
  if(n<0&&errno==EINTR)continue;
  if(n<=0||(p.revents&(POLLERR|POLLNVAL)))return false;
  return (p.revents&(events|POLLHUP))!=0;
 }
}
/* Return -2 for identity mismatch; never send bytes to mismatched peers. */
static int exchange(InputEditWire wire,InputEditPeer*identity,const char*request,char*out,size_t cap,gint64 end){
 if(!wire.next||!identity||!request||!out||cap<2||g_get_monotonic_time()>=end)return -1;
 int fd=wire.next(wire.context);if(fd<0)return -1;
 int result=-1;InputEditPeer seen;
 if(!peer(fd,&seen))goto done;
 if(identity->pid&&!equal(*identity,seen)){result=-2;goto done;}
 *identity=seen;
 size_t sent=0,used=0,n=strlen(request);
 while(sent<n){
  if(!ready(fd,POLLOUT,end))goto done;
  ssize_t k=send(fd,request+sent,n-sent,MSG_DONTWAIT|MSG_NOSIGNAL);
  if(k<0&&(errno==EINTR||errno==EAGAIN))continue;
  if(k<=0)goto done;
  sent+=(size_t)k;
 }
 if(shutdown(fd,SHUT_WR)<0)goto done;
 while(used<cap-1){
  if(!ready(fd,POLLIN,end))goto done;
  ssize_t k=recv(fd,out+used,cap-1-used,MSG_DONTWAIT);
  if(k<0&&(errno==EINTR||errno==EAGAIN))continue;
  if(k<0)goto done;
  if(!k){if(memchr(out,0,used)||g_get_monotonic_time()>=end)goto done;out[used]=0;result=(int)used;goto done;}
  used+=(size_t)k;
 }
 done:close(fd);return result;
}
/* Upstream JSON replies in this subset have fixed ASCII keys and values.
 * Require the exact field count and quote count to reject duplicate keys and
 * escaped aliases before parsing. Do not silently downgrade to legacy formats. */
static struct json_object*object(const char*wire,size_t len,size_t quotes,size_t fields){
 size_t count=0;for(size_t i=0;i<len;i++){if(wire[i]=='\\')return NULL;if(wire[i]=='"')count++;}
 if(count!=quotes)return NULL;
 struct json_tokener*t=json_tokener_new_ex(8);if(!t)return NULL;
 json_tokener_set_flags(t,JSON_TOKENER_STRICT|JSON_TOKENER_VALIDATE_UTF8);
 struct json_object*o=json_tokener_parse_ex(t,wire,(int)len);
 bool ok=json_tokener_get_error(t)==json_tokener_success;
 size_t at=json_tokener_get_parse_end(t);while(at<len&&g_ascii_isspace(wire[at]))at++;
 ok=ok&&at==len&&json_object_is_type(o,json_type_object)&&(size_t)json_object_object_length(o)==fields;
 json_tokener_free(t);if(!ok){if(o)json_object_put(o);return NULL;}return o;
}
static bool string_eq(struct json_object*o,const char*key,const char*expected){
 struct json_object*v=NULL;return json_object_object_get_ex(o,key,&v)&&json_object_is_type(v,json_type_string)&&(size_t)json_object_get_string_len(v)==strlen(expected)&&!memcmp(json_object_get_string(v),expected,strlen(expected));
}
static bool typed(struct json_object*o,const char*key,enum json_type type){struct json_object*v=NULL;return json_object_object_get_ex(o,key,&v)&&json_object_is_type(v,type);}
static bool lua_status(const char*wire,size_t len){
 struct json_object*o=object(wire,len,8,2);if(!o)return false;
 bool ok=string_eq(o,"configProvider","lua")&&(string_eq(o,"backend","drm")||string_eq(o,"backend","wayland"));
 json_object_put(o);return ok;
}
static bool modern_value(int id,const char*reply,size_t n){
 struct json_object*o=object(reply,n,id==INPUT_ACCEL?10:8,3);if(!o)return false;
 bool ok=string_eq(o,"option",option[id])&&typed(o,"set",json_type_boolean);
 if(id==INPUT_ACCEL)ok=ok&&typed(o,"str",json_type_string);
 else if(id==INPUT_SENSITIVITY||id==INPUT_TOUCH_SCROLL)ok=ok&&(typed(o,"float",json_type_double)||typed(o,"float",json_type_int));
 else if(id==INPUT_REPEAT_RATE||id==INPUT_REPEAT_DELAY)ok=ok&&typed(o,"int",json_type_int);
 else ok=ok&&typed(o,"bool",json_type_boolean);
 json_object_put(o);return ok;
}
static bool units(int id,const char*reply,size_t n,int*out){
 InputValue v;if(!supported(id)||!modern_value(id,reply,n)||input_option_parse(id,reply,n,&v))return false;
 int value;
 switch(id){
 case INPUT_SENSITIVITY:case INPUT_TOUCH_SCROLL:{
  if(v.type!=INPUT_FLOAT||!isfinite(v.number))return false;
  double scaled=v.number*100.0,nearest=round(scaled);
  if(fabs(scaled-nearest)>0.000001||nearest< -100||nearest>500)return false;
  value=(int)nearest;break;
 }
 case INPUT_ACCEL:
  if(v.type!=INPUT_STRING)return false;
  if(!strcmp(v.text,"flat"))value=0;else if(!strcmp(v.text,"adaptive"))value=1;else return false;break;
 default:
  if(v.type!=((id==INPUT_REPEAT_RATE||id==INPUT_REPEAT_DELAY)?INPUT_INT:INPUT_BOOL))return false;
  value=v.integer;break;
 }
 if(!valid(id,value))return false;*out=value;return true;
}
static int read_value(InputEditWire wire,InputEditPeer*identity,int id,int*out,gint64 end){
 char reply[4096],request[128];
 int n=exchange(wire,identity,"j/status",reply,sizeof reply,end);
 if(n==-2)return EDIT_STALE;
 if(n<=0||!lua_status(reply,(size_t)n))return EDIT_UNAVAILABLE;
 int k=snprintf(request,sizeof request,"j/getoption %s",option[id]);if(k<0||(size_t)k>=sizeof request)return EDIT_UNAVAILABLE;
 n=exchange(wire,identity,request,reply,sizeof reply,end);
 if(n==-2)return EDIT_STALE;
 return n>0&&units(id,reply,(size_t)n,out)?EDIT_READY:EDIT_UNAVAILABLE;
}
bool input_edit_config_line(int id,int value,char*out,size_t cap){
 if(!valid(id,value))return false;
 char literal[32];int n;
 switch(id){
 case INPUT_SENSITIVITY:case INPUT_TOUCH_SCROLL:{
  unsigned magnitude=(unsigned)(value<0?-value:value);
  n=snprintf(literal,sizeof literal,"%s%u.%02u",value<0?"-":"",magnitude/100,magnitude%100);break;
 }
 case INPUT_ACCEL:n=snprintf(literal,sizeof literal,"\"%s\"",value?"adaptive":"flat");break;
 case INPUT_REPEAT_RATE:case INPUT_REPEAT_DELAY:n=snprintf(literal,sizeof literal,"%d",value);break;
 default:n=snprintf(literal,sizeof literal,"%s",value?"true":"false");break;
 }
 if(n<0||(size_t)n>=sizeof literal)return false;
 n=snprintf(out,cap,"hl.config({[\"%s\"]=%s})",option[id],literal);
 return n>0&&(size_t)n<cap;
}
static bool command(int id,int value,char*out,size_t cap){
 if(cap<7)return false;memcpy(out,"/eval ",6);return input_edit_config_line(id,value,out+6,cap-6);
}
static gint64 deadline(int milliseconds){return milliseconds>0&&milliseconds<=2000?g_get_monotonic_time()+(gint64)milliseconds*1000:0;}
int input_edit_wire_observe(InputEditWire wire,int id,InputEditSeen*out,int timeout_ms){
 if(!out)return EDIT_UNAVAILABLE;memset(out,0,sizeof *out);gint64 end=deadline(timeout_ms);
 if(!end||!supported(id))return EDIT_UNAVAILABLE;
 InputEditPeer identity={0};int value=0;int result=read_value(wire,&identity,id,&value,end);
 if(result==EDIT_READY)*out=(InputEditSeen){identity,id,value};return result;
}
int input_edit_wire_apply(InputEditWire wire,const InputEditSeen*expected,int target,int timeout_ms){
 gint64 end=deadline(timeout_ms);
 if(!end||!expected||!expected->peer.pid||!expected->peer.started||!valid(expected->id,expected->units)||!valid(expected->id,target))return EDIT_UNAVAILABLE;
 InputEditPeer identity=expected->peer;int fresh=0;int pre=read_value(wire,&identity,expected->id,&fresh,end);
 if(pre!=EDIT_READY)return pre;
 if(fresh!=expected->units)return EDIT_STALE;
 if(fresh==target)return EDIT_NO_CHANGE;
 char request[160],ack[32];if(!command(expected->id,target,request,sizeof request))return EDIT_UNAVAILABLE;
 int n=exchange(wire,&identity,request,ack,sizeof ack,end);
 bool agreed=(n==2&&!memcmp(ack,"ok",2))||(n==3&&!memcmp(ack,"ok\n",3));
 /* Even a negative reply can leave the compositor's effective value changed.
  * Observe if time remains, but never declare success or retry the write. */
 int after=read_value(wire,&identity,expected->id,&fresh,end);
 return agreed&&after==EDIT_READY&&fresh==target?EDIT_OBSERVED:EDIT_UNKNOWN;
}
