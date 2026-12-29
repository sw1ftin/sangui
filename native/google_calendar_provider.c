#include "google_calendar_provider.h"
#include "google_calendar_http.h"
#include "google_calendar_loopback.h"
#include <sys/random.h>
#include <errno.h>
#include <string.h>

typedef struct {
 gboolean (*http_available)(void),(*secret_available)(void);
 int (*listener_open)(gboolean,GoogleOAuthListener*);
 void (*listener_close)(GoogleOAuthListener*);
 int (*listener_receive)(GoogleOAuthListener*,GoogleOAuthAttempt*,GCancellable*);
 gboolean (*launch)(const char*);
 int (*exchange)(int,const uint8_t*,size_t,GCancellable*,GoogleHttpResponse*);
 int (*store)(const char*,const uint8_t*,size_t,gboolean,GCancellable*);
 int (*load)(const char*,gboolean,GCancellable*,GoogleSecret*);
 int (*get)(int,const char*,const char*,const char*,const char*,const char*,const char*,GCancellable*,GoogleHttpResponse*);
} GoogleProviderOps;
static void provider_wipe(void *p,size_t n){volatile uint8_t *q=p;while(n--)*q++=0;}
void google_provider_session_clear(GoogleProviderSession *s){if(s)provider_wipe(s,sizeof *s);}
static gboolean provider_cancelled(GCancellable *c){return c&&g_cancellable_is_cancelled(c);}
static int outcome(GoogleProviderResult *r,int status,uint32_t retry){if(r){r->status=status;r->retry_after=retry;}return status;}
static gboolean connection_valid(const char *id){
 if(!id||strlen(id)!=32)return FALSE;for(size_t i=0;i<32;i++)if(!g_ascii_isdigit(id[i])&&(id[i]<'a'||id[i]>'f'))return FALSE;return TRUE;
}
static gboolean connection_create(char id[33]){
 uint8_t bytes[16];size_t at=0;while(at<sizeof bytes){ssize_t n=getrandom(bytes+at,sizeof bytes-at,0);if(n<0&&errno==EINTR)continue;if(n<=0){provider_wipe(bytes,sizeof bytes);return FALSE;}at+=(size_t)n;}
 static const char digits[]="0123456789abcdef";for(size_t i=0;i<sizeof bytes;i++){id[2*i]=digits[bytes[i]>>4];id[2*i+1]=digits[bytes[i]&15];}id[32]=0;provider_wipe(bytes,sizeof bytes);return TRUE;
}
int google_provider_connection_id(char id[33]){if(!id)return -1;memset(id,0,33);return connection_create(id)?0:-1;}
static gboolean credential_token(const char *s,size_t limit,const char *extra){
 if(!s)return FALSE;size_t n=strlen(s);if(!n||n>limit)return FALSE;
 for(size_t i=0;i<n;i++)if(!g_ascii_isalnum(s[i])&&!strchr(extra,s[i]))return FALSE;return TRUE;
}
static gboolean valid_scope(int s){return s>0&&(s&15)==s&&(s&3)&&(!(s&4)||(s&1))&&(!(s&8)||(s&2));}
static gboolean credentials_pack(const GoogleOAuthClient *c,const char *refresh,int scopes,GoogleSecret *packed){
 if(!c||!valid_scope(scopes)||!credential_token(c->id,256,"-._")||!g_str_has_suffix(c->id,".apps.googleusercontent.com")||
    !credential_token(c->secret,512,"-._~+/=")||!credential_token(refresh,4096,"-._~+/="))return FALSE;
 char *data=g_strdup_printf("SANGUI-GOOGLE-OAUTH-1\n%d\n%s\n%s\n%s\n",scopes,c->id,c->secret,refresh);packed->data=(uint8_t*)data;packed->length=strlen(data);return TRUE;
}
typedef struct {GoogleOAuthClient client;char refresh[4097];int scopes;} StoredCredential;
static gboolean take_line(const uint8_t *data,size_t length,size_t *offset,char *out,size_t cap){
 if(*offset>=length)return FALSE;const uint8_t *start=data+*offset,*end=memchr(start,'\n',length-*offset);
 if(!end||end==start||(size_t)(end-start)>=cap||memchr(start,0,(size_t)(end-start)))return FALSE;
 size_t n=(size_t)(end-start);memcpy(out,start,n);out[n]=0;*offset+=n+1;return TRUE;
}
static gboolean credentials_unpack(const GoogleSecret *packed,StoredCredential *out){
 if(!packed||!packed->data||packed->length>8192||!out)return FALSE;provider_wipe(out,sizeof *out);size_t pos=0;char magic[32],scope[4];
 gboolean ok=take_line(packed->data,packed->length,&pos,magic,sizeof magic)&&!strcmp(magic,"SANGUI-GOOGLE-OAUTH-1")&&
  take_line(packed->data,packed->length,&pos,scope,sizeof scope)&&strspn(scope,"0123456789")==strlen(scope)&&
  take_line(packed->data,packed->length,&pos,out->client.id,sizeof out->client.id)&&take_line(packed->data,packed->length,&pos,out->client.secret,sizeof out->client.secret)&&
  take_line(packed->data,packed->length,&pos,out->refresh,sizeof out->refresh)&&pos==packed->length;
 if(ok){out->scopes=(int)g_ascii_strtoll(scope,NULL,10);ok=valid_scope(out->scopes)&&credential_token(out->client.id,256,"-._")&&g_str_has_suffix(out->client.id,".apps.googleusercontent.com")&&
  credential_token(out->client.secret,512,"-._~+/=")&&credential_token(out->refresh,4096,"-._~+/=");}
 if(!ok)provider_wipe(out,sizeof *out);return ok;
}
static int token_result(const GoogleHttpResponse *r,GoogleProviderResult *result){
 if(!r)return outcome(result,GOOGLE_PROVIDER_ERROR,0);
 if(r->status==429||r->status>=500)return outcome(result,GOOGLE_PROVIDER_RETRY,r->retry_after?r->retry_after:30);
 if(r->status==400||r->status==401||r->status==403)return outcome(result,GOOGLE_PROVIDER_REAUTHORIZE,0);
 return r->status==200&&r->body?GOOGLE_PROVIDER_OK:outcome(result,GOOGLE_PROVIDER_ERROR,0);
}
static void session_commit(GoogleProviderSession *s,const char *connection,const GoogleOAuthToken *token){
 google_provider_session_clear(s);g_strlcpy(s->connection,connection,sizeof s->connection);g_strlcpy(s->token.access,token->access,sizeof s->token.access);s->token.scopes=token->scopes;s->token.expires=token->expires;
 s->expires_at=g_get_monotonic_time()+(gint64)token->expires*G_USEC_PER_SEC;
}
static int provider_connect_with(const GoogleProviderOps *ops,gboolean explicit_action,const GoogleOAuthClient *client,const char *connection,int scopes,GCancellable *cancel,GoogleProviderSession *session,GoogleProviderResult *result){
 if(!explicit_action)return outcome(result,GOOGLE_PROVIDER_DISABLED,0);
 if(!session||!client||!connection_valid(connection)||!valid_scope(scopes)||!ops)return outcome(result,GOOGLE_PROVIDER_ERROR,0);
 if(provider_cancelled(cancel))return outcome(result,GOOGLE_PROVIDER_CANCELLED,0);
 if(!ops->http_available()||!ops->secret_available())return outcome(result,GOOGLE_PROVIDER_UNAVAILABLE,0);
 GoogleOAuthListener listener=GOOGLE_OAUTH_LISTENER_INIT;GoogleOAuthAttempt attempt={0};GoogleOAuthToken token={0};GoogleSecret form={0},packed={0};GoogleHttpResponse response={0};
 int status=GOOGLE_PROVIDER_ERROR;uint32_t retry=0;char id[33];g_strlcpy(id,connection,sizeof id);
 if(ops->listener_open(TRUE,&listener)||google_oauth_attempt_create(listener.port,scopes,&attempt))goto done;
 char *url=google_oauth_auth_url(client,&attempt);if(!url)goto done;
 gboolean launched=!provider_cancelled(cancel)&&ops->launch(url);provider_wipe(url,strlen(url));g_free(url);if(!launched){if(provider_cancelled(cancel))status=GOOGLE_PROVIDER_CANCELLED;goto done;}
 if(ops->listener_receive(&listener,&attempt,cancel)!=0||provider_cancelled(cancel)){status=GOOGLE_PROVIDER_CANCELLED;goto done;}
 if(google_oauth_code_form(client,&attempt,&form))goto done;
 if(ops->exchange(GOOGLE_HTTP_TOKEN,form.data,form.length,cancel,&response)){status=provider_cancelled(cancel)?GOOGLE_PROVIDER_CANCELLED:GOOGLE_PROVIDER_RETRY;retry=30;goto done;}
 status=token_result(&response,result);if(status!=GOOGLE_PROVIDER_OK){retry=result?result->retry_after:response.retry_after;goto done;}
 status=GOOGLE_PROVIDER_ERROR;
 if(google_oauth_token_parse(response.body->data,response.body->len,scopes,0,TRUE,&token)||!credentials_pack(client,token.refresh,token.scopes,&packed))goto done;
 if(provider_cancelled(cancel)){status=GOOGLE_PROVIDER_CANCELLED;goto done;}
 if(ops->store(id,packed.data,packed.length,TRUE,cancel)!=GOOGLE_SECRET_OK){status=GOOGLE_PROVIDER_KEYRING;goto done;}
 session_commit(session,id,&token);status=GOOGLE_PROVIDER_OK;
 done:ops->listener_close(&listener);google_secret_clear_value(&form);google_secret_clear_value(&packed);google_http_response_clear(&response);google_oauth_attempt_clear(&attempt);google_oauth_token_clear(&token);provider_wipe(id,sizeof id);
 return outcome(result,status,retry);
}
static int provider_refresh_with(const GoogleProviderOps *ops,gboolean enabled,const char *connection,int scopes,gboolean unlock,GCancellable *cancel,GoogleProviderSession *session,GoogleProviderResult *result){
 if(!enabled)return outcome(result,GOOGLE_PROVIDER_DISABLED,0);
 if(!ops||!session||!connection_valid(connection)||!valid_scope(scopes))return outcome(result,GOOGLE_PROVIDER_ERROR,0);
 if(provider_cancelled(cancel))return outcome(result,GOOGLE_PROVIDER_CANCELLED,0);
 if(!ops->http_available()||!ops->secret_available())return outcome(result,GOOGLE_PROVIDER_UNAVAILABLE,0);
 GoogleSecret packed={0},form={0};StoredCredential credential={0};GoogleOAuthToken token={0};GoogleHttpResponse response={0};uint32_t retry=0;
 int status=GOOGLE_PROVIDER_KEYRING;char id[33];g_strlcpy(id,connection,sizeof id);
 int loaded=ops->load(id,unlock,cancel,&packed);if(loaded!=GOOGLE_SECRET_OK||!credentials_unpack(&packed,&credential)){if(loaded==GOOGLE_SECRET_CANCELLED||provider_cancelled(cancel))status=GOOGLE_PROVIDER_CANCELLED;goto done;}
 if((credential.scopes&scopes)!=scopes){status=GOOGLE_PROVIDER_REAUTHORIZE;goto done;}
 if(google_oauth_refresh_form(&credential.client,credential.refresh,&form)){status=GOOGLE_PROVIDER_ERROR;goto done;}
 if(ops->exchange(GOOGLE_HTTP_TOKEN,form.data,form.length,cancel,&response)){status=provider_cancelled(cancel)?GOOGLE_PROVIDER_CANCELLED:GOOGLE_PROVIDER_RETRY;retry=30;goto done;}
 status=token_result(&response,result);if(status!=GOOGLE_PROVIDER_OK){retry=result?result->retry_after:response.retry_after;goto done;}
 status=GOOGLE_PROVIDER_ERROR;if(google_oauth_token_parse(response.body->data,response.body->len,credential.scopes,credential.scopes,FALSE,&token))goto done;
 if((token.scopes&scopes)!=scopes){status=GOOGLE_PROVIDER_REAUTHORIZE;goto done;}
 if(provider_cancelled(cancel)){status=GOOGLE_PROVIDER_CANCELLED;goto done;}
 if(token.refresh[0]&&strcmp(token.refresh,credential.refresh)){
  if(!unlock){status=GOOGLE_PROVIDER_REAUTHORIZE;goto done;}
  google_secret_clear_value(&packed);if(!credentials_pack(&credential.client,token.refresh,token.scopes,&packed)||ops->store(id,packed.data,packed.length,TRUE,cancel)!=GOOGLE_SECRET_OK){status=GOOGLE_PROVIDER_KEYRING;goto done;}
 }
 session_commit(session,id,&token);status=GOOGLE_PROVIDER_OK;
 done:google_secret_clear_value(&packed);google_secret_clear_value(&form);google_http_response_clear(&response);google_oauth_token_clear(&token);provider_wipe(&credential,sizeof credential);provider_wipe(id,sizeof id);
 return outcome(result,status,retry);
}
static int provider_read_with(const GoogleProviderOps *ops,gboolean enabled,gboolean approved_demand,const GoogleProviderSession *session,int operation,const char *source,const char *page,const char *cursor,const char *min,const char *max,GCancellable *cancel,GooglePage *rows,GoogleSourcePage *sources,GoogleProviderResult *result){
 if(rows)google_page_clear(rows);if(sources)google_sources_clear(sources);
 if(!enabled||!approved_demand)return outcome(result,GOOGLE_PROVIDER_DISABLED,0);
 if(!ops||!session||!connection_valid(session->connection)||operation<GOOGLE_HTTP_CALENDAR_LIST||operation>GOOGLE_HTTP_TASKS)return outcome(result,GOOGLE_PROVIDER_ERROR,0);
 gboolean list=operation==GOOGLE_HTTP_CALENDAR_LIST||operation==GOOGLE_HTTP_TASK_LIST;
 int provider=operation<=GOOGLE_HTTP_EVENTS?1:2;
 if(list?(!sources||rows||source||cursor||min||max):(!rows||sources||!source))return outcome(result,GOOGLE_PROVIDER_ERROR,0);
 if(provider_cancelled(cancel))return outcome(result,GOOGLE_PROVIDER_CANCELLED,0);
 if(!valid_scope(session->token.scopes)||!(session->token.scopes&provider))return outcome(result,GOOGLE_PROVIDER_REAUTHORIZE,0);
 if(session->expires_at<=g_get_monotonic_time()+15*G_USEC_PER_SEC||!session->token.access[0])return outcome(result,GOOGLE_PROVIDER_NEEDS_TOKEN,0);
 if(!ops->http_available()||!ops->get)return outcome(result,GOOGLE_PROVIDER_UNAVAILABLE,0);
 GoogleHttpResponse response={0};uint32_t retry=0;int status=GOOGLE_PROVIDER_ERROR;
 if(ops->get(operation,source,page,cursor,min,max,session->token.access,cancel,&response)){status=provider_cancelled(cancel)?GOOGLE_PROVIDER_CANCELLED:GOOGLE_PROVIDER_RETRY;retry=30;goto done;}
 if(provider_cancelled(cancel)){status=GOOGLE_PROVIDER_CANCELLED;goto done;}
 if(operation==GOOGLE_HTTP_EVENTS&&cursor&&response.status==410){status=GOOGLE_PROVIDER_CURSOR_EXPIRED;goto done;}
 status=token_result(&response,result);if(status!=GOOGLE_PROVIDER_OK){retry=result?result->retry_after:response.retry_after;goto done;}
 status=(list?google_sources_parse(response.body->data,response.body->len,provider,sources):google_page_parse(response.body->data,response.body->len,provider,rows))==0?GOOGLE_PROVIDER_OK:GOOGLE_PROVIDER_ERROR;
 done:google_http_response_clear(&response);return outcome(result,status,retry);
}
static gboolean launch_browser(const char *url){return g_app_info_launch_default_for_uri(url,NULL,NULL);}
static const GoogleProviderOps production_ops={google_http_available,google_secret_available,google_oauth_listener_open,google_oauth_listener_close,google_oauth_listener_receive,launch_browser,google_http_oauth,google_secret_store,google_secret_load,google_http_get};
int google_provider_connect(gboolean explicit_action,const GoogleOAuthClient *client,const char *connection,int scopes,GCancellable *cancel,GoogleProviderSession *session,GoogleProviderResult *result){
 return provider_connect_with(&production_ops,explicit_action,client,connection,scopes,cancel,session,result);
}
int google_provider_refresh(gboolean enabled,const char *connection,int scopes,gboolean unlock,GCancellable *cancel,GoogleProviderSession *session,GoogleProviderResult *result){
 return provider_refresh_with(&production_ops,enabled,connection,scopes,unlock,cancel,session,result);
}
int google_provider_read(gboolean enabled,gboolean approved_demand,const GoogleProviderSession *session,int operation,const char *source,const char *page,const char *cursor,const char *min,const char *max,GCancellable *cancel,GooglePage *rows,GoogleSourcePage *sources,GoogleProviderResult *result){
 return provider_read_with(&production_ops,enabled,approved_demand,session,operation,source,page,cursor,min,max,cancel,rows,sources,result);
}
