#ifndef SANGUI_MEDIA_ART_H
#define SANGUI_MEDIA_ART_H
#include <cairo/cairo.h>
#include <stdbool.h>
#include <stdint.h>
#include <gio/gio.h>
/* Only local, bounded PNG/JPEG artwork. One cached image and one in-flight decode. */
cairo_surface_t *media_art_load_local(const char *uri);
void media_art_select(const char *uri,uint32_t identity);
bool media_art_pending(void);
uint32_t media_art_revision(void);
bool media_art_draw(cairo_t *cr,int x,int y,int size);
#endif
