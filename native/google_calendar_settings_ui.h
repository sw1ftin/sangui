#ifndef SANGUI_GOOGLE_CALENDAR_SETTINGS_UI_H
#define SANGUI_GOOGLE_CALENDAR_SETTINGS_UI_H
#include <stdbool.h>
#include <stdint.h>
typedef struct GoogleSettingsUi GoogleSettingsUi;
GoogleSettingsUi *google_settings_ui_new(void);
void google_settings_ui_free(GoogleSettingsUi *);
int google_settings_ui_state(GoogleSettingsUi *,int32_t out[7]);
int google_settings_ui_value(GoogleSettingsUi *,int code);
bool google_settings_ui_enabled(GoogleSettingsUi *,int code);
int google_settings_ui_action(GoogleSettingsUi *,int code,int value);
int google_settings_ui_choose(GoogleSettingsUi *,const char *path);
int google_settings_ui_tick(GoogleSettingsUi *);
bool google_settings_ui_busy(GoogleSettingsUi *);
#endif
