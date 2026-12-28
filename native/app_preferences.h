#ifndef SANGUI_APP_PREFERENCES_H
#define SANGUI_APP_PREFERENCES_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <glib.h>
#include <gio/gio.h>
/* User entry 0 absent, 1 owned entry, 2 owned hidden override,
 * 3 unrelated active entry, 4 unrelated hidden entry. */
int app_pref_autostart_fact(const char *id,int32_t out[3]);
int app_pref_autostart_set(const char *id,bool enabled,bool explicit_action);
int app_pref_default_set(int role,const char *id,bool explicit_action);
typedef struct {char *id,*label,*detail;bool active,editable,remove_only;GIcon*icon;} AppPrefRow;
GPtrArray *app_pref_startup_list(void);
GPtrArray *app_pref_catalog(int role,const char *query);
char *app_pref_current(int role);
typedef struct {int mode,role,scroll,selected;GPtrArray*rows;char*current[9];char query[257];uint64_t revision;} AppPrefView;
void app_pref_view_reset(AppPrefView*v,bool defaults);
void app_pref_view_clear(AppPrefView*v);
void app_pref_view_prepare(AppPrefView*v,const char*query);
int app_pref_view_count(const AppPrefView*v);
int app_pref_view_flags(const AppPrefView*v,int index);
GIcon*app_pref_view_icon(const AppPrefView*v,int index);
const char *app_pref_view_text(const AppPrefView*v,int index,int field);
int app_pref_view_action(AppPrefView*v,int hit,const char*query);
void app_pref_view_move(AppPrefView*v,int visible,int delta);
#endif
