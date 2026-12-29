#include "google_calendar_http.h"
#include "google_calendar_json.h"
#include <dlfcn.h>
#include <string.h>
#include <limits.h>
#define GOOGLE_HTTP_LIMIT (2u*1024u*1024u)
#define GOOGLE_FORM_LIMIT 16384u
#define GOOGLE_TOKEN_LIMIT 4096u

static void wipe(void *data,size_t length){volatile uint8_t *p=data;while(length--)*p++=0;}
void google_http_response_clear(GoogleHttpResponse *r){
 if(!r)return;if(r->body){wipe(r->body->data,r->body->len);g_byte_array_unref(r->body);}memset(r,0,sizeof *r);
}
#if !defined(SANGUI_GOOGLE_HTTP_DISABLED) && __has_include(<curl/curl.h>)
#include <curl/curl.h>
typedef struct {
 CURLcode (*global_init)(long);
 CURL *(*easy_init)(void);
 CURLcode (*easy_setopt)(CURL*,CURLoption,...);
 CURLcode (*easy_perform)(CURL*);
 CURLcode (*easy_getinfo)(CURL*,CURLINFO,...);
 void (*easy_cleanup)(CURL*);
 struct curl_slist *(*slist_append)(struct curl_slist*,const char*);
 void (*slist_free_all)(struct curl_slist*);
} GoogleCurlApi;
static GoogleCurlApi curl_api;
static gsize curl_initialized;
static gboolean curl_ready;
static gboolean load_curl(void){
 if(g_once_init_enter(&curl_initialized)){
  void *lib=dlopen("libcurl.so.4",RTLD_NOW|RTLD_LOCAL);
  if(lib){
#define LOAD(name) curl_api.name=(__typeof__(curl_api.name))dlsym(lib,"curl_" #name)
   LOAD(global_init);LOAD(easy_init);LOAD(easy_setopt);LOAD(easy_perform);LOAD(easy_getinfo);LOAD(easy_cleanup);LOAD(slist_append);LOAD(slist_free_all);
#undef LOAD
   curl_ready=curl_api.global_init&&curl_api.easy_init&&curl_api.easy_setopt&&curl_api.easy_perform&&curl_api.easy_getinfo&&curl_api.easy_cleanup&&curl_api.slist_append&&curl_api.slist_free_all&&curl_api.global_init(CURL_GLOBAL_DEFAULT)==CURLE_OK;
   if(!curl_ready){memset(&curl_api,0,sizeof curl_api);dlclose(lib);}
  }
  g_once_init_leave(&curl_initialized,1);
 }
 return curl_ready;
}
static gboolean bearer_valid(const char *token){
 if(!token)return FALSE;size_t n=strlen(token);if(!n||n>GOOGLE_TOKEN_LIMIT)return FALSE;
 for(size_t i=0;i<n;i++){unsigned char c=token[i];if(!g_ascii_isalnum(c)&&!strchr("-._~+/=",c))return FALSE;}
 return TRUE;
}
static gboolean fixed_origin(const char *url){
 if(!url||strlen(url)>8192)return FALSE;
 GUri *uri=g_uri_parse(url,G_URI_FLAGS_ENCODED,NULL);if(!uri)return FALSE;
 const char *host=g_uri_get_host(uri),*scheme=g_uri_get_scheme(uri);
 gboolean ok=host&&scheme&&!strcmp(scheme,"https")&&!g_uri_get_userinfo(uri)&&!g_uri_get_fragment(uri)&&
  (g_uri_get_port(uri)==-1||g_uri_get_port(uri)==443)&&(!strcmp(host,"www.googleapis.com")||!strcmp(host,"tasks.googleapis.com")||!strcmp(host,"oauth2.googleapis.com"));
 g_uri_unref(uri);return ok;
}
static size_t response_write(char *p,size_t size,size_t count,void *data){
 GoogleHttpResponse *r=data;if(size&&count>SIZE_MAX/size)return 0;size_t n=size*count;
 if(!r->body||n>GOOGLE_HTTP_LIMIT-r->body->len)return 0;
 if(n)g_byte_array_append(r->body,(const guint8*)p,(guint)n);return n;
}
static size_t response_header(char *p,size_t size,size_t count,void *data){
 if(size&&count>SIZE_MAX/size)return 0;size_t n=size*count;
 GoogleHttpResponse *r=data;const char *name="Retry-After:";size_t prefix=strlen(name);
 if(n>prefix&&!g_ascii_strncasecmp(p,name,prefix)){
  size_t i=prefix;while(i<n&&(p[i]==' '||p[i]=='\t'))i++;
  unsigned value=0;size_t digits=0;
  while(i<n&&g_ascii_isdigit(p[i])){if(value<600)value=MIN(600u,value*10u+(unsigned)(p[i]-'0'));i++;digits++;}
  while(i<n&&(p[i]==' '||p[i]=='\t'||p[i]=='\r'||p[i]=='\n'))i++;
  if(digits&&i==n)r->retry_after=value;
 }
 return n;
}
static int progress(void *data,curl_off_t down,curl_off_t downloaded,curl_off_t up,curl_off_t uploaded){
 (void)down;(void)downloaded;(void)up;(void)uploaded;
 return data&&g_cancellable_is_cancelled(G_CANCELLABLE(data))?1:0;
}
static gboolean append_header(GoogleCurlApi *api,struct curl_slist **headers,const char *value){
 struct curl_slist *next=api->slist_append(*headers,value);if(!next)return FALSE;*headers=next;return TRUE;
}
static void free_headers(GoogleCurlApi *api,struct curl_slist *headers){
 for(struct curl_slist *p=headers;p;p=p->next)if(p->data)wipe(p->data,strlen(p->data));
 if(headers)api->slist_free_all(headers);
}
static int google_http_run_method(GoogleCurlApi *api,const char *url,const uint8_t *form,size_t length,const char *bearer,const char *etag,int mutation,GCancellable *cancel,GoogleHttpResponse *response){
 if(!response)return -1;google_http_response_clear(response);
 gboolean post=form!=NULL,oauth=post&&!mutation;
 if(!api||!fixed_origin(url)||(!oauth&&!bearer_valid(bearer))||(oauth&&bearer)||(post&&(!length||length>GOOGLE_FORM_LIMIT||memchr(form,0,length)))||
    (!post&&length)||(mutation&&(mutation<1||mutation>3||(mutation==3?post:!post)||(mutation==1?etag!=NULL:etag==NULL)))||
    (!mutation&&etag)||(cancel&&g_cancellable_is_cancelled(cancel)))return -1;
 CURL *easy=api->easy_init();if(!easy)return -1;
 struct curl_slist *headers=NULL;gboolean ok=FALSE;
 if(!append_header(api,&headers,"Accept: application/json"))goto finish;
 if(post){if(!append_header(api,&headers,oauth?"Content-Type: application/x-www-form-urlencoded":"Content-Type: application/json"))goto finish;}
 if(!oauth){
  char *header=g_strdup_printf("Authorization: Bearer %s",bearer);
  gboolean added=append_header(api,&headers,header);wipe(header,strlen(header));g_free(header);if(!added)goto finish;
 }
 if(etag){char *header=g_strdup_printf("If-Match: %s",etag);gboolean added=append_header(api,&headers,header);wipe(header,strlen(header));g_free(header);if(!added)goto finish;}
 response->body=g_byte_array_sized_new(4096);
#define SET(option,value) if(api->easy_setopt(easy,option,value)!=CURLE_OK)goto finish
 SET(CURLOPT_URL,url);SET(CURLOPT_PROTOCOLS_STR,"https");SET(CURLOPT_REDIR_PROTOCOLS_STR,"https");
 SET(CURLOPT_FOLLOWLOCATION,0L);SET(CURLOPT_SSL_VERIFYPEER,1L);SET(CURLOPT_SSL_VERIFYHOST,2L);
 SET(CURLOPT_TIMEOUT_MS,15000L);SET(CURLOPT_CONNECTTIMEOUT_MS,5000L);SET(CURLOPT_NOSIGNAL,1L);
 SET(CURLOPT_MAXFILESIZE_LARGE,(curl_off_t)GOOGLE_HTTP_LIMIT);SET(CURLOPT_HTTPHEADER,headers);
 SET(CURLOPT_USERAGENT,"Sangui Calendar");SET(CURLOPT_WRITEFUNCTION,response_write);SET(CURLOPT_WRITEDATA,response);
 SET(CURLOPT_HEADERFUNCTION,response_header);SET(CURLOPT_HEADERDATA,response);
 SET(CURLOPT_NOPROGRESS,0L);SET(CURLOPT_XFERINFOFUNCTION,progress);SET(CURLOPT_XFERINFODATA,cancel);
 if(post){if(mutation!=GOOGLE_MUTATION_PATCH){SET(CURLOPT_POST,1L);}SET(CURLOPT_POSTFIELDS,(const char*)form);SET(CURLOPT_POSTFIELDSIZE_LARGE,(curl_off_t)length);}
 if(mutation==GOOGLE_MUTATION_PATCH){SET(CURLOPT_CUSTOMREQUEST,"PATCH");}else if(mutation==GOOGLE_MUTATION_DELETE){SET(CURLOPT_CUSTOMREQUEST,"DELETE");}
 if(api->easy_perform(easy)!=CURLE_OK||api->easy_getinfo(easy,CURLINFO_RESPONSE_CODE,&response->status)!=CURLE_OK||
    response->status<100||response->status>599||(cancel&&g_cancellable_is_cancelled(cancel)))goto finish;
 ok=TRUE;
#undef SET
finish:
 api->easy_cleanup(easy);free_headers(api,headers);
 if(!ok){google_http_response_clear(response);return -1;}return 0;
}
static int google_http_run(GoogleCurlApi *api,const char *url,const uint8_t *form,size_t length,const char *bearer,GCancellable *cancel,GoogleHttpResponse *response){return google_http_run_method(api,url,form,length,bearer,NULL,0,cancel,response);}
static int google_http_mutation_with(GoogleCurlApi*api,const GoogleMutation*m,const char*bearer,GCancellable*cancel,GoogleHttpResponse*r){
 if(!r)return -1;google_http_response_clear(r);GoogleMutationRequest req={0};if(google_mutation_request(m,&req))return -1;
 int rc=google_http_run_method(api,req.url,(const uint8_t*)req.body,req.body?strlen(req.body):0,bearer,req.etag,req.operation,cancel,r);google_mutation_request_clear(&req);return rc;
}
gboolean google_http_available(void){return load_curl();}
int google_http_mutation(const GoogleMutation*m,const char*bearer,GCancellable*cancel,GoogleHttpResponse*r){if(!r)return -1;google_http_response_clear(r);return load_curl()?google_http_mutation_with(&curl_api,m,bearer,cancel,r):-1;}
int google_http_get(int op,const char *source,const char *page,const char *cursor,const char *min,const char *max,const char *bearer,GCancellable *cancel,GoogleHttpResponse *r){
 if(!r)return -1;google_http_response_clear(r);
 char *url=NULL;
 if((op==GOOGLE_HTTP_CALENDAR_LIST||op==GOOGLE_HTTP_TASK_LIST)&&!source&&!cursor&&!min&&!max)
  url=google_sources_url(op==GOOGLE_HTTP_CALENDAR_LIST?1:2,page);
 else if(op==GOOGLE_HTTP_EVENTS)url=google_calendar_events_url(source,cursor,page,min,max);
 else if(op==GOOGLE_HTTP_TASKS&&!min&&!max)url=google_tasks_url(source,page,cursor);
 if(!url)return -1;
 int result=load_curl()?google_http_run(&curl_api,url,NULL,0,bearer,cancel,r):-1;g_free(url);return result;
}
int google_http_oauth(int op,const uint8_t *form,size_t length,GCancellable *cancel,GoogleHttpResponse *r){
 if(!r)return -1;google_http_response_clear(r);
 const char *url=op==GOOGLE_HTTP_TOKEN?"https://oauth2.googleapis.com/token":op==GOOGLE_HTTP_REVOKE?"https://oauth2.googleapis.com/revoke":NULL;
 return url&&form&&load_curl()?google_http_run(&curl_api,url,form,length,NULL,cancel,r):-1;
}
#else
gboolean google_http_available(void){return FALSE;}
int google_http_mutation(const GoogleMutation*m,const char*bearer,GCancellable*cancel,GoogleHttpResponse*r){(void)m;(void)bearer;(void)cancel;google_http_response_clear(r);return -1;}
int google_http_get(int op,const char *source,const char *page,const char *cursor,const char *min,const char *max,const char *bearer,GCancellable *cancel,GoogleHttpResponse *r){
 (void)op;(void)source;(void)page;(void)cursor;(void)min;(void)max;(void)bearer;(void)cancel;google_http_response_clear(r);return -1;
}
int google_http_oauth(int op,const uint8_t *form,size_t length,GCancellable *cancel,GoogleHttpResponse *r){
 (void)op;(void)form;(void)length;(void)cancel;google_http_response_clear(r);return -1;
}
#endif
