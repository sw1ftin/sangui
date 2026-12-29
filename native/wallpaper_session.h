#ifndef SANGUI_WALLPAPER_SESSION_H
#define SANGUI_WALLPAPER_SESSION_H
#include "wallpaper_thumbs.h"
struct wallpaper_session;
struct wallpaper_session *wallpaper_session_new(void);
void wallpaper_session_free(struct wallpaper_session *);
/* One active folder scan, latest explicit folder replaces pending demand. */
int wallpaper_session_scan(struct wallpaper_session *,const char *root);
int wallpaper_session_busy(const struct wallpaper_session *);
int wallpaper_session_status(const struct wallpaper_session *); /* -1 failure,0 empty,1 ready,2 scanning */
uint64_t wallpaper_session_revision(const struct wallpaper_session *);
const char *wallpaper_session_root(const struct wallpaper_session *);
const struct wallpaper_catalog *wallpaper_session_catalog(const struct wallpaper_session *);
struct wallpaper_thumb_cache *wallpaper_session_thumbs(const struct wallpaper_session *);
uint64_t wallpaper_session_generation(const struct wallpaper_session *);
#endif
