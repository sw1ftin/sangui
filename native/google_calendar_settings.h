#ifndef SANGUI_GOOGLE_CALENDAR_SETTINGS_H
#define SANGUI_GOOGLE_CALENDAR_SETTINGS_H
#include "google_calendar_config.h"
#include "google_calendar_jobs.h"
typedef struct {
 int (*load)(void *,GoogleCalendarConfig *);
 int (*save)(void *,const GoogleCalendarConfig *);
 int (*capability)(void *);
 int (*identity)(void *,char *);
 uint64_t (*start)(void *,const GoogleJobRequest *);
 int (*info)(void *,uint64_t,GoogleJobInfo *);
 void (*cancel)(void *,uint64_t);
 int (*consume)(void *,uint64_t);
 void (*forget)(void *);
} GoogleCalendarSettingsOps;
typedef struct {
 GoogleCalendarConfig config;
 GoogleCalendarSettingsOps ops;
 void *context;
 uint64_t job;
 int kind,status;
 bool cancelled,ready;
} GoogleCalendarSettings;
int google_calendar_settings_init(GoogleCalendarSettings *,const GoogleCalendarSettingsOps *,void *);
int google_calendar_settings_enable(GoogleCalendarSettings *,int enabled);
int google_calendar_settings_scope(GoogleCalendarSettings *,int scope);
int google_calendar_settings_connect(GoogleCalendarSettings *,const char *client_file);
int google_calendar_settings_disconnect(GoogleCalendarSettings *);
void google_calendar_settings_cancel(GoogleCalendarSettings *);
int google_calendar_settings_tick(GoogleCalendarSettings *);
/* Return 1 when external consent metadata changed; callers must repaint before action. */
int google_calendar_settings_reconcile(GoogleCalendarSettings *);
int google_calendar_settings_source(GoogleCalendarSettings *,int provider,const char *id);
#endif
