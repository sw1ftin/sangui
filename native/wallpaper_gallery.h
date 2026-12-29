#ifndef SANGUI_WALLPAPER_GALLERY_H
#define SANGUI_WALLPAPER_GALLERY_H
#include <stddef.h>
#include <stdint.h>
#include <gio/gio.h>
struct wallpaper_catalog;
struct wallpaper_item_meta {
    uint64_t id,stamp,size;
    int32_t kind;
    char *name,*path;
};
int wallpaper_catalog_scan(const char *explicit_root,struct wallpaper_catalog **out);
void wallpaper_catalog_scan_async(const char *explicit_root,GCancellable *,GAsyncReadyCallback,gpointer);
struct wallpaper_catalog *wallpaper_catalog_scan_finish(GAsyncResult *);
void wallpaper_catalog_free(struct wallpaper_catalog *);
size_t wallpaper_catalog_count(const struct wallpaper_catalog *);
int wallpaper_catalog_truncated(const struct wallpaper_catalog *);
const struct wallpaper_item_meta *wallpaper_catalog_item(const struct wallpaper_catalog *,size_t);
uint64_t wallpaper_catalog_fd_stamp(int fd);
int wallpaper_catalog_open(const struct wallpaper_catalog *,uint64_t id,uint64_t stamp);
#endif
