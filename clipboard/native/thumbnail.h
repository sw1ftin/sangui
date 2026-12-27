#ifndef SANGUI_CLIP_THUMBNAIL_H
#define SANGUI_CLIP_THUMBNAIL_H
#include <cairo/cairo.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
enum { CLIP_THUMB_SIDE=80, CLIP_THUMB_CACHE=7 };
/* One process-wide job; only the popup's already-captured PNG is copied.
 * Async results wake the existing event loop. Closing/filtering never joins a
 * running decoder; cancellation is checked during stream reads. */
int clip_thumb_request(uint64_t owner,uint64_t id,const unsigned char *,size_t);
int clip_thumb_fd(void);
uint64_t clip_thumb_pending(uint64_t owner);
void clip_thumb_cancel(uint64_t owner);
bool clip_thumb_reap_cancelled(void);
bool clip_thumb_take(uint64_t owner,uint64_t *id,cairo_surface_t **surface);
void clip_thumb_shutdown(void);
void clip_thumb_wipe_surface(cairo_surface_t *);
cairo_surface_t *clip_thumb_fixture(const unsigned char *,size_t);
#endif
