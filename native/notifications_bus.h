#ifndef SANGUI_NOTIFICATIONS_BUS_H
#define SANGUI_NOTIFICATIONS_BUS_H
#include <gio/gio.h>
#include <stdbool.h>
#include <stdint.h>
#define NOTICE_WIRE_ACTIONS 4
/* No image data, file paths or URLs are retained or opened. */
typedef struct {
    char sender[256],app[128],app_key[65],summary[512],body[2048];
    char keys[NOTICE_WIRE_ACTIONS][128],labels[NOTICE_WIRE_ACTIONS][128];
    uint32_t replace;
    int32_t timeout,urgency,action_count;
    bool resident,transient;
} NoticeWire;
bool notice_wire_decode(GVariant *payload,const char *sender,NoticeWire *out);
/* 1 acquired, 0 disabled, -1 unavailable, -2 another daemon owns the name. */
int32_t sangui_shm_notice_enable(int32_t enabled);
int32_t sangui_shm_notice_status(void);
/* One queued event: 1 Notify, 2 CloseNotification, 0 none. */
int32_t sangui_shm_notice_next(void);
int32_t sangui_shm_notice_field(int32_t field,uint8_t *out,uint64_t cap);
uint32_t sangui_shm_notice_replace(void);
int32_t sangui_shm_notice_number(int32_t field);
void sangui_shm_notice_finish(uint32_t id,int32_t accepted);
void sangui_shm_notice_signal(uint32_t id,int32_t reason,const uint8_t *sender,uint64_t sender_len,const uint8_t *key,uint64_t key_len);
int32_t sangui_shm_notice_mutes_read(uint8_t *out,uint64_t cap);
int32_t sangui_shm_notice_mutes_write(const uint8_t *text,uint64_t len);
/* Only a known active, unlocked logind session can reveal notification text. */
int32_t sangui_shm_notice_privacy_start(void);
void sangui_shm_notice_privacy_stop(void);
int32_t sangui_shm_notice_privacy_unlocked(void);
void sangui_notice_local_lock(bool locked);
bool notice_privacy_allowed(bool owner,bool active_known,bool active,bool lock_known,bool locked,bool signal_locked,bool local_lock);
void sangui_shm_notice_dispatch(void);
#endif
