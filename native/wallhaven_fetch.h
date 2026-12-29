#pragma once
#include <stddef.h>
#include <stdint.h>
/* URL kinds: 1 = SFW search JSON, 2 = bounded thumbnail, 3 = full image. */
int wallhaven_url_kind(const char *url);
struct wallhaven_fetch;
struct wallhaven_fetch *wallhaven_fetch_new(void);
void wallhaven_fetch_free(struct wallhaven_fetch *fetch);
int wallhaven_fetch_start(struct wallhaven_fetch *fetch,uint64_t serial,const char *url);
int wallhaven_fetch_download(struct wallhaven_fetch *fetch,uint64_t serial,const char *url,const char *root,int width,int height);
void wallhaven_fetch_cancel(struct wallhaven_fetch *fetch);
int wallhaven_fetch_busy(const struct wallhaven_fetch *fetch);
uint64_t wallhaven_fetch_revision(const struct wallhaven_fetch *fetch);
/* Returns owned bytes only for the exact completed request. Caller uses g_free. */
uint8_t *wallhaven_fetch_take(struct wallhaven_fetch *fetch,uint64_t serial,size_t *size);
#ifdef SANGUI_WALLHAVEN_TEST
int wallhaven_fetch_fixture(struct wallhaven_fetch *fetch,uint64_t serial,const char *url,const char *exe);
#endif
#ifdef SANGUI_WALLHAVEN_UI_TEST
int wallhaven_fetch_ui_fixture(struct wallhaven_fetch *fetch,uint64_t serial,const char *url,const char *exe,const char *root,int width,int height);
#endif
