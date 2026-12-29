#include "google_calendar_mutation.h"
#include <json-c/json.h>
#include <string.h>
#include <stdbool.h>
static bool bounded(const char*s,size_t cap,bool empty){
 if(!memchr(s,0,cap)||(!empty&&!*s)||!g_utf8_validate(s,-1,NULL))return false;
 for(const char*p=s;*p;p=g_utf8_next_char(p))if(g_unichar_iscntrl(g_utf8_get_char(p)))return false;
 return true;
}
static bool path(const char*s,size_t cap){return bounded(s,cap,false)&&strcmp(s,".")&&strcmp(s,"..");}
static bool etag(const char*s,size_t cap){
 if(!bounded(s,cap,false))return false;size_t n=strlen(s);if(n<3||s[0]!='"'||s[n-1]!='"')return false;
 for(size_t i=1;i<n-1;i++)if((unsigned char)s[i]<0x21||(unsigned char)s[i]>0x7e||s[i]=='"'||s[i]=='\\')return false;
 return true;
}
static bool creation_id(const char*s){if(strlen(s)!=32)return false;for(int i=0;i<32;i++)if(!g_ascii_isdigit(s[i])&&(s[i]<'a'||s[i]>'f'))return false;return true;}
static bool date(const char*s){
 if(strlen(s)!=10||s[4]!='-'||s[7]!='-')return false;for(int i=0;i<10;i++)if(i!=4&&i!=7&&!g_ascii_isdigit(s[i]))return false;
 int y=(s[0]-'0')*1000+(s[1]-'0')*100+(s[2]-'0')*10+s[3]-'0',m=(s[5]-'0')*10+s[6]-'0',d=(s[8]-'0')*10+s[9]-'0';return g_date_valid_dmy(d,m,y);
}
static bool datetime(const char*s,int64_t*out){
 size_t n=strlen(s);if(n!=20||s[10]!='T'||s[19]!='Z'||!g_ascii_isdigit(s[11])||!g_ascii_isdigit(s[12])||!g_ascii_isdigit(s[14])||!g_ascii_isdigit(s[15])||!g_ascii_isdigit(s[17])||!g_ascii_isdigit(s[18])||s[13]!=':'||s[16]!=':')return false;
 char d[11];memcpy(d,s,10);d[10]=0;if(!date(d))return false;GDateTime*t=g_date_time_new_from_iso8601(s,NULL);if(!t)return false;*out=g_date_time_to_unix(t);g_date_time_unref(t);return true;
}
static void key(json_object*o,const char*k,const char*v){json_object_object_add(o,k,json_object_new_string(v));}
static void endpoint(json_object*o,const char*k,const char*v,bool all_day){json_object*x=json_object_new_object();key(x,all_day?"date":"dateTime",v);json_object_object_add(o,k,x);}
void google_mutation_request_clear(GoogleMutationRequest*r){if(!r)return;g_free(r->url);g_free(r->body);g_free(r->etag);memset(r,0,sizeof *r);}
int google_mutation_request(const GoogleMutation*m,GoogleMutationRequest*r){
 if(!r)return -1;google_mutation_request_clear(r);
 if(!m||!m->enabled||!m->confirmed||!m->writable||(m->provider!=1&&m->provider!=2)||m->operation<1||m->operation>3||!google_mutation_scopes_valid(m->scopes)||
  (m->scopes&(m->provider==1?5:10))!=(m->provider==1?5:10)||!path(m->source,sizeof m->source)||!bounded(m->id,sizeof m->id,true)||!bounded(m->revision,sizeof m->revision,true)||
  !bounded(m->title,sizeof m->title,true)||!bounded(m->start,sizeof m->start,true)||!bounded(m->end,sizeof m->end,true)||!bounded(m->creation_id,sizeof m->creation_id,true))return -1;
 if(m->operation==GOOGLE_MUTATION_CREATE){if(*m->id||*m->revision||(m->provider==1?!creation_id(m->creation_id):*m->creation_id))return -1;}
 else if(*m->creation_id||!path(m->id,sizeof m->id)||!etag(m->revision,sizeof m->revision))return -1;
 int allowed=m->provider==1?3:7;
 if(m->operation==GOOGLE_MUTATION_DELETE){if(*m->title||*m->start||*m->end||m->kind||m->completed||m->fields)return -1;}
 else if(m->fields<=0||(m->fields&allowed)!=m->fields||(m->operation==GOOGLE_MUTATION_CREATE&&m->fields!=allowed)||
    ((m->fields&1)?(!*m->title||strlen(m->title)>256):*m->title)||(!(m->fields&2)&&(*m->start||*m->end))||(!(m->fields&4)&&m->completed))return -1;
 json_object*body=NULL;
 if(m->operation!=GOOGLE_MUTATION_DELETE){
  body=json_object_new_object();
  if(m->provider==1){
   int64_t a,b;bool all_day=m->kind==1;
   if(m->kind!=1&&m->kind!=2)goto fail;
   if(m->fields&1)key(body,"summary",m->title);
   if(m->fields&2){if(all_day?(!date(m->start)||!date(m->end)||strcmp(m->start,m->end)>=0):(!datetime(m->start,&a)||!datetime(m->end,&b)||a>=b))goto fail;endpoint(body,"start",m->start,all_day);endpoint(body,"end",m->end,all_day);}
   if(m->operation==GOOGLE_MUTATION_CREATE)key(body,"id",m->creation_id);
  }else{
   if(m->kind!=3||*m->end||(*m->start&&!date(m->start)))goto fail;
   if(m->fields&1)key(body,"title",m->title);
   if(m->fields&4)key(body,"status",m->completed?"completed":"needsAction");
   if(m->fields&2){if(*m->start){char due[32];g_snprintf(due,sizeof due,"%sT00:00:00Z",m->start);key(body,"due",due);}else if(m->operation==GOOGLE_MUTATION_PATCH)json_object_object_add(body,"due",NULL);}
  }
  r->body=g_strdup(json_object_to_json_string_ext(body,JSON_C_TO_STRING_PLAIN));json_object_put(body);body=NULL;
 }
 char*source=g_uri_escape_string(m->source,NULL,FALSE),*id=*m->id?g_uri_escape_string(m->id,NULL,FALSE):NULL;
 r->url=g_strdup_printf(m->provider==1?"https://www.googleapis.com/calendar/v3/calendars/%s/events%s%s":"https://tasks.googleapis.com/tasks/v1/lists/%s/tasks%s%s",source,id?"/":"",id?id:"");
 g_free(source);g_free(id);r->etag=*m->revision?g_strdup(m->revision):NULL;r->operation=m->operation;return 0;
 fail:if(body)json_object_put(body);google_mutation_request_clear(r);return -1;
}
int google_mutation_status(int op,int transport,long http){
 if(transport)return 3; /* May already be committed. Never replay automatically. */
 if(http==412||http==409||http==404||http==410)return 2;
 if(http==401||http==403)return 4;
 if(http>=200&&http<300&&(op==GOOGLE_MUTATION_DELETE||http!=204))return 0;
 return http==429||http>=500?3:1;
}
