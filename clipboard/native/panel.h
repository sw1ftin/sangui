#ifndef SANGUI_CLIP_PANEL_H
#define SANGUI_CLIP_PANEL_H
#include "history.h"
#include "wayland.h"
#include <cairo/cairo.h>
/* role order: background, raised, text, muted, accent, line, selected. */
struct clip_panel;
struct clip_panel *clip_panel_open(struct clip_history *,struct clip_wayland *,const uint32_t roles[7]);
void clip_panel_close(struct clip_panel *);
void clip_panel_rebind(struct clip_panel *,struct clip_wayland *,const uint32_t roles[7],bool external_entry);
int clip_panel_visible(struct clip_panel *);
void clip_panel_begin(struct clip_panel *,cairo_t *);
void clip_panel_query(struct clip_panel *,const char *,size_t);
int clip_panel_count(struct clip_panel *);
int clip_panel_selected(struct clip_panel *);
void clip_panel_select(struct clip_panel *,int index);
int clip_panel_action(struct clip_panel *,int action,uint64_t now);
void clip_panel_clear_query(struct clip_panel *);
#endif
