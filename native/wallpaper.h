#ifndef SANGUI_WALLPAPER_H
#define SANGUI_WALLPAPER_H
#include <cairo/cairo.h>
#include <stdint.h>
void wallpaper_clear(void);
int wallpaper_draw_fit(cairo_t*,const char*,int,int,int,int,int,int);
int wallpaper_draw(cairo_t*,const char*,int,int,int,int,int);
int wallpaper_samples(const char*,uint32_t*,uint64_t);
#endif
