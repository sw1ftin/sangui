#include "../native/google_calendar_provider.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static int scenario,opened,launched,received,exchanges,stored,loads,reads;
static GoogleSecret saved;
static gboolean available(void){return scenario!=1;}
static int listener_open(gboolean explicit_action,GoogleOAuthListener *l){assert(explicit_action);opened++;l->fd=99;l->port=43210;return 0;}
static void listener_close(GoogleOAuthListener *l){l->fd=-1;l->port=0;}
static int listener_receive(GoogleOAuthListener *l,GoogleOAuthAttempt *a,GCancellable *cancel){
 (void)cancel;received++;assert(l->port==a->port);char *t=g_strdup_printf("/?state=%s&code=inert-code",a->state);
 int result=google_oauth_callback(a,t);g_free(t);listener_close(l);return scenario==2?1:result;
}
static gboolean launch(const char *url){launched++;assert(g_str_has_prefix(url,"https://accounts.google.com/o/oauth2/v2/auth?")&&!strstr(url,"inert-secret"));return TRUE;}
static int exchange(int op,const uint8_t *form,size_t length,GCancellable *cancel,GoogleHttpResponse *r){
 (void)cancel;assert(op==GOOGLE_HTTP_TOKEN&&length&&form);exchanges++;
 gboolean initial=strstr((const char*)form,"authorization_code")!=NULL;
 if(initial)assert(strstr((const char*)form,"code=inert-code"));else assert(strstr((const char*)form,"refresh_token=inert-refresh"));
 const char *response=initial?"{\"access_token\":\"inert-access\",\"refresh_token\":\"inert-refresh\",\"token_type\":\"Bearer\",\"expires_in\":3600,\"scope\":\"https://www.googleapis.com/auth/calendar.readonly\"}":
 scenario==5?"{\"access_token\":\"new-access\",\"refresh_token\":\"rotated-refresh\",\"token_type\":\"Bearer\",\"expires_in\":3600}":"{\"access_token\":\"new-access\",\"token_type\":\"Bearer\",\"expires_in\":3600}";
 if(scenario==3){r->status=429;r->retry_after=42;return 0;}r->status=200;r->body=g_byte_array_new();g_byte_array_append(r->body,(const uint8_t*)response,strlen(response));return 0;
}
static int store(const char *id,const uint8_t *data,size_t length,gboolean explicit_action,GCancellable *cancel){
 (void)cancel;assert(strlen(id)==32&&explicit_action&&data&&length);stored++;
 if(scenario==4)return GOOGLE_SECRET_LOCKED;
 google_secret_clear_value(&saved);saved.data=g_malloc(length+1);memcpy(saved.data,data,length);saved.data[length]=0;saved.length=length;return GOOGLE_SECRET_OK;
}
static int load(const char *id,gboolean explicit_unlock,GCancellable *cancel,GoogleSecret *value){
 (void)cancel;assert(strlen(id)==32&&!explicit_unlock);loads++;
 if(!saved.data)return GOOGLE_SECRET_MISSING;
 value->data=g_malloc(saved.length+1);memcpy(value->data,saved.data,saved.length+1);value->length=saved.length;return GOOGLE_SECRET_OK;
}
static int read_page(int op,const char *source,const char *page,const char *cursor,const char *min,const char *max,const char *bearer,GCancellable *cancel,GoogleHttpResponse *r){
 (void)cancel;(void)page;(void)min;(void)max;assert(!strcmp(bearer,"new-access"));reads++;
 if(op==GOOGLE_HTTP_CALENDAR_LIST){assert(!source&&!cursor);const char *v="{\"kind\":\"calendar#calendarList\",\"items\":[{\"id\":\"fixture\",\"summary\":\"Test calendar\",\"accessRole\":\"owner\"}]}";r->status=200;r->body=g_byte_array_new();g_byte_array_append(r->body,(const uint8_t*)v,strlen(v));}
 else {assert(op==GOOGLE_HTTP_EVENTS&&!strcmp(source,"fixture"));if(scenario==6){assert(cursor);r->status=410;}else{const char *v="{\"kind\":\"calendar#events\",\"items\":[],\"nextSyncToken\":\"next-fixture\"}";r->status=200;r->body=g_byte_array_new();g_byte_array_append(r->body,(const uint8_t*)v,strlen(v));}}
 return 0;
}
int main(void){
 GoogleProviderOps ops={available,available,listener_open,listener_close,listener_receive,launch,exchange,store,load,read_page};
 GoogleOAuthClient c={0};strcpy(c.id,"123-fixture.apps.googleusercontent.com");strcpy(c.secret,"inert-secret");
 GoogleProviderSession session={0};GoogleProviderResult result={0};GCancellable *cancel=g_cancellable_new();char connection[33]={0};assert(google_provider_connection_id(connection)==0&&strlen(connection)==32);
 assert(provider_connect_with(&ops,FALSE,&c,connection,1,cancel,&session,&result)==GOOGLE_PROVIDER_DISABLED&&!opened&&!exchanges);
 for(int mask=4;mask<=15;mask++){if(mask==5||mask==7||mask==10||mask==11||mask==15)continue;assert(provider_connect_with(&ops,TRUE,&c,connection,mask,cancel,&session,&result)==GOOGLE_PROVIDER_ERROR&&!opened&&!exchanges);assert(provider_refresh_with(&ops,TRUE,connection,mask,FALSE,cancel,&session,&result)==GOOGLE_PROVIDER_ERROR&&!loads);GoogleSecret packed={0};assert(!credentials_pack(&c,"inert-refresh",mask,&packed)&&!packed.data);}
 static const char broad_credential[]="SANGUI-GOOGLE-OAUTH-1\n4\n123-fixture.apps.googleusercontent.com\ninert-secret\ninert-refresh\n";
 GoogleSecret broad={.data=(uint8_t*)broad_credential,.length=sizeof broad_credential-1};StoredCredential refused={0};assert(!credentials_unpack(&broad,&refused)&&!refused.client.id[0]);
 scenario=1;assert(provider_connect_with(&ops,TRUE,&c,connection,1,cancel,&session,&result)==GOOGLE_PROVIDER_UNAVAILABLE&&!opened);
 scenario=2;assert(provider_connect_with(&ops,TRUE,&c,connection,1,cancel,&session,&result)==GOOGLE_PROVIDER_CANCELLED&&opened==1&&launched==1&&received==1&&!exchanges&&!stored&&!session.connection[0]);
 scenario=3;assert(provider_connect_with(&ops,TRUE,&c,connection,1,cancel,&session,&result)==GOOGLE_PROVIDER_RETRY&&result.retry_after==42&&!stored);
 scenario=4;assert(provider_connect_with(&ops,TRUE,&c,connection,1,cancel,&session,&result)==GOOGLE_PROVIDER_KEYRING&&!session.connection[0]);
 scenario=0;assert(provider_connect_with(&ops,TRUE,&c,connection,1,cancel,&session,&result)==GOOGLE_PROVIDER_OK&&!strcmp(session.connection,connection)&&!strcmp(session.token.access,"inert-access")&&session.token.scopes==1&&saved.data);
 char id[33];strcpy(id,session.connection);assert(strstr((const char*)saved.data,"inert-refresh")&&!strstr((const char*)saved.data,"inert-access"));
 int before=loads;assert(provider_refresh_with(&ops,FALSE,id,1,FALSE,cancel,&session,&result)==GOOGLE_PROVIDER_DISABLED&&loads==before);
 assert(provider_refresh_with(&ops,TRUE,id,1,FALSE,cancel,&session,&result)==GOOGLE_PROVIDER_OK&&!strcmp(session.token.access,"new-access"));
 scenario=5;assert(provider_refresh_with(&ops,TRUE,id,1,FALSE,cancel,&session,&result)==GOOGLE_PROVIDER_REAUTHORIZE&&!strcmp(session.token.access,"new-access")&&!strstr((const char*)saved.data,"rotated-refresh"));
 scenario=0;GooglePage page={0};GoogleSourcePage sources={0};
 session.token.scopes=4;assert(provider_read_with(&ops,TRUE,TRUE,&session,GOOGLE_HTTP_CALENDAR_LIST,NULL,NULL,NULL,NULL,NULL,cancel,NULL,&sources,&result)==GOOGLE_PROVIDER_REAUTHORIZE&&!reads);session.token.scopes=1;
 assert(provider_read_with(&ops,TRUE,FALSE,&session,GOOGLE_HTTP_CALENDAR_LIST,NULL,NULL,NULL,NULL,NULL,cancel,NULL,&sources,&result)==GOOGLE_PROVIDER_DISABLED&&!reads);
 assert(provider_read_with(&ops,TRUE,TRUE,&session,GOOGLE_HTTP_TASK_LIST,NULL,NULL,NULL,NULL,NULL,cancel,NULL,&sources,&result)==GOOGLE_PROVIDER_REAUTHORIZE&&!reads);
 assert(provider_read_with(&ops,TRUE,TRUE,&session,GOOGLE_HTTP_CALENDAR_LIST,NULL,NULL,NULL,NULL,NULL,cancel,NULL,&sources,&result)==GOOGLE_PROVIDER_OK&&sources.rows->len==1);google_sources_clear(&sources);
 assert(provider_read_with(&ops,TRUE,TRUE,&session,GOOGLE_HTTP_EVENTS,"fixture",NULL,NULL,NULL,NULL,cancel,&page,NULL,&result)==GOOGLE_PROVIDER_OK&&!strcmp(page.cursor,"next-fixture"));google_page_clear(&page);
 scenario=6;assert(provider_read_with(&ops,TRUE,TRUE,&session,GOOGLE_HTTP_EVENTS,"fixture",NULL,"stale",NULL,NULL,cancel,&page,NULL,&result)==GOOGLE_PROVIDER_CURSOR_EXPIRED&&!page.rows);
 session.expires_at=0;before=reads;assert(provider_read_with(&ops,TRUE,TRUE,&session,GOOGLE_HTTP_EVENTS,"fixture",NULL,NULL,NULL,NULL,cancel,&page,NULL,&result)==GOOGLE_PROVIDER_NEEDS_TOKEN&&reads==before);
 google_provider_session_clear(&session);assert(!session.token.access[0]&&!session.connection[0]);google_oauth_client_clear(&c);google_secret_clear_value(&saved);g_object_unref(cancel);
 puts("PASS: optional Google connect/refresh orchestration uses explicit consent, no disabled access, durable keyring only, bounded retry and rotation recovery");
}
