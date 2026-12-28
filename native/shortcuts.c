#include "shortcuts.h"
#include <json-c/json.h>
#include <glib.h>
#include <stdbool.h>
#include <string.h>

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
