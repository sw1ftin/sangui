#include "../native/google_calendar_json.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int parse(const char*s,int provider,GooglePage*p){return google_page_parse((const uint8_t*)s,strlen(s),provider,p);}
int main(void){
 GooglePage p={0};
 const char*calendar="{\"items\":["
  "{\"id\":\"all\",\"etag\":\"r1\",\"summary\":\"Fixture\",\"updated\":\"2026-12-28T00:00:00Z\",\"start\":{\"date\":\"2026-12-28\"},\"end\":{\"date\":\"2026-12-30\"}},"
  "{\"id\":\"time\",\"etag\":\"r2\",\"summary\":\"Fixture\",\"start\":{\"dateTime\":\"2026-12-28T23:30:00+05:00\"},\"end\":{\"dateTime\":\"2026-12-29T01:00:00+05:00\"}},"
  "{\"id\":\"gone\",\"status\":\"cancelled\"}],\"nextSyncToken\":\"cursor\"}";
 assert(parse(calendar,1,&p)==0&&p.rows->len==3&&!p.next[0]&&!strcmp(p.cursor,"cursor"));
 GoogleRecord*a=g_ptr_array_index(p.rows,0),*b=g_ptr_array_index(p.rows,1),*c=g_ptr_array_index(p.rows,2);
 assert(a->kind==1&&a->end-a->start==2&&!strcmp(a->title,"Fixture"));
 assert(b->kind==2&&b->end-b->start==5400&&b->start==1798482600);
 assert(c->deleted&&c->kind==0&&!strcmp(c->id,"gone"));
 google_page_clear(&p);
 const char*tasks="{\"items\":[{\"id\":\"todo\",\"parent\":\"none\",\"etag\":\"r1\",\"title\":\"Task\",\"due\":\"2027-01-01T00:00:00+14:00\",\"status\":\"completed\"},{\"id\":\"none\",\"etag\":\"r2\",\"title\":\"No date\",\"status\":\"needsAction\"},{\"id\":\"gone\",\"deleted\":true}],\"nextPageToken\":\"next\"}";
 assert(parse(tasks,2,&p)==0&&p.rows->len==3&&!strcmp(p.next,"next")&&!p.cursor[0]);
 a=g_ptr_array_index(p.rows,0);b=g_ptr_array_index(p.rows,1);c=g_ptr_array_index(p.rows,2);
 assert(a->kind==3&&a->completed&&a->start==739982&&a->end==0&&!strcmp(a->parent,"none"));
 assert(b->kind==3&&b->start==0&&!b->completed&&c->deleted);
 google_page_clear(&p);
 const char*bad[]={"[]","{}","{\"error\":{\"message\":\"not an empty page\"}}","{\"kind\":\"tasks#tasks\",\"items\":[]}","{\"items\":null}","{\"items\":[{\"id\":\"x\\u0000y\",\"status\":\"cancelled\"}]}",
  "{\"items\":[{\"id\":\"x\",\"etag\":\"r\",\"start\":{\"date\":\"2026-02-29\"},\"end\":{\"date\":\"2026-03-01\"}}]}",
  "{\"items\":[{\"id\":\"x\",\"etag\":\"r\",\"start\":{\"date\":\"2026-12-28\"},\"end\":{\"dateTime\":\"2026-12-28T01:00:00Z\"}}]}",
  "{\"items\":[{\"id\":\"x\",\"etag\":\"r\",\"start\":{\"dateTime\":\"2026-12-28T11:00:00\"},\"end\":{\"dateTime\":\"2026-12-28T12:00:00\"}}]}",
  "{\"items\":[]} junk", "{\"items\":[],\"nextPageToken\":\"a\",\"nextSyncToken\":\"b\"}"};
 for(size_t i=0;i<sizeof bad/sizeof bad[0];i++){assert(parse(bad[i],1,&p)<0&&!p.rows);}
 assert(parse("{\"kind\":\"tasks#tasks\"}",2,&p)==0&&p.rows->len==0);google_page_clear(&p);
 assert(parse("{\"items\":[{\"id\":\"instance\",\"etag\":\"r\",\"recurringEventId\":\"series\",\"originalStartTime\":{\"date\":\"2027-01-01\"},\"start\":{\"date\":\"2027-01-02\"},\"end\":{\"date\":\"2027-01-03\"}}]}",1,&p)==0);
 a=g_ptr_array_index(p.rows,0);assert(!strcmp(a->series,"series")&&a->original_kind==1&&a->original_start==739982);google_page_clear(&p);
 assert(parse("{\"items\":[{\"id\":\"x\",\"etag\":\"r\",\"summary\":\"bad\\u202e title\\n\",\"start\":{\"date\":\"2026-12-28\"},\"end\":{\"date\":\"2026-12-29\"}}]}",1,&p)==0);
 a=g_ptr_array_index(p.rows,0);assert(!strstr(a->title,"\xe2\x80\xae")&&!strchr(a->title,'\n'));google_page_clear(&p);
 char*url=google_calendar_events_url("../id?x=1",NULL,"page token",NULL,NULL);
 assert(url&&strstr(url,"https://www.googleapis.com/calendar/v3/calendars/..%2Fid%3Fx%3D1/events?")&&strstr(url,"pageToken=page%20token")&&!strstr(url,"/../"));g_free(url);
 url=google_calendar_events_url("id","sync token",NULL,NULL,NULL);
 assert(url&&strstr(url,"syncToken=sync%20token")&&!strstr(url,"timeMin"));g_free(url);
 assert(!google_calendar_events_url("id","sync",NULL,"2026-12-28T00:00:00Z","2027-01-01T00:00:00Z"));
 assert(!google_calendar_events_url("..",NULL,NULL,NULL,NULL));
 assert(!google_tasks_url(".",NULL,NULL));
 url=google_tasks_url("id/a",NULL,"2026-12-28T00:00:00Z");
 assert(url&&strstr(url,"https://tasks.googleapis.com/tasks/v1/lists/id%2Fa/tasks?")&&strstr(url,"showDeleted=true")&&strstr(url,"updatedMin="));g_free(url);
 assert(parse("{\"items\":[{\"id\":\"timezone\",\"etag\":\"r\",\"start\":{\"dateTime\":\"2027-01-02T10:00:00\",\"timeZone\":\"Europe/Paris\"},\"end\":{\"dateTime\":\"2027-01-02T11:00:00\",\"timeZone\":\"Europe/Paris\"}}]}",1,&p)==0);
 a=g_ptr_array_index(p.rows,0);assert(a->end-a->start==3600);google_page_clear(&p);
 assert(parse("{\"items\":[{\"id\":\"ambiguous\",\"etag\":\"r\",\"start\":{\"dateTime\":\"2027-10-31T02:30:00\",\"timeZone\":\"Europe/Paris\"},\"end\":{\"dateTime\":\"2027-10-31T03:30:00\",\"timeZone\":\"Europe/Paris\"}}]}",1,&p)<0);
 const char*source_data="{\"kind\":\"calendar#calendarList\",\"items\":[{\"id\":\"me@example.invalid\",\"summary\":\"Personal\",\"accessRole\":\"owner\",\"primary\":true},{\"id\":\"shared\",\"summary\":\"Shared\",\"accessRole\":\"reader\"},{\"id\":\"busy\",\"summary\":\"Availability\",\"accessRole\":\"freeBusyReader\"}],\"nextPageToken\":\"p\"}";
 GoogleSourcePage sources={0};assert(google_sources_parse((const uint8_t*)source_data,strlen(source_data),1,&sources)==0&&sources.rows->len==3&&!strcmp(sources.next,"p"));
 GoogleSource*first=g_ptr_array_index(sources.rows,0),*second=g_ptr_array_index(sources.rows,1),*third=g_ptr_array_index(sources.rows,2);
 assert(first->readable&&first->writable&&first->primary&&!strcmp(first->label,"Personal"));
 assert(second->readable&&!second->writable&&!third->readable&&!third->writable);
 google_sources_clear(&sources);
 url=google_sources_url(1,"page token");assert(url&&strstr(url,"https://www.googleapis.com/calendar/v3/users/me/calendarList?")&&strstr(url,"pageToken=page%20token"));g_free(url);
 url=google_sources_url(2,NULL);assert(url&&strstr(url,"https://tasks.googleapis.com/tasks/v1/users/@me/lists?"));g_free(url);
 assert(!google_sources_url(3,NULL));
 assert(parse("{\"items\":[{\"id\":\"special\",\"etag\":\"r\",\"eventType\":\"outOfOffice\",\"start\":{\"date\":\"2027-01-01\"},\"end\":{\"date\":\"2027-01-02\"}}]}",1,&p)==0);
 a=g_ptr_array_index(p.rows,0);assert(!a->editable);google_page_clear(&p);
 const char*prefix="{\"items\":[{\"id\":\"simple\",\"etag\":\"r\",\"start\":{\"date\":\"2027-01-01\"},\"end\":{\"date\":\"2027-01-02\"}";
 const char*meta[]={",\"organizer\":{\"self\":true}",",\"organizer\":{\"self\":false}",",\"organizer\":{\"self\":true},\"attendees\":[{}]",",\"organizer\":{\"self\":true},\"attendeesOmitted\":true",",\"organizer\":{\"self\":true},\"locked\":true",",\"organizer\":{\"self\":true},\"privateCopy\":true",",\"organizer\":{\"self\":true},\"recurrence\":[\"RRULE:FREQ=DAILY\"]",""};
 for(size_t i=0;i<sizeof meta/sizeof meta[0];i++){char*doc=g_strconcat(prefix,meta[i],"}]}",NULL);assert(parse(doc,1,&p)==0);a=g_ptr_array_index(p.rows,0);assert(a->editable==(i==0));google_page_clear(&p);g_free(doc);}
 puts("PASS: bounded Google Calendar/Tasks JSON projection, cancellation/date semantics and fixed encoded API origins");
}
