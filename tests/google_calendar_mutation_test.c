#include "../native/google_calendar_mutation.h"
#include <assert.h>
#include <string.h>
int main(void){
 GoogleMutation m={.provider=1,.operation=1,.scopes=5,.kind=1,.fields=3,.enabled=TRUE,.confirmed=TRUE,.writable=TRUE,.source="primary/test",.title="Meeting",.start="2026-12-28",.end="2026-12-29",.creation_id="00112233445566778899aabbccddeeff"};GoogleMutationRequest r={0};
 assert(!google_mutation_request(&m,&r)&&strstr(r.url,"primary%2Ftest/events")&&strstr(r.body,"00112233445566778899aabbccddeeff")&&!r.etag);google_mutation_request_clear(&r);
 m.confirmed=FALSE;assert(google_mutation_request(&m,&r)<0&&!r.url);m.confirmed=TRUE;m.scopes=1;assert(google_mutation_request(&m,&r)<0);m.scopes=13;assert(google_mutation_request(&m,&r)<0&&!r.url);m.scopes=5;
 m.operation=2;m.creation_id[0]=0;strcpy(m.id,"opaque/event");strcpy(m.revision,"\"revision\"");
 assert(!google_mutation_request(&m,&r)&&strstr(r.url,"opaque%2Fevent")&&!strcmp(r.etag,"\"revision\"")&&strstr(r.body,"Meeting"));google_mutation_request_clear(&r);
 m.fields=1;m.start[0]=m.end[0]=0;assert(!google_mutation_request(&m,&r)&&strstr(r.body,"summary")&&!strstr(r.body,"start")&&!strstr(r.body,"end"));google_mutation_request_clear(&r);m.fields=3;strcpy(m.start,"2026-12-28");strcpy(m.end,"2026-12-29");
 strcpy(m.revision,"*" );assert(google_mutation_request(&m,&r)<0);strcpy(m.revision,"\"bad\"\r\nX-Header: value");assert(google_mutation_request(&m,&r)<0);
 strcpy(m.revision,"W/\"weak\"");assert(google_mutation_request(&m,&r)<0);strcpy(m.revision,"\"revision\"");
 m.operation=3;m.title[0]=m.start[0]=m.end[0]=0;m.kind=0;m.fields=0;assert(!google_mutation_request(&m,&r)&&!r.body&&r.etag);google_mutation_request_clear(&r);
 assert(google_mutation_status(2,0,412)==2&&google_mutation_status(3,0,204)==0&&google_mutation_status(1,-1,0)==3);
 m.provider=2;m.scopes=10;m.operation=1;m.kind=3;m.fields=7;m.id[0]=m.revision[0]=0;strcpy(m.title,"Task");strcpy(m.start,"2026-12-28");m.completed=TRUE;
 assert(!google_mutation_request(&m,&r)&&strstr(r.url,"tasks.googleapis.com")&&strstr(r.body,"2026-12-28T00:00:00Z")&&strstr(r.body,"completed"));google_mutation_request_clear(&r);
 strcpy(m.source,"..");assert(google_mutation_request(&m,&r)<0);g_print("PASS: explicit write scope, strict conditional revision, bounded fixed-origin typed mutation and no auto retry\n");
}
