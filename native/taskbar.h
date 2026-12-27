#ifndef SANGUI_TASKBAR_H
#define SANGUI_TASKBAR_H
#include <gio/gio.h>
#include <stdint.h>
#include <cairo/cairo.h>
#define TASKBAR_LIMIT 128
#define TASKBAR_KEY 264
/* Indices and members follow ipc_view_output(); key/token identity and pin order are canonical. */
void taskbar_invalidate(void);
void taskbar_clear(void);
void taskbar_preview_separate(void);
int taskbar_count(void);
const char *taskbar_key(int i);
const char *taskbar_id(int i);
const char *taskbar_name(int i);
const char *taskbar_title(int i);
const char *taskbar_address(int i,int member);
const char *taskbar_member_title(int i,int member);
int taskbar_windows(int i);
int taskbar_active(int i);
int taskbar_attention(int i);
int taskbar_pinned(int i);
int taskbar_find(const char *key);
uint64_t taskbar_token(int i);
int taskbar_move(const char *source,const char *target);
int taskbar_launch(const char *id);
int taskbar_activate(const char *key);
int taskbar_draw_icon(cairo_t *cr,int i,int x,int y,int size);
#endif
