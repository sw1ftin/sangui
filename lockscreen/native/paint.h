#ifndef PULSE_LOCK_PAINT_H
#define PULSE_LOCK_PAINT_H
#include <cairo/cairo.h>
#include <stdint.h>
typedef struct {int x,y,w,h;} LockRect;
typedef struct {cairo_surface_t *image; cairo_t *cr; int w,h,s;LockRect previous,foreground;uint64_t generation;int photo;} Canvas;
uint64_t pulse_lock_preview(int,int,int);
uint64_t pulse_lock_mapped_canvas(int,int,int,unsigned char*,int);
void pulse_lock_close(uint64_t);
#endif
