#define _GNU_SOURCE
#include "input_snapshot.h"
#include <json-c/json.h>
#include <glib.h>
#include <math.h>
#include <errno.h>
#include <poll.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
typedef struct {const char*name;int type;double min,max;} Option;
static const Option options[INPUT_OPTION_COUNT]={
 {"input:sensitivity",INPUT_FLOAT,-1,1},{"input:accel_profile",INPUT_STRING,0,0},{"input:natural_scroll",INPUT_BOOL,0,1},
 {"input:touchpad:tap_to_click",INPUT_BOOL,0,1},{"input:touchpad:disable_while_typing",INPUT_BOOL,0,1},
 {"input:touchpad:natural_scroll",INPUT_BOOL,0,1},{"input:touchpad:scroll_factor",INPUT_FLOAT,0,100},
 {"input:touchpad:clickfinger_behavior",INPUT_BOOL,0,1},{"input:kb_layout",INPUT_STRING,0,0},
 {"input:repeat_rate",INPUT_INT,0,1000},{"input:repeat_delay",INPUT_INT,0,10000}
};
static struct json_object*field(struct json_object*o,const char*name){struct json_object*v=NULL;return o&&json_object_object_get_ex(o,name,&v)?v:NULL;}
static bool text(char*out,size_t cap,struct json_object*v){
 if(!json_object_is_type(v,json_type_string))return false;
 const char*s=json_object_get_string(v);size_t n=json_object_get_string_len(v);
 if(n>=cap||strlen(s)!=n||!g_utf8_validate(s,n,NULL))return false;
 for(const char*p=s;*p;p=g_utf8_next_char(p)){gunichar c=g_utf8_get_char(p);if(g_unichar_iscntrl(c)||g_unichar_type(c)==G_UNICODE_FORMAT||c==0x2028||c==0x2029)return false;}
 memcpy(out,s,n+1);return true;
}
static int tri(struct json_object*v){return json_object_is_type(v,json_type_boolean)?json_object_get_boolean(v):-1;}
static bool number(struct json_object*v,double lo,double hi,double*out){
 if(!json_object_is_type(v,json_type_double)&&!json_object_is_type(v,json_type_int))return false;
 double n=json_object_get_double(v);if(!isfinite(n)||n<lo||n>hi)return false;*out=n;return true;
}
static bool integer(struct json_object*v,int lo,int hi,int*out){
 if(!json_object_is_type(v,json_type_int))return false;
 int64_t n=json_object_get_int64(v);if(n<lo||n>hi)return false;*out=(int)n;return true;
}
/* Hyprland v0.57.2 devicesRequest emits bare 'none' for an absent
 * active_layout_index. Repair ONLY that exact object-member value outside
 * strings, preserving the unknown, then require strict complete JSON. */
