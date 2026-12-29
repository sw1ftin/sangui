#ifndef SANGUI_PLUGIN_SETTINGS_H
#define SANGUI_PLUGIN_SETTINGS_H
#include <cairo/cairo.h>
#include <stdbool.h>
#include <stdint.h>
typedef struct PluginSettings PluginSettings;
PluginSettings *plugin_settings_new(bool fixture);
void plugin_settings_free(PluginSettings *);
void plugin_settings_draw(PluginSettings *,cairo_t *,int height);
void plugin_settings_present(PluginSettings *,int height);
void plugin_settings_invalidate(PluginSettings *);
uint64_t plugin_settings_revision(PluginSettings *);
void plugin_settings_pointer(PluginSettings *,int x,int y,bool inside,int pressed,double progress);
bool plugin_settings_animating(PluginSettings *);
bool plugin_settings_scroll_tick(PluginSettings *,int height,uint64_t now,int duration);
bool plugin_settings_scroll_area(PluginSettings *,int x,int y,int height);
bool plugin_settings_scroll(PluginSettings *,int height,double delta,uint64_t now,int duration,bool direct);
bool plugin_settings_move(PluginSettings *,int height,int delta);
int plugin_settings_hit(PluginSettings *,int x,int y,int height);
int plugin_settings_click(PluginSettings *,int target); /* 2: choose manifest */
void plugin_settings_selected(PluginSettings *,const char *manifest);
int plugin_settings_fd(PluginSettings *);
bool plugin_settings_pending(PluginSettings *);
bool plugin_settings_step(PluginSettings *);
bool plugin_settings_take_change(PluginSettings *);
void plugin_panel_click(const char *id,const char *name);
bool plugin_panel_pending(void);
bool plugin_panel_step(void);
void plugin_panel_cancel(void);
#endif
