#ifndef SANGUI_DISPLAY_SNAPSHOT_H
#define SANGUI_DISPLAY_SNAPSHOT_H
#include <stdint.h>
#include <stdbool.h>
#include <wayland-client.h>
#define DISPLAY_HEAD_LIMIT 16
#define DISPLAY_MODE_LIMIT 128
typedef struct {int32_t width,height,mhz;bool preferred;} DisplayMode;
typedef struct {
    char name[128],description[256],make[128],model[128],serial[128];
    /* Nonzero only for a persistent guardian-owned session; never reuse on hotplug. */
    uint64_t token;
    bool enabled,adaptive_known;
    int32_t x,y,scale,transform,current,adaptive;
    int32_t mode_count;
    DisplayMode modes[DISPLAY_MODE_LIMIT];
} DisplayHead;
typedef struct {uint32_t version,serial;int32_t count;DisplayHead heads[DISPLAY_HEAD_LIMIT];} DisplaySnapshot;
/* Fresh one-shot read. No configuration requests, no idle connection. */
int display_snapshot_read(struct wl_display *connection,DisplaySnapshot *out,int timeout_ms);
#endif
