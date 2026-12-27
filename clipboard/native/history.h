#ifndef SANGUI_CLIP_HISTORY_H
#define SANGUI_CLIP_HISTORY_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
enum {CLIP_MAX_ENTRIES=24,CLIP_MAX_ITEM=2*1024*1024,CLIP_MAX_BYTES=8*1024*1024,CLIP_TTL=30*60*1000};
enum clip_kind {CLIP_TEXT=1,CLIP_PNG=2};
struct clip_item {uint64_t id,stamp; enum clip_kind kind; bool pinned; size_t size; unsigned char *data;};
struct clip_history {bool enabled; size_t count,bytes; uint64_t serial,revision; struct clip_item items[CLIP_MAX_ENTRIES];};
const char *clip_mime(const char *const *mimes,size_t count);
void clip_wipe(void *p,size_t n);
bool clip_text_valid(const unsigned char *data,size_t size);
void clip_enable(struct clip_history *h,bool enabled);
void clip_clear(struct clip_history *h);
void clip_expire(struct clip_history *h,uint64_t now);
bool clip_add(struct clip_history *h,enum clip_kind kind,const void *data,size_t size,uint64_t now);
bool clip_pin(struct clip_history *h,uint64_t id,uint64_t now);
bool clip_delete(struct clip_history *h,uint64_t id);
const struct clip_item *clip_get(const struct clip_history *h,uint64_t id);
#endif
