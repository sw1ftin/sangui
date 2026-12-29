#ifndef SANGUI_GOOGLE_CALENDAR_CONFIG_H
#define SANGUI_GOOGLE_CALENDAR_CONFIG_H
#include <glib.h>
#include <stdbool.h>
typedef struct {
 bool enabled,connected;
 int scopes;
 char connection[33],calendar[513],tasks[513];
} GoogleCalendarConfig;
bool google_calendar_scopes_valid(int scopes);
int google_calendar_config_read(GKeyFile *key,GoogleCalendarConfig *out);
int google_calendar_config_apply(GKeyFile *key,const GoogleCalendarConfig *value,int (*save)(void *),void *context);
#endif
