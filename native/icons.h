#ifndef SANGUI_ICONS_H
#define SANGUI_ICONS_H
#include <gio/gio.h>
#include <cairo/cairo.h>
int icon_draw(cairo_t*cr,GIcon*icon,int x,int y,int size);
int icon_class(cairo_t*cr,const char*class_name,int x,int y,int size);
int image_background(cairo_t*cr,const char*path,int width,int height);
void icons_clear(void);
void icons_invalidate_file(const char*path);
GIcon *icon_override(const char *id);
void background_clear(void);
int profile_avatar_draw(cairo_t*cr,int x,int y,int size);
int profile_avatar_draw_frame(cairo_t*cr,int x,int y,int size,unsigned frame);
void profile_avatar_clear(void);
#endif
