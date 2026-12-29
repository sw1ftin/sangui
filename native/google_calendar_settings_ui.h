#ifndef SANGUI_GOOGLE_CALENDAR_SETTINGS_UI_H
#define SANGUI_GOOGLE_CALENDAR_SETTINGS_UI_H
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
typedef struct GoogleSettingsUi GoogleSettingsUi;
GoogleSettingsUi *google_settings_ui_new(void);
void google_settings_ui_free(GoogleSettingsUi *);
int google_settings_ui_state(GoogleSettingsUi *,int32_t out[7]);
int google_settings_ui_value(GoogleSettingsUi *,int code);
bool google_settings_ui_enabled(GoogleSettingsUi *,int code);
int google_settings_ui_action(GoogleSettingsUi *,int code,int value);
uint64_t google_settings_ui_revision(GoogleSettingsUi *);
int google_settings_ui_action_current(GoogleSettingsUi *,int code,int value,uint64_t revision);
int google_settings_ui_choose(GoogleSettingsUi *,const char *path);
int google_settings_ui_tick(GoogleSettingsUi *);
bool google_settings_ui_busy(GoogleSettingsUi *);
uint64_t google_settings_ui_demand(GoogleSettingsUi *);
int google_settings_ui_catalog_commit(GoogleSettingsUi *,uint64_t,int,const uint8_t *,size_t);
void google_settings_ui_catalog_finish(GoogleSettingsUi *,uint64_t,int);
int google_settings_ui_options(int code);
const char *google_settings_ui_label(int code,int index);
bool google_settings_ui_option_enabled(int code,int index);
#endif