static void normalize_none(char*s,size_t n){
 const char key[]="\"active_layout_index\"";
 for(size_t i=0;i<n;){
   if(s[i]!='"'){i++;continue;}
   size_t start=i++;
   while(i<n&&s[i]!='"'){if(s[i]=='\\'&&i+1<n)i+=2;else i++;}
   if(i>=n)break;i++;
   if(i-start!=sizeof key-1||memcmp(s+start,key,sizeof key-1))continue;
   size_t at=i;while(at<n&&g_ascii_isspace(s[at]))at++;
   if(at>=n||s[at++]!=':')continue;
   while(at<n&&g_ascii_isspace(s[at]))at++;
   if(at+4<=n&&!memcmp(s+at,"none",4)&&(at+4==n||g_ascii_isspace(s[at+4])||s[at+4]==','||s[at+4]=='}'))memcpy(s+at,"null",4);
 }
}
static struct json_object*parse(const char*wire,size_t len,bool repair){
 if(!wire||!len||len>INPUT_REPLY_LIMIT||memchr(wire,0,len))return NULL;
 char*copy=NULL;if(repair){copy=g_strndup(wire,len);normalize_none(copy,len);wire=copy;}
 struct json_tokener*t=json_tokener_new_ex(24);if(!t){g_free(copy);return NULL;}
 json_tokener_set_flags(t,JSON_TOKENER_STRICT|JSON_TOKENER_VALIDATE_UTF8);
 struct json_object*o=json_tokener_parse_ex(t,wire,(int)len);
 bool ok=json_tokener_get_error(t)==json_tokener_success;
 size_t end=json_tokener_get_parse_end(t);
 while(end<len&&(wire[end]==' '||wire[end]=='\t'||wire[end]=='\r'||wire[end]=='\n'))end++;
 json_tokener_free(t);g_free(copy);
 if(!ok||end!=len||!json_object_is_type(o,json_type_object)){if(o)json_object_put(o);return NULL;}
 return o;
}
int input_layout_count(const char*s){
 if(!s||!*s)return 0;int count=1;bool word=false;
 for(const char*p=s;*p;p++){if(*p==','){if(!word||count>=64)return 0;count++;word=false;}else if(!g_ascii_isspace(*p))word=true;}
 return word?count:0;
}
static bool device(struct json_object*o,int kind,InputDevice*d){
 if(!json_object_is_type(o,json_type_object)||!text(d->name,sizeof d->name,field(o,"name"))||!*d->name)return false;
 d->kind=kind;d->enabled=tri(field(o,"enabled"));d->main=-1;d->active_index=-1;
 if(kind==INPUT_POINTER){
    d->speed_known=number(field(o,"defaultSpeed"),-1,1,&d->speed);
    d->scroll_known=number(field(o,"scrollFactor"),-1,100,&d->scroll)&&(d->scroll>=0||d->scroll==-1);
 }else{
    text(d->layout,sizeof d->layout,field(o,"layout"));text(d->variant,sizeof d->variant,field(o,"variant"));
    text(d->options,sizeof d->options,field(o,"options"));text(d->active,sizeof d->active,field(o,"active_keymap"));
    d->main=tri(field(o,"main"));int layouts=input_layout_count(d->layout);
    int index;if(layouts>0&&integer(field(o,"active_layout_index"),0,layouts-1,&index))d->active_index=index;
 }
 return true;
}
int input_devices_parse(const char*wire,size_t n,InputSnapshot*out){
 if(!out)return -1;memset(out,0,sizeof *out);struct json_object*o=parse(wire,n,true);if(!o)return -1;
 struct json_object*a=field(o,"mice"),*b=field(o,"keyboards");
 if(!json_object_is_type(a,json_type_array)||!json_object_is_type(b,json_type_array)){json_object_put(o);return -1;}
 for(int kind=INPUT_POINTER;kind<=INPUT_KEYBOARD;kind++){
   struct json_object*rows=kind==INPUT_POINTER?a:b;
   for(size_t i=0;i<json_object_array_length(rows);i++){
      if(out->count>=INPUT_LIMIT){out->truncated=true;break;}
      InputDevice d={0};if(!device(json_object_array_get_idx(rows,i),kind,&d)){out->omitted++;continue;}
      out->devices[out->count++]=d;
   }
 }
 json_object_put(o);return 0;
}
static bool option_match(const char*a,const char*b){
 while(*a&&*b){char x=*a=='.'?':':*a,y=*b=='.'?':':*b;if(x!=y)return false;a++;b++;}return !*a&&!*b;
}
int input_option_parse(int id,const char*wire,size_t n,InputValue*out){
 if(!out)return -1;memset(out,0,sizeof *out);out->explicit_set=-1;
 if(id<0||id>=INPUT_OPTION_COUNT)return -1;
 struct json_object*o=parse(wire,n,false);if(!o)return -1;
 char name[128]={0};const Option*p=&options[id];
 bool ok=text(name,sizeof name,field(o,"option"))&&option_match(name,p->name);
 if(ok){
   out->explicit_set=tri(field(o,"set"));
   if(p->type==INPUT_BOOL){
      int a=tri(field(o,"bool")),b=-1;
      struct json_object*legacy=field(o,"int");bool old=integer(legacy,0,1,&b);
      if(field(o,"bool")&&a<0)ok=false;
      else if(a>=0&&old&&a!=b)ok=false;
      else if(a>=0)out->integer=a;
      else if(old)out->integer=b;
      else ok=false;
   }else if(p->type==INPUT_INT)ok=integer(field(o,"int"),(int)p->min,(int)p->max,&out->integer);
   else if(p->type==INPUT_FLOAT)ok=number(field(o,"float"),p->min,p->max,&out->number);
   else if(p->type==INPUT_STRING)ok=text(out->text,sizeof out->text,field(o,"str"));
 }
 json_object_put(o);
 if(!ok){memset(out,0,sizeof *out);out->explicit_set=-1;return -1;}
 out->type=p->type;return 0;
}
static gint64 time_left(gint64 end){return end-g_get_monotonic_time();}
static bool wait_io(int fd,short events,gint64 deadline){
 for(;;){gint64 left=time_left(deadline);if(left<=0)return false;
   struct pollfd p={.fd=fd,.events=events};int n=poll(&p,1,(int)((left+999)/1000));
   if(n<0&&errno==EINTR)continue;if(n<=0||p.revents&(POLLERR|POLLNVAL))return false;
   return (p.revents&(events|POLLHUP))!=0;
 }
}
static int exchange_fd(int fd,const char*cmd,char*out,size_t cap,int timeout_ms){
 if(fd<0||!cmd||!out||cap<2||cap>INPUT_REPLY_LIMIT+1||timeout_ms<=0||timeout_ms>2000)return -1;
 out[0]=0;
 gint64 deadline=g_get_monotonic_time()+(gint64)timeout_ms*1000;
 size_t size=strlen(cmd),sent=0,used=0;
 while(sent<size){
   if(!wait_io(fd,POLLOUT,deadline))return -1;
   ssize_t n=send(fd,cmd+sent,size-sent,MSG_DONTWAIT|MSG_NOSIGNAL);
   if(n<0&&(errno==EINTR||errno==EAGAIN))continue;if(n<=0)return -1;sent+=(size_t)n;
 }
 if(shutdown(fd,SHUT_WR)<0)return -1;
 while(used<cap-1){
   if(!wait_io(fd,POLLIN,deadline))return -1;
   ssize_t n=recv(fd,out+used,cap-1-used,MSG_DONTWAIT);
   if(n<0&&(errno==EINTR||errno==EAGAIN))continue;if(n<0)return -1;
   if(!n){out[used]=0;return (int)used;}used+=(size_t)n;
 }
 /* Never parse a reply that fills the entire limit without observed EOF. */
 return -1;
}

