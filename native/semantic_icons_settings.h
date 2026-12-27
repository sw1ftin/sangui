#ifndef SANGUI_SEMANTIC_ICONS_SETTINGS_H
#define SANGUI_SEMANTIC_ICONS_SETTINGS_H
#include "semantic_icons_live.h"
#include <stdbool.h>
typedef struct {
    int scroll,row,column,pack_focus,visible,drop_role,drop_selected,drop_x,drop_y,drop_h,height;
    bool drop_open;
} SemanticSettingsView;
enum { SEMANTIC_SETTINGS_FAILED=-1, SEMANTIC_SETTINGS_NONE=0, SEMANTIC_SETTINGS_CHANGED=1,
    SEMANTIC_SETTINGS_REDRAW=2, SEMANTIC_SETTINGS_IMPORT_BASE=100 };
/* Page uses existing Settings logical 600px content region. */
void semantic_settings_reset(SemanticSettingsView *);
void semantic_settings_draw(SemanticSettingsView *,cairo_t *,int height,int scale,int pointer_x,int pointer_y,const uint32_t colors[8]);
int semantic_settings_click(SemanticSettingsView *,int x,int y);
int semantic_settings_key(SemanticSettingsView *,int key);
int semantic_settings_scroll(SemanticSettingsView *,int delta);
int semantic_settings_hit(const SemanticSettingsView *,int x,int y);
int semantic_settings_target(const SemanticSettingsView *,int x,int y);
int semantic_settings_escape(SemanticSettingsView *);
#endif
