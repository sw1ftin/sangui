#ifndef SANGUI_EDITOR_H
#define SANGUI_EDITOR_H
#include <cairo/cairo.h>
#include <stdint.h>
cairo_surface_t *editor_load(const char*);
void editor_image(cairo_t*,cairo_surface_t*,int,int,int,int);
void editor_shape(cairo_t*,int,int,int,int,int,int,uint32_t,const char*);
void editor_capture_view(cairo_t*,cairo_surface_t*,int,int,int,int,int,int);
#endif
