#ifndef SANGUI_CLIP_PANEL_H
#define SANGUI_CLIP_PANEL_H
#include "history.h"
#include "wayland.h"
#include "thumbnail.h"
#include <cairo/cairo.h>
/* role order: background, raised, text, muted, accent, line, selected. */
struct clip_panel;
struct clip_target {int action;uint64_t id;};
struct clip_panel *clip_panel_open(struct clip_history *,struct clip_wayland *,const uint32_t roles[7]);
void clip_panel_close(struct clip_panel *);
void clip_panel_rebind(struct clip_panel *,struct clip_wayland *,const uint32_t roles[7],bool external_entry);
int clip_panel_visible(struct clip_panel *);
void clip_panel_begin(struct clip_panel *,cairo_t *);
void clip_panel_motion(struct clip_panel *,bool hover,unsigned hover_ms,bool order,unsigned order_ms);
void clip_panel_frame(struct clip_panel *,cairo_t *,uint64_t now,bool motion);
bool clip_panel_thumbnail_event(struct clip_panel *);
bool clip_panel_animating(const struct clip_panel *,uint64_t now);
bool clip_panel_pointer(struct clip_panel *,int x,int y,bool inside,bool pressed,uint64_t now,bool motion);
struct clip_target clip_panel_hit(const struct clip_panel *,int x,int y,uint64_t now);
bool clip_target_equal(struct clip_target a,struct clip_target b);
void clip_panel_query(struct clip_panel *,const char *,size_t);
int clip_panel_count(struct clip_panel *);
int clip_panel_selected(struct clip_panel *);
uint64_t clip_panel_selected_id(const struct clip_panel *);
void clip_panel_select(struct clip_panel *,int index);
bool clip_panel_scroll(struct clip_panel *,double axis);
bool clip_panel_scroll_wheel(struct clip_panel *,double axis,uint64_t now,bool motion);
int clip_panel_action(struct clip_panel *,int action,uint64_t now);
int clip_panel_action_target(struct clip_panel *,struct clip_target,uint64_t now);
void clip_panel_clear_query(struct clip_panel *);
uint64_t sangui_clip_preview_sized(int32_t populated,int32_t width,int32_t scale);
void sangui_clip_paint(uint64_t,int32_t);
#endif
