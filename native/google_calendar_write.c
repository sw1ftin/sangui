#include "google_calendar_write.h"
#include "google_calendar_http.h"
#include <string.h>
typedef int (*GoogleMutationTransport)(const GoogleMutation*,const char*,GCancellable*,GoogleHttpResponse*);
static int outcome(GoogleProviderResult*r,int status){if(r){r->status=status;r->retry_after=0;}return status;}
static int google_provider_write_with(const char*connection,const GoogleProviderSession*s,const GoogleMutation*m,GCancellable*cancel,GoogleProviderResult*r,GoogleMutationTransport write){
 if(!m||!m->enabled||!m->confirmed)return outcome(r,GOOGLE_PROVIDER_DISABLED);
 if(!s||!connection||strlen(connection)!=32||strcmp(connection,s->connection)||!write)return outcome(r,GOOGLE_PROVIDER_ERROR);
 if(cancel&&g_cancellable_is_cancelled(cancel))return outcome(r,GOOGLE_PROVIDER_CANCELLED);
 int required=m->provider==1?5:m->provider==2?10:0;
 if(!required||!google_mutation_scopes_valid(s->token.scopes)||!google_mutation_scopes_valid(m->scopes)||(s->token.scopes&required)!=required||(m->scopes&required)!=required)return outcome(r,GOOGLE_PROVIDER_REAUTHORIZE);
 if(s->expires_at<=g_get_monotonic_time()+15*G_USEC_PER_SEC||!s->token.access[0])return outcome(r,GOOGLE_PROVIDER_NEEDS_TOKEN);
 GoogleMutationRequest checked={0};if(google_mutation_request(m,&checked))return outcome(r,GOOGLE_PROVIDER_ERROR);google_mutation_request_clear(&checked);
 GoogleHttpResponse response={0};int transport=write(m,s->token.access,cancel,&response);int status=google_mutation_status(m->operation,transport,response.status);google_http_response_clear(&response);
 /* Cancellation after transport started is not proof of no write. Report uncertainty. */
 return outcome(r,status==0?GOOGLE_PROVIDER_OK:status==2?GOOGLE_PROVIDER_WRITE_CONFLICT:status==3?GOOGLE_PROVIDER_WRITE_UNCERTAIN:status==4?GOOGLE_PROVIDER_REAUTHORIZE:GOOGLE_PROVIDER_ERROR);
}
int google_provider_write(const char*connection,const GoogleProviderSession*s,const GoogleMutation*m,GCancellable*cancel,GoogleProviderResult*r){
 return google_provider_write_with(connection,s,m,cancel,r,google_http_mutation);
}
