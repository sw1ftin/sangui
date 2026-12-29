#include "google_calendar_source_picker.h"
#include <string.h>
typedef struct {char *id,*label;} GoogleOption;
static void option_free(gpointer p){GoogleOption*o=p;if(o){g_free(o->id);g_free(o->label);g_free(o);}}
static const char*field(const uint8_t*data,size_t len,size_t*at,size_t limit){
 if(*at>=len)return NULL;const uint8_t*start=data+*at,*end=memchr(start,0,len-*at);if(!end||end==start||(size_t)(end-start)>limit||!g_utf8_validate((const char*)start,end-start,NULL))return NULL;
 for(const char*p=(const char*)start;p<(const char*)end;p=g_utf8_next_char(p)){gunichar c=g_utf8_get_char(p);if(g_unichar_iscntrl(c)||c==0x202e||c==0x202d||c==0x202a||c==0x202b||c==0x202c||(c>=0x2066&&c<=0x2069))return NULL;}
 *at=(size_t)(end-data)+1;return (const char*)start;
}
GPtrArray *google_source_options_parse(const uint8_t*data,size_t len){
 if((len&&!data)||len>500u*1026u)return NULL;GPtrArray*a=g_ptr_array_new_with_free_func(option_free);size_t at=0;
 while(at<len){const char*id=field(data,len,&at,512),*label=field(data,len,&at,512);if(!id||!label||a->len>=500||google_source_option_index(a,id)>0){g_ptr_array_unref(a);return NULL;}
  GoogleOption*o=g_new0(GoogleOption,1);o->id=g_strdup(id);o->label=g_strdup(label);g_ptr_array_add(a,o);
 }
 return a;
}
const char *google_source_option_id(GPtrArray*a,int index){if(index==0)return "";return a&&index>0&&(guint)index<=a->len?((GoogleOption*)g_ptr_array_index(a,index-1))->id:NULL;}
const char *google_source_option_label(GPtrArray*a,int index){if(index==0)return "Automatic";return a&&index>0&&(guint)index<=a->len?((GoogleOption*)g_ptr_array_index(a,index-1))->label:NULL;}
int google_source_option_index(GPtrArray*a,const char*id){if(!id||!*id)return 0;if(a)for(guint i=0;i<a->len;i++)if(!strcmp(((GoogleOption*)g_ptr_array_index(a,i))->id,id))return (int)i+1;return -1;}
