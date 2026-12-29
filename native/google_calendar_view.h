#ifndef SANGUI_GOOGLE_CALENDAR_VIEW_H
#define SANGUI_GOOGLE_CALENDAR_VIEW_H
#include <glib.h>
#include <stdint.h>
int google_calendar_month_window(GTimeZone *,int year,int month,char min[65],char max[65]);
int google_calendar_day_window(GTimeZone *,int year,int month,int day,int64_t out[2]);
int google_calendar_local_minute(GTimeZone *,int64_t timestamp,int32_t out[4]);
int google_calendar_local_time_utc(GTimeZone *,int year,int month,int day,int minute,char out[65]);
#endif
