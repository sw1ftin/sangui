#include "../native/google_calendar_oauth.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define PARSE(s,c) google_oauth_client_parse((const uint8_t*)(s),strlen(s),(c))
#define TOKEN(s,required,old,initial,t) google_oauth_token_parse((const uint8_t*)(s),strlen(s),(required),(old),(initial),(t))
int main(void){
 GoogleOAuthClient client={0};
 const char *json="{\"installed\":{\"client_id\":\"123-fixture.apps.googleusercontent.com\",\"client_secret\":\"inert-client\",\"auth_uri\":\"https://untrusted.invalid\"}}";
 assert(PARSE(json,&client)==0&&!strcmp(client.id,"123-fixture.apps.googleusercontent.com")&&!strcmp(client.secret,"inert-client"));
 assert(PARSE("{\"web\":{\"client_id\":\"123-fixture.apps.googleusercontent.com\",\"client_secret\":\"inert\"}}",&(GoogleOAuthClient){0})<0);
 char *challenge=google_oauth_challenge("dBjftJeZ4CVP-mB92K27uhbUJU1p1r_wW1gFWFOEjXk");assert(challenge&&!strcmp(challenge,"E9Melhoa2OwvFrEMTJguCHaoeK1t8URWbuGJSstw-cM"));g_free(challenge);
 assert(!google_oauth_challenge("short"));
 GoogleOAuthAttempt refused={0};for(int mask=4;mask<=15;mask++)if(mask!=5&&mask!=7&&mask!=10&&mask!=11&&mask!=15)assert(google_oauth_attempt_create(43210,mask,&refused)<0&&!refused.state[0]&&!refused.verifier[0]);
 assert(!google_oauth_attempt_create(43210,1,&refused));refused.scopes=4;assert(!google_oauth_auth_url(&client,&refused));char *bad_scope_callback=g_strdup_printf("/?state=%s&code=inert",refused.state);assert(google_oauth_callback(&refused,bad_scope_callback)<0);g_free(bad_scope_callback);
 refused.consumed=TRUE;strcpy(refused.code,"inert");GoogleSecret refused_form={0};assert(google_oauth_code_form(&client,&refused,&refused_form)<0&&!refused_form.data);google_oauth_attempt_clear(&refused);
 GoogleOAuthAttempt attempt={0};assert(google_oauth_attempt_create(43210,3,&attempt)==0&&strlen(attempt.state)==43&&strlen(attempt.verifier)==43);
 char *auth=google_oauth_auth_url(&client,&attempt);assert(auth&&g_str_has_prefix(auth,"https://accounts.google.com/o/oauth2/v2/auth?")&&!strstr(auth,"untrusted")&&!strstr(auth,"inert-client")&&strstr(auth,"code_challenge_method=S256")&&strstr(auth,"access_type=offline")&&strstr(auth,"127.0.0.1%3A43210%2F"));g_free(auth);
 assert(google_oauth_callback(&attempt,"/?state=wrong&code=inert")<0&&!attempt.code[0]);
 char *target=g_strdup_printf("/?state=%s&code=inert%%2Dcode",attempt.state);
 assert(google_oauth_callback(&attempt,target)==0&&!strcmp(attempt.code,"inert-code"));
 assert(google_oauth_callback(&attempt,target)<0);g_free(target);
 GoogleSecret form={0};assert(google_oauth_code_form(&client,&attempt,&form)==0&&strstr((char*)form.data,"grant_type=authorization_code")&&strstr((char*)form.data,"code=inert-code")&&strstr((char*)form.data,"code_verifier=")&&strstr((char*)form.data,"client_secret=inert-client"));google_secret_clear_value(&form);
 google_oauth_attempt_clear(&attempt);assert(!attempt.state[0]&&!attempt.verifier[0]&&!attempt.code[0]);
 assert(google_oauth_attempt_create(43210,3,&attempt)==0);
 target=g_strdup_printf("/?state=%s&code=ok&code=other",attempt.state);assert(google_oauth_callback(&attempt,target)<0);g_free(target);
 target=g_strdup_printf("/?state=%s&code=bad%%00code",attempt.state);assert(google_oauth_callback(&attempt,target)<0);g_free(target);
 target=g_strdup_printf("/?state=%s&error=access_denied",attempt.state);assert(google_oauth_callback(&attempt,target)==1);g_free(target);google_oauth_attempt_clear(&attempt);
 GoogleOAuthToken token={0};
 const char *response="{\"access_token\":\"inert-access\",\"refresh_token\":\"inert-refresh\",\"token_type\":\"Bearer\",\"expires_in\":3600,\"scope\":\"https://www.googleapis.com/auth/calendar.readonly https://www.googleapis.com/auth/tasks.readonly\"}";
 assert(TOKEN(response,3,0,TRUE,&token)==0&&token.scopes==3&&token.expires==3600&&!strcmp(token.refresh,"inert-refresh"));google_oauth_token_clear(&token);
 assert(TOKEN(response,1,0,TRUE,&token)<0);
 const char *too_wide="{\"access_token\":\"inert-access\",\"refresh_token\":\"inert-refresh\",\"token_type\":\"Bearer\",\"expires_in\":3600,\"scope\":\"https://www.googleapis.com/auth/calendar.readonly https://www.googleapis.com/auth/calendar.events\"}";
 assert(TOKEN(too_wide,1,0,TRUE,&token)<0&&!token.access[0]);assert(TOKEN(too_wide,5,0,TRUE,&token)==0&&token.scopes==5);google_oauth_token_clear(&token);
 const char *tasks_write="{\"access_token\":\"inert-access\",\"refresh_token\":\"inert-refresh\",\"token_type\":\"Bearer\",\"expires_in\":3600,\"scope\":\"https://www.googleapis.com/auth/tasks\"}";
 assert(TOKEN(tasks_write,2,0,TRUE,&token)<0&&!token.access[0]);assert(TOKEN(tasks_write,10,0,TRUE,&token)==0&&token.scopes==10);google_oauth_token_clear(&token);
 assert(TOKEN(response,3,4,FALSE,&token)<0&&!token.access[0]);
 assert(TOKEN("{\"access_token\":\"inert\",\"token_type\":\"Bearer\",\"expires_in\":3600}",3,3,FALSE,&token)==0&&token.scopes==3&&!token.refresh[0]);google_oauth_token_clear(&token);
 assert(TOKEN("{\"access_token\":\"inert\",\"token_type\":\"Bearer\",\"expires_in\":3600}",3,3,TRUE,&token)<0);
 assert(TOKEN("{\"access_token\":\"bad\\r\\n\",\"token_type\":\"Bearer\",\"expires_in\":3600}",3,3,FALSE,&token)<0);
 assert(google_oauth_refresh_form(&client,"inert-refresh",&form)==0&&strstr((char*)form.data,"grant_type=refresh_token")&&strstr((char*)form.data,"refresh_token=inert-refresh"));google_secret_clear_value(&form);
 google_oauth_client_clear(&client);assert(!client.id[0]&&!client.secret[0]);
 puts("PASS: inert Desktop OAuth PKCE, strict state/callback, fixed endpoint and least-scope token validation");
}
