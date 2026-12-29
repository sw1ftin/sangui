#include "../native/google_calendar_write.c"
#include <assert.h>
static int writes,transport;static long reply=200;
int google_http_mutation(const GoogleMutation*m,const char*t,GCancellable*c,GoogleHttpResponse*r){(void)m;(void)t;(void)c;(void)r;assert(!"unexpected real transport");return -1;}
void google_http_response_clear(GoogleHttpResponse*r){(void)r;}
static int fake(const GoogleMutation*m,const char*t,GCancellable*c,GoogleHttpResponse*r){assert(m->confirmed&&!strcmp(t,"inert-token")&&!g_cancellable_is_cancelled(c));writes++;r->status=reply;return transport;}
int main(void){
 GoogleProviderSession s={.connection="00112233445566778899aabbccddeeff",.token={.scopes=5,.access="inert-token"},.expires_at=0};s.expires_at=g_get_monotonic_time()+G_USEC_PER_SEC*60;
 GoogleMutation m={.provider=1,.operation=2,.scopes=5,.kind=1,.fields=3,.enabled=TRUE,.writable=TRUE,.source="source",.id="event",.revision="\"etag\"",.title="Meeting",.start="2026-12-28",.end="2026-12-29"};
 GoogleProviderResult r;GCancellable*c=g_cancellable_new();
 assert(google_provider_write_with(s.connection,&s,&m,c,&r,fake)==GOOGLE_PROVIDER_DISABLED&&!writes);
 m.confirmed=TRUE;s.token.scopes=1;assert(google_provider_write_with(s.connection,&s,&m,c,&r,fake)==GOOGLE_PROVIDER_REAUTHORIZE&&!writes);s.token.scopes=13;assert(google_provider_write_with(s.connection,&s,&m,c,&r,fake)==GOOGLE_PROVIDER_REAUTHORIZE&&!writes);s.token.scopes=5;
 m.scopes=13;assert(google_provider_write_with(s.connection,&s,&m,c,&r,fake)==GOOGLE_PROVIDER_REAUTHORIZE&&!writes);m.scopes=5;
 assert(google_provider_write_with("different",&s,&m,c,&r,fake)==GOOGLE_PROVIDER_ERROR&&!writes);
 reply=412;assert(google_provider_write_with(s.connection,&s,&m,c,&r,fake)==GOOGLE_PROVIDER_WRITE_CONFLICT&&writes==1);
 transport=-1;assert(google_provider_write_with(s.connection,&s,&m,c,&r,fake)==GOOGLE_PROVIDER_WRITE_UNCERTAIN&&writes==2&&!r.retry_after);
 transport=0;reply=200;assert(google_provider_write_with(s.connection,&s,&m,c,&r,fake)==GOOGLE_PROVIDER_OK&&writes==3);
 g_cancellable_cancel(c);assert(google_provider_write_with(s.connection,&s,&m,c,&r,fake)==GOOGLE_PROVIDER_CANCELLED&&writes==3);g_object_unref(c);
 g_print("PASS: provider write refuses implicit, wrong connection and missing consent; conflicts/uncertain are distinct and never replayed\n");
}
