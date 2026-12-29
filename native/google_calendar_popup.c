#include "google_calendar_view.h"
#include "config.h"
#include "google_calendar_provider.h"
#include <string.h>
int32_t sangui_shm_google_popup_config(int32_t *flags,uint64_t count,uint8_t*out,uint64_t cap){
 if(!flags||count<3||!out||cap>2048)return -1;memset(flags,0,3*sizeof *flags);
 GoogleCalendarConfig c={0};if(cfg_google_calendar_read(&c))return -1;
 size_t n=0;const char*fields[]={c.connection,c.calendar,c.tasks};
 for(size_t i=0;i<G_N_ELEMENTS(fields);i++){size_t len=strlen(fields[i])+1;if(len>cap-n)return -1;memcpy(out+n,fields[i],len);n+=len;}
 flags[0]=c.enabled;flags[1]=c.connected;flags[2]=c.scopes;return (int32_t)n;
}
int32_t sangui_shm_google_popup_month(int32_t year,int32_t month,uint8_t*out,uint64_t cap){
 if(!out||cap<130)return -1;char min[65]={0},max[65]={0};GTimeZone*z=g_time_zone_new_local();
 int rc=google_calendar_month_window(z,year,month,min,max);g_time_zone_unref(z);if(rc)return -1;
 memcpy(out,min,65);memcpy(out+65,max,65);return 0;
}
int32_t sangui_shm_google_popup_day(int32_t year,int32_t month,int32_t day,int64_t*out,uint64_t cap){
 if(!out||cap<2)return -1;GTimeZone*z=g_time_zone_new_local();int rc=google_calendar_day_window(z,year,month,day,out);g_time_zone_unref(z);return rc;
}
int32_t sangui_shm_google_popup_local(int64_t timestamp,int32_t*out,uint64_t cap){
 if(!out||cap<4)return -1;GTimeZone*z=g_time_zone_new_local();int rc=google_calendar_local_minute(z,timestamp,out);g_time_zone_unref(z);return rc;
}

int32_t sangui_shm_google_editor_utc(int32_t year,int32_t month,int32_t day,int32_t minute,uint8_t*out,uint64_t cap){
 if(!out||cap!=65)return -1;GTimeZone*z=g_time_zone_new_local();int rc=google_calendar_local_time_utc(z,year,month,day,minute,(char*)out);g_time_zone_unref(z);return rc;
}
int32_t sangui_shm_google_editor_identity(uint8_t*out,uint64_t cap){if(!out||cap!=33)return -1;return google_provider_connection_id((char*)out);}
