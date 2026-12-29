#ifndef SANGUI_MEDIA_WIDGET_H
#define SANGUI_MEDIA_WIDGET_H
#include <gio/gio.h>
#include <stdint.h>
struct MediaSnapshot {char title[256],artist[256],art_uri[4096];int status,can_previous,can_toggle,can_next;};
void media_snapshot(GVariant *props,struct MediaSnapshot *out);
void sangui_shm_media_enable(int32_t on);
int32_t sangui_shm_media_active(void);
uint32_t sangui_shm_media_revision(void);
int32_t sangui_shm_media_info(int32_t field,uint8_t *out,uint64_t len);
int32_t sangui_shm_media_status(void);
void sangui_shm_media_action(int32_t action);
#endif
