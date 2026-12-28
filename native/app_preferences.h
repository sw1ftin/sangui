#ifndef SANGUI_APP_PREFERENCES_H
#define SANGUI_APP_PREFERENCES_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
/* User entry 0 absent, 1 owned entry, 2 owned hidden override,
 * 3 unrelated active entry, 4 unrelated hidden entry. */
int app_pref_autostart_fact(const char *id,int32_t out[3]);
int app_pref_autostart_set(const char *id,bool enabled,bool explicit_action);
int app_pref_default_set(int role,const char *id,bool explicit_action);
#endif
