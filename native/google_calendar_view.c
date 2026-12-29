#include "google_calendar_view.h"
#include <string.h>
static GDateTime *midnight(GTimeZone*z,int year,int month,int day){
 return z&&g_date_valid_dmy(day,month,year)?g_date_time_new(z,year,month,day,0,0,0):NULL;
}
static int utc_text(GDateTime*local,char out[65]){
 GDateTime*utc=local?g_date_time_to_utc(local):NULL;if(!utc)return -1;
 char*text=g_date_time_format(utc,"%Y-%m-%dT%H:%M:%SZ");g_date_time_unref(utc);if(!text)return -1;
 int rc=strlen(text)<65?0:-1;if(!rc)g_strlcpy(out,text,65);g_free(text);return rc;
}
int google_calendar_month_window(GTimeZone*z,int year,int month,char min[65],char max[65]){
 if(!min||!max)return -1;min[0]=max[0]=0;
 if(year<1||year>9999||month<1||month>12||(year==9999&&month==12))return -1;
 GDateTime*a=midnight(z,year,month,1),*b=midnight(z,year+(month==12),month==12?1:month+1,1);
 int rc=-1;if(a&&b&&g_date_time_compare(a,b)<0&&!utc_text(a,min)&&!utc_text(b,max))rc=0;
 if(a)g_date_time_unref(a);if(b)g_date_time_unref(b);if(rc)min[0]=max[0]=0;return rc;
}
int google_calendar_day_window(GTimeZone*z,int year,int month,int day,int64_t out[2]){
 if(!out)return -1;out[0]=out[1]=0;if(year<1||year>9999||month<1||month>12||day<1||day>31)return -1;
 GDateTime*a=midnight(z,year,month,day);if(!a)return -1;
 GDate d;g_date_clear(&d,1);g_date_set_dmy(&d,day,month,year);g_date_add_days(&d,1);
 GDateTime*b=midnight(z,g_date_get_year(&d),g_date_get_month(&d),g_date_get_day(&d));
 int rc=-1;if(b&&g_date_time_compare(a,b)<0){out[0]=g_date_time_to_unix(a);out[1]=g_date_time_to_unix(b);rc=0;}
 g_date_time_unref(a);if(b)g_date_time_unref(b);return rc;
}
int google_calendar_local_minute(GTimeZone*z,int64_t timestamp,int32_t out[4]){
 if(!out)return -1;memset(out,0,4*sizeof *out);if(!z||timestamp< -62135596800LL||timestamp>=253402300800LL)return -1;
 GDateTime*utc=g_date_time_new_from_unix_utc(timestamp);if(!utc)return -1;
 GDateTime*d=g_date_time_to_timezone(utc,z);g_date_time_unref(utc);if(!d)return -1;
 out[0]=g_date_time_get_year(d);out[1]=g_date_time_get_month(d);out[2]=g_date_time_get_day_of_month(d);out[3]=g_date_time_get_hour(d)*60+g_date_time_get_minute(d);g_date_time_unref(d);return 0;
}
int google_calendar_local_time_utc(GTimeZone*z,int year,int month,int day,int minute,char out[65]){
 if(!out)return -1;out[0]=0;if(!z||year<1||year>9999||month<1||month>12||day<1||day>31||minute<0||minute>=1440||!g_date_valid_dmy(day,month,year))return -1;
 GDateTime*naive=g_date_time_new_utc(year,month,day,minute/60,minute%60,0);if(!naive)return -1;
 int64_t local=g_date_time_to_unix(naive);g_date_time_unref(naive);
 int a=g_time_zone_find_interval(z,G_TIME_TYPE_STANDARD,local),b=g_time_zone_find_interval(z,G_TIME_TYPE_DAYLIGHT,local);
 if((a<0&&b<0)||(a>=0&&b>=0&&g_time_zone_get_offset(z,a)!=g_time_zone_get_offset(z,b)))return -1;
 GDateTime*t=g_date_time_new(z,year,month,day,minute/60,minute%60,0);if(!t)return -1;
 int rc=g_date_time_get_year(t)==year&&g_date_time_get_month(t)==month&&g_date_time_get_day_of_month(t)==day&&g_date_time_get_hour(t)*60+g_date_time_get_minute(t)==minute?utc_text(t,out):-1;
 g_date_time_unref(t);if(rc)out[0]=0;return rc;
}
