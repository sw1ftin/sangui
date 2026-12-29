#include "google_calendar_oauth.h"
#include <json-c/json.h>
#include <sys/random.h>
#include <errno.h>
#include <string.h>

#define OAUTH_LIMIT 32768u
#define SCOPE_CALENDAR "https://www.googleapis.com/auth/calendar.readonly"
#define SCOPE_CALENDAR_WRITE "https://www.googleapis.com/auth/calendar.events"
#define SCOPE_TASKS "https://www.googleapis.com/auth/tasks.readonly"
#define SCOPE_TASKS_WRITE "https://www.googleapis.com/auth/tasks"

static void oauth_wipe(void *p,size_t n){volatile uint8_t *q=p;while(n--)*q++=0;}
void google_oauth_client_clear(GoogleOAuthClient *c){if(c)oauth_wipe(c,sizeof *c);}
void google_oauth_attempt_clear(GoogleOAuthAttempt *a){if(a)oauth_wipe(a,sizeof *a);}
void google_oauth_token_clear(GoogleOAuthToken *t){if(t)oauth_wipe(t,sizeof *t);}
static gboolean ascii_token(const char *s,size_t min,size_t max,const char *extra){
 if(!s)return FALSE;size_t n=strlen(s);if(n<min||n>max)return FALSE;
 for(size_t i=0;i<n;i++)if(!g_ascii_isalnum(s[i])&&!strchr(extra,s[i]))return FALSE;return TRUE;
}
static gboolean client_valid(const GoogleOAuthClient *c){
 return c&&ascii_token(c->id,1,256,"-._")&&g_str_has_suffix(c->id,".apps.googleusercontent.com")&&ascii_token(c->secret,1,512,"-._~+/=");
}
static gboolean scopes_valid(int scopes){
 return scopes>0&&(scopes&15)==scopes&&(scopes&3)&&(!(scopes&4)||(scopes&1))&&(!(scopes&8)||(scopes&2));
}
static json_object *oauth_object(const uint8_t *body,size_t length){
 if(!body||!length||length>OAUTH_LIMIT||memchr(body,0,length)||!g_utf8_validate((const gchar*)body,(gssize)length,NULL))return NULL;
 json_tokener *t=json_tokener_new_ex(12);if(!t)return NULL;
 json_tokener_set_flags(t,JSON_TOKENER_STRICT|JSON_TOKENER_VALIDATE_UTF8);
 json_object *obj=json_tokener_parse_ex(t,(const char*)body,(int)length);size_t end=json_tokener_get_parse_end(t);
 gboolean ok=json_tokener_get_error(t)==json_tokener_success&&obj&&json_object_get_type(obj)==json_type_object;
 while(end<length&&g_ascii_isspace(body[end]))end++;
 json_tokener_free(t);if(!ok||end!=length){if(obj)json_object_put(obj);return NULL;}return obj;
}
static gboolean oauth_string(json_object *obj,const char *key,const char **out,gboolean required){
 json_object *v=NULL;*out=NULL;if(!json_object_object_get_ex(obj,key,&v))return !required;
 if(!v||json_object_get_type(v)!=json_type_string)return FALSE;
 const char *s=json_object_get_string(v);if(!s||strlen(s)!=(size_t)json_object_get_string_len(v))return FALSE;
 *out=s;return TRUE;
}
int google_oauth_client_parse(const uint8_t *body,size_t length,GoogleOAuthClient *client){
 if(!client)return -1;google_oauth_client_clear(client);
 json_object *obj=oauth_object(body,length),*installed=NULL,*web=NULL;const char *id=NULL,*secret=NULL;
 if(!obj)return -1;
 gboolean ok=!json_object_object_get_ex(obj,"web",&web)&&json_object_object_get_ex(obj,"installed",&installed)&&installed&&json_object_get_type(installed)==json_type_object&&
  oauth_string(installed,"client_id",&id,TRUE)&&oauth_string(installed,"client_secret",&secret,TRUE)&&ascii_token(id,1,256,"-._")&&g_str_has_suffix(id,".apps.googleusercontent.com")&&ascii_token(secret,1,512,"-._~+/=");
 if(ok){g_strlcpy(client->id,id,sizeof client->id);g_strlcpy(client->secret,secret,sizeof client->secret);}
 json_object_put(obj);return ok?0:-1;
}
static char *base64_url(const uint8_t *data,size_t length){
 char *out=g_base64_encode(data,length);for(char *p=out;*p;p++){if(*p=='+')*p='-';else if(*p=='/')*p='_';else if(*p=='='){*p=0;break;}}return out;
}
char *google_oauth_challenge(const char *verifier){
 if(!ascii_token(verifier,43,128,"-._~"))return NULL;
 GChecksum *sum=g_checksum_new(G_CHECKSUM_SHA256);if(!sum)return NULL;
 g_checksum_update(sum,(const uint8_t*)verifier,strlen(verifier));uint8_t hash[32];gsize n=sizeof hash;g_checksum_get_digest(sum,hash,&n);g_checksum_free(sum);
 char *out=n==sizeof hash?base64_url(hash,n):NULL;oauth_wipe(hash,sizeof hash);return out;
}
static gboolean random_value(char out[44]){
 uint8_t bytes[32];size_t at=0;
 while(at<sizeof bytes){ssize_t n=getrandom(bytes+at,sizeof bytes-at,0);if(n<0&&errno==EINTR)continue;if(n<=0){oauth_wipe(bytes,sizeof bytes);return FALSE;}at+=(size_t)n;}
 char *s=base64_url(bytes,sizeof bytes);oauth_wipe(bytes,sizeof bytes);g_strlcpy(out,s,44);oauth_wipe(s,strlen(s));g_free(s);return TRUE;
}
int google_oauth_attempt_create(uint16_t port,int scopes,GoogleOAuthAttempt *attempt){
 if(!attempt)return -1;google_oauth_attempt_clear(attempt);
 if(port<1024||!scopes_valid(scopes)||!random_value(attempt->state)||!random_value(attempt->verifier)){google_oauth_attempt_clear(attempt);return -1;}
 attempt->port=port;attempt->scopes=scopes;return 0;
}
static void param(GString *s,const char *key,const char *value){
 char *v=g_uri_escape_string(value,NULL,FALSE);if(s->len&&s->str[s->len-1]!='?')g_string_append_c(s,'&');g_string_append_printf(s,"%s=%s",key,v);oauth_wipe(v,strlen(v));g_free(v);
}
static char *redirect_uri(uint16_t port){return g_strdup_printf("http://127.0.0.1:%u/",(unsigned)port);}
static void scope_add(GString *s,const char *scope){if(s->len)g_string_append_c(s,' ');g_string_append(s,scope);}
char *google_oauth_auth_url(const GoogleOAuthClient *client,const GoogleOAuthAttempt *attempt){
 if(!client_valid(client)||!attempt||attempt->consumed||attempt->port<1024||!scopes_valid(attempt->scopes)||!ascii_token(attempt->state,43,43,"-_"))return NULL;
 char *challenge=google_oauth_challenge(attempt->verifier);if(!challenge)return NULL;
 char *redirect=redirect_uri(attempt->port);GString *scopes=g_string_new(NULL);
 if(attempt->scopes&1)scope_add(scopes,SCOPE_CALENDAR);
 if(attempt->scopes&4)scope_add(scopes,SCOPE_CALENDAR_WRITE);
 if(attempt->scopes&2)scope_add(scopes,(attempt->scopes&8)?SCOPE_TASKS_WRITE:SCOPE_TASKS);
 GString *url=g_string_new("https://accounts.google.com/o/oauth2/v2/auth?");
 param(url,"client_id",client->id);param(url,"redirect_uri",redirect);param(url,"response_type","code");param(url,"scope",scopes->str);
 param(url,"access_type","offline");param(url,"prompt","consent");param(url,"state",attempt->state);param(url,"code_challenge",challenge);param(url,"code_challenge_method","S256");
 g_string_free(scopes,TRUE);g_free(redirect);g_free(challenge);return g_string_free(url,FALSE);
}
static gboolean fixed_equal(const char *a,const char *b,size_t length){
 if(!a||!b||strlen(a)!=length||strlen(b)!=length)return FALSE;unsigned diff=0;for(size_t i=0;i<length;i++)diff|=(unsigned char)a[i]^(unsigned char)b[i];return diff==0;
}
static void wipe_str(char *s){if(s){oauth_wipe(s,strlen(s));g_free(s);}}
int google_oauth_callback(GoogleOAuthAttempt *attempt,const char *target){
 if(!attempt||attempt->consumed||!scopes_valid(attempt->scopes)||!attempt->state[0]||!target||strlen(target)>8192||!g_str_has_prefix(target,"/?")||strchr(target,'#'))return -1;
 char *state=NULL,*code=NULL,*error=NULL;gboolean valid=TRUE;
 const char *p=target+2;
 while(*p&&valid){const char *end=strchr(p,'&');if(!end)end=p+strlen(p);const char *eq=memchr(p,'=',(size_t)(end-p));
  if(!eq||eq==p){valid=FALSE;break;}
  char *key=g_uri_unescape_segment(p,eq,NULL),*value=g_uri_unescape_segment(eq+1,end,NULL);
  if(!key||!value||!g_utf8_validate(key,-1,NULL)||!g_utf8_validate(value,-1,NULL)){valid=FALSE;}
  else if(!strcmp(key,"state")){if(state)valid=FALSE;else{state=value;value=NULL;}}
  else if(!strcmp(key,"code")){if(code)valid=FALSE;else{code=value;value=NULL;}}
  else if(!strcmp(key,"error")){if(error)valid=FALSE;else{error=value;value=NULL;}}
  g_free(key);wipe_str(value);if(!*end)break;p=end+1;
 }
 int result=-1;
 if(valid&&fixed_equal(state,attempt->state,43)&&!!code!=!!error){
  if(code&&ascii_token(code,1,4096,"-._~+/=")){g_strlcpy(attempt->code,code,sizeof attempt->code);attempt->consumed=TRUE;result=0;}
  else if(error&&ascii_token(error,1,128,"_-")){attempt->consumed=TRUE;result=1;}
 }
 wipe_str(state);wipe_str(code);wipe_str(error);return result;
}
static int finish_form(GString *s,GoogleSecret *form){
 if(!s||!form)return -1;google_secret_clear_value(form);
 if(s->len>16384){oauth_wipe(s->str,s->len);g_string_free(s,TRUE);return -1;}
 form->length=s->len;form->data=(uint8_t*)g_string_free(s,FALSE);return 0;
}
int google_oauth_code_form(const GoogleOAuthClient *client,const GoogleOAuthAttempt *attempt,GoogleSecret *form){
 if(!form)return -1;google_secret_clear_value(form);
 if(!client_valid(client)||!attempt||!attempt->consumed||!scopes_valid(attempt->scopes)||attempt->port<1024||!ascii_token(attempt->code,1,4096,"-._~+/=")||!ascii_token(attempt->verifier,43,43,"-_"))return -1;
 GString *s=g_string_new(NULL);char *redirect=redirect_uri(attempt->port);
 param(s,"grant_type","authorization_code");param(s,"client_id",client->id);param(s,"client_secret",client->secret);param(s,"redirect_uri",redirect);param(s,"code",attempt->code);param(s,"code_verifier",attempt->verifier);g_free(redirect);return finish_form(s,form);
}
int google_oauth_refresh_form(const GoogleOAuthClient *client,const char *refresh,GoogleSecret *form){
 if(!form)return -1;google_secret_clear_value(form);
 if(!client_valid(client)||!ascii_token(refresh,1,4096,"-._~+/="))return -1;
 GString *s=g_string_new(NULL);param(s,"grant_type","refresh_token");param(s,"client_id",client->id);param(s,"client_secret",client->secret);param(s,"refresh_token",refresh);return finish_form(s,form);
}
static int scope_parse(const char *scope){
 if(!scope||!*scope||strlen(scope)>4096)return 0;char **parts=g_strsplit(scope," ",-1);int result=0;
 for(size_t i=0;parts[i];i++){
  if(!strcmp(parts[i],SCOPE_CALENDAR))result|=1;
  else if(!strcmp(parts[i],SCOPE_CALENDAR_WRITE))result|=4;
  else if(!strcmp(parts[i],SCOPE_TASKS))result|=2;
  else if(!strcmp(parts[i],SCOPE_TASKS_WRITE))result|=2|8;
  else if(*parts[i]){result=0;break;}
 }
 g_strfreev(parts);return scopes_valid(result)?result:0;
}
int google_oauth_token_parse(const uint8_t *body,size_t length,int requested,int previous,gboolean initial,GoogleOAuthToken *token){
 if(!token)return -1;google_oauth_token_clear(token);if(!scopes_valid(requested)||(!initial&&!scopes_valid(previous)))return -1;
 json_object *obj=oauth_object(body,length),*expires=NULL,*error=NULL;const char *access=NULL,*refresh=NULL,*type=NULL,*scope=NULL;
 if(!obj)return -1;
 gboolean ok=!json_object_object_get_ex(obj,"error",&error)&&oauth_string(obj,"access_token",&access,TRUE)&&oauth_string(obj,"refresh_token",&refresh,initial)&&
  oauth_string(obj,"token_type",&type,TRUE)&&!g_ascii_strcasecmp(type,"Bearer")&&oauth_string(obj,"scope",&scope,initial)&&
  ascii_token(access,1,4096,"-._~+/=")&&(!refresh||ascii_token(refresh,1,4096,"-._~+/="))&&
  json_object_object_get_ex(obj,"expires_in",&expires)&&json_object_get_type(expires)==json_type_int;
 int scopes=scope?scope_parse(scope):previous;int64_t seconds=ok?json_object_get_int64(expires):0;
 ok=ok&&scopes_valid(scopes)&&(scopes&requested)==scopes&&seconds>=1&&seconds<=86400;
 if(ok){g_strlcpy(token->access,access,sizeof token->access);if(refresh)g_strlcpy(token->refresh,refresh,sizeof token->refresh);token->expires=(uint32_t)seconds;token->scopes=scopes;}
 json_object_put(obj);return ok?0:-1;
}
