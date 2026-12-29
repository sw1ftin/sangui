#include "../native/google_calendar_view.h"
#include <assert.h>
#include <string.h>
int main(void){
 GTimeZone*z=g_time_zone_new_identifier("America/New_York");assert(z);char a[65],b[65];int64_t times[2];int32_t local[4];
 assert(!google_calendar_month_window(z,2026,3,a,b)&&!strcmp(a,"2026-03-01T05:00:00Z")&&!strcmp(b,"2026-04-01T04:00:00Z"));
 assert(!google_calendar_day_window(z,2026,3,8,times)&&times[1]-times[0]==23*3600);
 assert(!google_calendar_local_minute(z,times[0]+3*3600,local)&&local[0]==2026&&local[1]==3&&local[2]==8&&local[3]==240);
 assert(!google_calendar_day_window(z,2026,11,1,times)&&times[1]-times[0]==25*3600);
 assert(!google_calendar_month_window(z,2026,12,a,b)&&!strcmp(b,"2027-01-01T05:00:00Z"));
 assert(google_calendar_month_window(z,9999,12,a,b)<0&&!a[0]&&!b[0]);
 assert(google_calendar_day_window(z,2026,2,30,times)<0&&!times[0]);
 assert(!google_calendar_local_time_utc(z,2026,3,8,180,a)&&!strcmp(a,"2026-03-08T07:00:00Z"));
 assert(google_calendar_local_time_utc(z,2026,3,8,150,a)<0&&!a[0]);
 assert(google_calendar_local_time_utc(z,2026,11,1,90,a)<0&&!a[0]);
 assert(!google_calendar_local_time_utc(z,2026,11,1,120,a)&&!strcmp(a,"2026-11-01T07:00:00Z"));
 assert(google_calendar_local_time_utc(z,2026,2,30,0,a)<0&&!a[0]);
 g_time_zone_unref(z);g_print("PASS: Calendar month/day bounds and timed event display follow local DST\n");
}