int input_query_fd(int fd,int id,bool legacy,char*out,size_t cap,int timeout_ms){
 if(id< -1||id>=INPUT_OPTION_COUNT)return -1;
 char cmd[128];
 if(id<0)snprintf(cmd,sizeof cmd,"j/devices");
 else {snprintf(cmd,sizeof cmd,"j/getoption %s",options[id].name);if(!legacy)for(char*p=cmd;*p;p++)if(*p==':')*p='.';}
 return exchange_fd(fd,cmd,out,cap,timeout_ms);
}
bool input_layout_device_name(const char*name){
 if(!name||!*name||strlen(name)>=192||!g_ascii_strcasecmp(name,"all")||!g_ascii_strcasecmp(name,"current"))return false;
 for(const unsigned char*p=(const unsigned char*)name;*p;p++)if(!g_ascii_isalnum(*p)&&*p!='_'&&*p!='-'&&*p!='.')return false;
 return true;
}
int input_layout_next_fd(int fd,const char*name,int timeout_ms){
 if(!input_layout_device_name(name))return -1;
 char cmd[240],reply[32];int n=snprintf(cmd,sizeof cmd,"/switchxkblayout %s next",name);
 if(n<0||(size_t)n>=sizeof cmd)return -1;
 n=exchange_fd(fd,cmd,reply,sizeof reply,timeout_ms);
 return (n==2&&!memcmp(reply,"ok",2))||(n==3&&!memcmp(reply,"ok\n",3))?0:-1;
}
static int connect_hypr(const struct sockaddr_un*a,gint64 deadline){
 int fd=socket(AF_UNIX,SOCK_STREAM|SOCK_CLOEXEC|SOCK_NONBLOCK,0);if(fd<0)return -1;
 if(connect(fd,(const struct sockaddr*)a,sizeof *a)==0)return fd;
 if(errno!=EINPROGRESS&&errno!=EAGAIN){close(fd);return -1;}
 int error=0;socklen_t len=sizeof error;
 if(!wait_io(fd,POLLOUT,deadline)||getsockopt(fd,SOL_SOCKET,SO_ERROR,&error,&len)<0||error){close(fd);return -1;}
 return fd;
}
static int query(const struct sockaddr_un*a,int id,bool legacy,char*wire,size_t cap,gint64 deadline,int limit){
 gint64 left=time_left(deadline);if(left<=0)return -1;
 gint64 request_end=g_get_monotonic_time()+(gint64)limit*1000;if(request_end>deadline)request_end=deadline;
 int fd=connect_hypr(a,request_end);if(fd<0)return -1;
 left=time_left(request_end);int n=left>0?input_query_fd(fd,id,legacy,wire,cap,(int)((left+999)/1000)):-1;
 close(fd);return n;
}
static int input_address(struct sockaddr_un*a){
 const char*sig=getenv("HYPRLAND_INSTANCE_SIGNATURE"),*runtime=getenv("XDG_RUNTIME_DIR"),*niri=getenv("NIRI_SOCKET"),*mango=getenv("MANGO_INSTANCE_SIGNATURE");
 if(!sig||!*sig||!runtime||runtime[0]!='/'||(niri&&*niri)||(mango&&*mango)||!strcmp(sig,".")||!strcmp(sig,".."))return -1;
 for(const char*p=sig;*p;p++)if(!g_ascii_isalnum(*p)&&*p!='_'&&*p!='-'&&*p!='.')return -1;
 *a=(struct sockaddr_un){.sun_family=AF_UNIX};int n=snprintf(a->sun_path,sizeof a->sun_path,"%s/hypr/%s/.socket.sock",runtime,sig);
 if(n<0||(size_t)n>=sizeof a->sun_path)return -1;
 return 0;
}
int input_devices_load(InputSnapshot*out){
 if(!out)return -1;memset(out,0,sizeof *out);
 struct sockaddr_un a;if(input_address(&a))return -1;
 char*wire=malloc(INPUT_REPLY_LIMIT+1);if(!wire)return -1;
 gint64 deadline=g_get_monotonic_time()+500000;
 int n=query(&a,-1,false,wire,INPUT_REPLY_LIMIT+1,deadline,500);
 int result=n>0?input_devices_parse(wire,(size_t)n,out):-1;free(wire);return result;
}
int input_layout_next_device(const char*name){
 if(!input_layout_device_name(name))return -1;
 struct sockaddr_un a;if(input_address(&a))return -1;
 gint64 deadline=g_get_monotonic_time()+500000;
 int fd=connect_hypr(&a,deadline);if(fd<0)return -1;
 gint64 left=time_left(deadline);int result=left>0?input_layout_next_fd(fd,name,(int)((left+999)/1000)):-1;
 close(fd);return result;
}
int input_snapshot_load(InputSnapshot*out){
 if(!out)return -1;memset(out,0,sizeof *out);
 struct sockaddr_un a;if(input_address(&a))return -1;
 int n;
 char*wire=malloc(INPUT_REPLY_LIMIT+1);if(!wire)return -1;
 gint64 deadline=g_get_monotonic_time()+1800000;
 n=query(&a,-1,false,wire,INPUT_REPLY_LIMIT+1,deadline,500);
 int result=n>0?input_devices_parse(wire,(size_t)n,out):-1;
 if(!result){
   /* Every option is independent. A missing or malformed response is unknown,
      never a guessed default. Use legacy alias only if needed. */
   for(int i=0;i<INPUT_OPTION_COUNT&&time_left(deadline)>0;i++){
      n=query(&a,i,false,wire,4096,deadline,100);
      if(n>0&&!input_option_parse(i,wire,(size_t)n,&out->options[i]))continue;
      n=query(&a,i,true,wire,4096,deadline,100);
      if(n>0)input_option_parse(i,wire,(size_t)n,&out->options[i]);
   }
 }
 free(wire);return result;
}
