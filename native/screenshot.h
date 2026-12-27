#ifndef SANGUI_SCREENSHOT_H
#define SANGUI_SCREENSHOT_H
#include <stdbool.h>
#include <cairo/cairo.h>
int screenshot_capture(int mode,char**path,bool cursor);
int screenshot_export(cairo_surface_t*,bool copy,const char*directory);
/* 0 saved, 2 invalid/write error, 3 destination exists (never replaced). */
int screenshot_save_as(cairo_surface_t*,const char*path);
int screenshot_run(int mode,bool copy,bool cursor,const char*directory);
int screenshot_spawn(int mode,bool copy);
int screenshot_spawn_frozen(int mode,bool cursor);
#endif
