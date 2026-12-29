#include "google_calendar_json.h"
#include <json-c/json.h>
#include <string.h>

#define BODY_LIMIT (2u*1024u*1024u)
#define ROW_LIMIT 500u
#define ID_LIMIT 512u
#define TOKEN_LIMIT 2048u
#define TITLE_LIMIT 160u

static gboolean bounded(const char *s,size_t limit,gboolean empty){
 if(!s)return FALSE;size_t n=strlen(s);if(n>limit||(!empty&&!n)||!g_utf8_validate(s,-1,NULL))return FALSE;
 for(size_t i=0;i<n;i++)if((unsigned char)s[i]<32||(unsigned char)s[i]==127)return FALSE;
 return TRUE;
}
static gboolean string_field(json_object *obj,const char *key,const char **out,gboolean required){
 json_object *v=NULL;*out=NULL;
 if(!json_object_object_get_ex(obj,key,&v))return !required;
 if(!v||json_object_get_type(v)!=json_type_string)return FALSE;
 const char *s=json_object_get_string(v);size_t n=(size_t)json_object_get_string_len(v);
 if(!s||strlen(s)!=n||!g_utf8_validate(s,(gssize)n,NULL))return FALSE;
 *out=s;return TRUE;
}
static gboolean bool_field(json_object *obj,const char *key,gboolean *out){
 json_object *v=NULL;*out=FALSE;if(!json_object_object_get_ex(obj,key,&v))return TRUE;
 if(!v||json_object_get_type(v)!=json_type_boolean)return FALSE;
 *out=json_object_get_boolean(v);return TRUE;
}
static int digits(const char *p,size_t n){
 int v=0;for(size_t i=0;i<n;i++){if(p[i]<'0'||p[i]>'9')return -1;v=v*10+p[i]-'0';}return v;
}
static int64_t date_value(const char *s){
 if(!s||strlen(s)!=10||s[4]!='-'||s[7]!='-')return 0;
 int y=digits(s,4),m=digits(s+5,2),d=digits(s+8,2);
 if(y<1||y>9999||m<1||m>12||d<1||d>31||!g_date_valid_dmy((GDateDay)d,(GDateMonth)m,(GDateYear)y))return 0;
 GDate date;g_date_clear(&date,1);g_date_set_dmy(&date,(GDateDay)d,(GDateMonth)m,(GDateYear)y);return g_date_get_julian(&date);
}
static gboolean timestamp(const char *s,const char *zone,int64_t *value){
 if(!s)return FALSE;size_t n=strlen(s);if(n<19||n>64||s[10]!='T'||s[13]!=':'||s[16]!=':')return FALSE;
 char d[11];memcpy(d,s,10);d[10]=0;if(!date_value(d))return FALSE;
 int hour=digits(s+11,2),minute=digits(s+14,2),second=digits(s+17,2);
 if(hour<0||hour>23||minute<0||minute>59||second<0||second>59)return FALSE;
 size_t i=19;if(i<n&&s[i]=='.'){size_t start=++i;while(i<n&&g_ascii_isdigit(s[i]))i++;if(i==start||i-start>9)return FALSE;}
 GTimeZone *tz=NULL;
 if(i==n){
  if(!bounded(zone,128,FALSE))return FALSE;
  tz=g_time_zone_new_identifier(zone);if(!tz)return FALSE;
  GDateTime *naive=g_date_time_new_utc(digits(s,4),digits(s+5,2),digits(s+8,2),hour,minute,second);
  if(!naive){g_time_zone_unref(tz);return FALSE;}
  gint64 local=g_date_time_to_unix(naive);g_date_time_unref(naive);
  gint a=g_time_zone_find_interval(tz,G_TIME_TYPE_STANDARD,local),b=g_time_zone_find_interval(tz,G_TIME_TYPE_DAYLIGHT,local);
  if((a<0&&b<0)||(a>=0&&b>=0&&g_time_zone_get_offset(tz,a)!=g_time_zone_get_offset(tz,b))){g_time_zone_unref(tz);return FALSE;}
 }else if(s[i]=='Z'&&i+1==n){}else{
  if((s[i]!='+'&&s[i]!='-')||i+6!=n||s[i+3]!=':')return FALSE;
  int h=digits(s+i+1,2),m=digits(s+i+4,2);if(h<0||h>23||m<0||m>59)return FALSE;
 }
 GDateTime *dt=g_date_time_new_from_iso8601(s,tz);
 if(tz)g_time_zone_unref(tz);if(!dt)return FALSE;
 *value=g_date_time_to_unix(dt);g_date_time_unref(dt);
 return *value>=-62135596800LL&&*value<253402300800LL;
}
static char *display_title(const char *text,const char *fallback){
 if(!text)return g_strdup(fallback);GString *s=g_string_sized_new(TITLE_LIMIT);
 gboolean visible=FALSE;
 for(const char *p=text;*p;p=g_utf8_next_char(p)){
  gunichar c=g_utf8_get_char(p);
  if((c>=0x202a&&c<=0x202e)||(c>=0x2066&&c<=0x2069))continue;
  if(g_unichar_iscntrl(c)||c==0x2028||c==0x2029)c=' ';
  char utf[7];int len=g_unichar_to_utf8(c,utf);if(s->len+(size_t)len>TITLE_LIMIT)break;
  g_string_append_len(s,utf,len);if(!g_unichar_isspace(c)&&!g_unichar_iszerowidth(c))visible=TRUE;
 }
 char *v=g_string_free(s,FALSE);g_strstrip(v);if(!visible||!*v){g_free(v);return g_strdup(fallback);}return v;
}
static gboolean endpoint(json_object *obj,int32_t *kind,int64_t *value){
 if(!obj||json_object_get_type(obj)!=json_type_object)return FALSE;
 const char *date=NULL,*time=NULL,*zone=NULL;
 if(!string_field(obj,"date",&date,FALSE)||!string_field(obj,"dateTime",&time,FALSE)||!string_field(obj,"timeZone",&zone,FALSE)||!!date==!!time)return FALSE;
 if(date){*kind=1;*value=date_value(date);return *value>0;}
 *kind=2;return timestamp(time,zone,value);
}
static void record_free(gpointer p){
 GoogleRecord *r=p;if(!r)return;g_free(r->id);g_free(r->revision);g_free(r->title);g_free(r->series);g_free(r->parent);g_free(r);
}
void google_page_clear(GooglePage *p){
 if(!p)return;if(p->rows)g_ptr_array_unref(p->rows);g_free(p->next);g_free(p->cursor);memset(p,0,sizeof *p);
}
static GoogleRecord *record_parse(json_object *obj,int provider){
 if(!obj||json_object_get_type(obj)!=json_type_object)return NULL;
 const char *id=NULL,*rev=NULL,*title=NULL,*status=NULL,*updated=NULL,*series=NULL;
 gboolean deleted=FALSE;
 if(!string_field(obj,"id",&id,TRUE)||!bounded(id,ID_LIMIT,FALSE)||
    !string_field(obj,"etag",&rev,FALSE)||!string_field(obj,"status",&status,FALSE)||
    !string_field(obj,"updated",&updated,FALSE)||!bool_field(obj,"deleted",&deleted))return NULL;
 if(provider==1&&status&&!strcmp(status,"cancelled"))deleted=TRUE;
 GoogleRecord *r=g_new0(GoogleRecord,1);r->id=g_strdup(id);r->parent=g_strdup("");r->deleted=deleted;
 if(updated&&(!timestamp(updated,NULL,&r->updated)||r->updated<0))goto fail;
 if(deleted){r->revision=g_strdup(rev&&bounded(rev,ID_LIMIT,TRUE)?rev:"");r->title=g_strdup("");r->series=g_strdup("");return r;}
 if(!bounded(rev,ID_LIMIT,FALSE))goto fail;r->revision=g_strdup(rev);
 if(provider==1){
  json_object *a=NULL,*b=NULL,*original=NULL;int32_t end_kind=0;const char *event_type=NULL;
  if(status&&strcmp(status,"confirmed")&&strcmp(status,"tentative"))goto fail;
  if(!string_field(obj,"summary",&title,FALSE)||!string_field(obj,"recurringEventId",&series,FALSE)||!string_field(obj,"eventType",&event_type,FALSE))goto fail;
  if(!json_object_object_get_ex(obj,"start",&a)||!json_object_object_get_ex(obj,"end",&b)||
      !endpoint(a,&r->kind,&r->start)||!endpoint(b,&end_kind,&r->end)||r->kind!=end_kind||r->end<=r->start)goto fail;
  gboolean have_original=json_object_object_get_ex(obj,"originalStartTime",&original);
  if(!!series!=have_original||(series&&(!bounded(series,ID_LIMIT,FALSE)||!endpoint(original,&r->original_kind,&r->original_start))))goto fail;
  json_object *organizer=NULL,*attendees=NULL,*recurrence=NULL;gboolean self=FALSE,omitted=FALSE,locked=FALSE,private_copy=FALSE;
  gboolean have_organizer=json_object_object_get_ex(obj,"organizer",&organizer);
  gboolean have_attendees=json_object_object_get_ex(obj,"attendees",&attendees);
  gboolean have_recurrence=json_object_object_get_ex(obj,"recurrence",&recurrence);
  if((have_organizer&&(!organizer||json_object_get_type(organizer)!=json_type_object||!bool_field(organizer,"self",&self)))||
     (have_attendees&&(!attendees||json_object_get_type(attendees)!=json_type_array))||
     (have_recurrence&&(!recurrence||json_object_get_type(recurrence)!=json_type_array))||
     !bool_field(obj,"attendeesOmitted",&omitted)||!bool_field(obj,"locked",&locked)||!bool_field(obj,"privateCopy",&private_copy))goto fail;
  r->series=g_strdup(series?series:"");r->title=display_title(title,"Untitled event");
  r->editable=(!event_type||!strcmp(event_type,"default"))&&have_organizer&&self&&!series&&!have_recurrence&&!omitted&&!locked&&!private_copy&&(!have_attendees||json_object_array_length(attendees)==0);
 }else if(provider==2){
  const char *due=NULL,*parent=NULL;int64_t ignored;
  if(!status||(strcmp(status,"needsAction")&&strcmp(status,"completed"))||!string_field(obj,"title",&title,FALSE)||!string_field(obj,"due",&due,FALSE)||!string_field(obj,"parent",&parent,FALSE)||(parent&&(!bounded(parent,ID_LIMIT,FALSE)||!strcmp(parent,id))))goto fail;
  json_object *assignment=NULL;gboolean assigned=json_object_object_get_ex(obj,"assignmentInfo",&assignment);
  if(assigned&&(!assignment||json_object_get_type(assignment)!=json_type_object))goto fail;
  if(parent){g_free(r->parent);r->parent=g_strdup(parent);}
  r->kind=3;r->editable=!assigned;r->completed=!strcmp(status,"completed");r->series=g_strdup("");r->title=display_title(title,"Untitled task");
  if(due){if(!timestamp(due,NULL,&ignored))goto fail;char d[11];memcpy(d,due,10);d[10]=0;r->start=date_value(d);if(!r->start)goto fail;}
 }else goto fail;
 return r;
fail:record_free(r);return NULL;
}
static json_object *parse_object(const uint8_t *body,size_t length){
 if(!body||!length||length>BODY_LIMIT||memchr(body,0,length))return NULL;
 struct json_tokener *t=json_tokener_new_ex(32);if(!t)return NULL;
 json_tokener_set_flags(t,JSON_TOKENER_STRICT|JSON_TOKENER_VALIDATE_UTF8);
 json_object *obj=json_tokener_parse_ex(t,(const char*)body,(int)length);
 size_t end=json_tokener_get_parse_end(t);
 gboolean ok=json_tokener_get_error(t)==json_tokener_success&&obj&&json_object_get_type(obj)==json_type_object;
 while(end<length&&g_ascii_isspace(body[end]))end++;
 json_tokener_free(t);if(!ok||end!=length){if(obj)json_object_put(obj);return NULL;}return obj;
}
int google_page_parse(const uint8_t *body,size_t length,int provider,GooglePage *page){
 if(!page)return -1;google_page_clear(page);if(provider!=1&&provider!=2)return -1;
 json_object *obj=parse_object(body,length),*items=NULL;
 if(!obj)return -1;
 const char *next=NULL,*cursor=NULL,*kind=NULL;json_object *error=NULL;
 const char *expected=provider==1?"calendar#events":"tasks#tasks";
 gboolean ok=!json_object_object_get_ex(obj,"error",&error)&&string_field(obj,"kind",&kind,FALSE)&&(!kind||!strcmp(kind,expected))&&string_field(obj,"nextPageToken",&next,FALSE)&&string_field(obj,"nextSyncToken",&cursor,FALSE)&&
    (!next||bounded(next,TOKEN_LIMIT,FALSE))&&(!cursor||bounded(cursor,TOKEN_LIMIT,FALSE))&&(!next||!cursor);
 gboolean have_items=json_object_object_get_ex(obj,"items",&items);
 if(!have_items&&!kind)ok=FALSE;
 if(have_items&&(!items||json_object_get_type(items)!=json_type_array||json_object_array_length(items)>ROW_LIMIT))ok=FALSE;
 if(provider==2&&cursor)ok=FALSE;
 if(ok){
  page->rows=g_ptr_array_new_with_free_func(record_free);page->next=g_strdup(next?next:"");page->cursor=g_strdup(cursor?cursor:"");
  if(have_items)for(size_t i=0;i<json_object_array_length(items);i++){
   GoogleRecord *r=record_parse(json_object_array_get_idx(items,i),provider);
   if(!r){ok=FALSE;break;}g_ptr_array_add(page->rows,r);
  }
 }
 json_object_put(obj);if(!ok){google_page_clear(page);return -1;}return 0;
}
static void append_query(GString *url,const char *key,const char *value){
 if(!value)return;char *escaped=g_uri_escape_string(value,NULL,FALSE);g_string_append_printf(url,"&%s=%s",key,escaped);g_free(escaped);
}
static gboolean optional(const char *s,size_t cap){return !s||bounded(s,cap,FALSE);}
static gboolean path_id(const char *id){return bounded(id,ID_LIMIT,FALSE)&&strcmp(id,".")&&strcmp(id,"..");}
char *google_calendar_events_url(const char *id,const char *sync,const char *page,const char *min,const char *max){
 if(!path_id(id)||!optional(sync,TOKEN_LIMIT)||!optional(page,TOKEN_LIMIT)||!!min!=!!max||(sync&&min))return NULL;
 if(min){int64_t a,b;if(!timestamp(min,NULL,&a)||!timestamp(max,NULL,&b)||a>=b)return NULL;}
 char *escaped=g_uri_escape_string(id,NULL,FALSE);
 GString *url=g_string_new("https://www.googleapis.com/calendar/v3/calendars/");g_string_append(url,escaped);g_free(escaped);
 g_string_append(url,min?"/events?maxResults=250&singleEvents=true&showDeleted=false":"/events?maxResults=250&singleEvents=false&showDeleted=true");
 append_query(url,"fields","kind,items(id,etag,summary,status,updated,start,end,recurringEventId,originalStartTime,eventType,organizer(self),attendees(self),attendeesOmitted,recurrence,locked,privateCopy),nextPageToken,nextSyncToken");
 append_query(url,"syncToken",sync);append_query(url,"pageToken",page);append_query(url,"timeMin",min);append_query(url,"timeMax",max);
 return g_string_free(url,FALSE);
}
char *google_tasks_url(const char *id,const char *page,const char *updated){
 if(!path_id(id)||!optional(page,TOKEN_LIMIT))return NULL;
 if(updated){int64_t value;if(!timestamp(updated,NULL,&value))return NULL;}
 char *escaped=g_uri_escape_string(id,NULL,FALSE);GString *url=g_string_new("https://tasks.googleapis.com/tasks/v1/lists/");g_string_append(url,escaped);g_free(escaped);
 g_string_append(url,"/tasks?maxResults=100&showCompleted=true&showHidden=true&showDeleted=true&showAssigned=false");
 append_query(url,"fields","kind,items(id,etag,title,status,due,updated,deleted,assignmentInfo,parent),nextPageToken");
 append_query(url,"pageToken",page);append_query(url,"updatedMin",updated);return g_string_free(url,FALSE);
}
static void source_free(gpointer p){
 GoogleSource *s=p;if(!s)return;g_free(s->id);g_free(s->label);g_free(s);
}
void google_sources_clear(GoogleSourcePage *p){
 if(!p)return;if(p->rows)g_ptr_array_unref(p->rows);g_free(p->next);memset(p,0,sizeof *p);
}
static GoogleSource *source_parse(json_object *obj,int provider){
 if(!obj||json_object_get_type(obj)!=json_type_object)return NULL;
 const char *id=NULL,*name=NULL,*role=NULL;gboolean primary=FALSE;
 if(!string_field(obj,"id",&id,TRUE)||!bounded(id,ID_LIMIT,FALSE)||
    !string_field(obj,provider==1?"summary":"title",&name,FALSE))return NULL;
 gboolean readable=TRUE,writable=TRUE;
 if(provider==1){
  if(!string_field(obj,"accessRole",&role,TRUE)||!bool_field(obj,"primary",&primary))return NULL;
  writable=!strcmp(role,"owner")||!strcmp(role,"writer");
  readable=writable||!strcmp(role,"reader");
  if(!readable&&strcmp(role,"freeBusyReader"))return NULL;
 }
 GoogleSource *s=g_new0(GoogleSource,1);s->id=g_strdup(id);s->label=display_title(name,provider==1?"Unnamed calendar":"Unnamed task list");
 s->primary=primary;s->readable=readable;s->writable=writable;return s;
}
int google_sources_parse(const uint8_t *body,size_t length,int provider,GoogleSourcePage *page){
 if(!page)return -1;google_sources_clear(page);if(provider!=1&&provider!=2)return -1;
 json_object *obj=parse_object(body,length),*items=NULL,*error=NULL;
 if(!obj)return -1;
 const char *next=NULL,*kind=NULL,*expected=provider==1?"calendar#calendarList":"tasks#taskLists";
 gboolean ok=!json_object_object_get_ex(obj,"error",&error)&&string_field(obj,"kind",&kind,FALSE)&&(!kind||!strcmp(kind,expected))&&
     string_field(obj,"nextPageToken",&next,FALSE)&&(!next||bounded(next,TOKEN_LIMIT,FALSE));
 gboolean have=json_object_object_get_ex(obj,"items",&items);
 if(!have&&!kind)ok=FALSE;
 if(have&&(!items||json_object_get_type(items)!=json_type_array||json_object_array_length(items)>ROW_LIMIT))ok=FALSE;
 if(ok){
  page->rows=g_ptr_array_new_with_free_func(source_free);page->next=g_strdup(next?next:"");
  if(have)for(size_t i=0;i<json_object_array_length(items);i++){
   GoogleSource *s=source_parse(json_object_array_get_idx(items,i),provider);
   if(!s){ok=FALSE;break;}g_ptr_array_add(page->rows,s);
  }
 }
 json_object_put(obj);if(!ok){google_sources_clear(page);return -1;}return 0;
}
char *google_sources_url(int provider,const char *page){
 if((provider!=1&&provider!=2)||!optional(page,TOKEN_LIMIT))return NULL;
 GString *url=g_string_new(provider==1?
  "https://www.googleapis.com/calendar/v3/users/me/calendarList?maxResults=250&showHidden=false":
  "https://tasks.googleapis.com/tasks/v1/users/@me/lists?maxResults=100");
 append_query(url,"fields",provider==1?"kind,items(id,summary,accessRole,primary),nextPageToken":"kind,items(id,title),nextPageToken");
 append_query(url,"pageToken",page);return g_string_free(url,FALSE);
}
