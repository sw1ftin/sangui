#ifndef SANGUI_WALLPAPER_THUMBS_H
#define SANGUI_WALLPAPER_THUMBS_H
#include "wallpaper_gallery.h"
#include <cairo/cairo.h>
struct wallpaper_thumb_cache;
struct wallpaper_thumb_key {uint64_t id,stamp;int32_t width,height;};
struct wallpaper_thumb_cache *wallpaper_thumb_cache_new(uint64_t generation);
void wallpaper_thumb_cache_free(struct wallpaper_thumb_cache *);
void wallpaper_thumb_generation(struct wallpaper_thumb_cache *,uint64_t generation);
int wallpaper_thumb_request(struct wallpaper_thumb_cache *,const struct wallpaper_catalog *,uint64_t generation,struct wallpaper_thumb_key);
/* -1 failed, 0 missing, 1 cached pixels, 2 pending. */
int wallpaper_thumb_state(struct wallpaper_thumb_cache *,struct wallpaper_thumb_key);
int wallpaper_thumb_draw(struct wallpaper_thumb_cache *,struct wallpaper_thumb_key,cairo_t*,int x,int y,int w,int h);
size_t wallpaper_thumb_active(const struct wallpaper_thumb_cache *);
size_t wallpaper_thumb_entries(const struct wallpaper_thumb_cache *);
size_t wallpaper_thumb_bytes(const struct wallpaper_thumb_cache *);
uint64_t wallpaper_thumb_revision(const struct wallpaper_thumb_cache *);
#endif
