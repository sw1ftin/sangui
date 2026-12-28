#ifndef SANGUI_BRIGHTNESS_TRANSPORT_H
#define SANGUI_BRIGHTNESS_TRANSPORT_H
#include <stdint.h>
void sangui_shm_brightness_enable(int32_t);
void sangui_shm_brightness_refresh(void);
uint32_t sangui_shm_brightness_revision(void);
int32_t sangui_shm_brightness_status(void);
int32_t sangui_shm_brightness_error(void);
enum { BRIGHT_ERROR_NONE=0, BRIGHT_ERROR_NO_BRIGHTNESSCTL, BRIGHT_ERROR_NO_DDCUTIL, BRIGHT_ERROR_ACCESS, BRIGHT_ERROR_TIMEOUT, BRIGHT_ERROR_UNAVAILABLE, BRIGHT_ERROR_CHANGED };
int32_t sangui_shm_brightness_count(void);
int32_t sangui_shm_brightness_row(int32_t,int32_t*,uint64_t);
int32_t sangui_shm_brightness_label(int32_t,uint8_t*,uint64_t);
int32_t sangui_shm_brightness_reply(int32_t,uint8_t*,uint64_t);
int32_t sangui_shm_brightness_action(int32_t,int32_t,int32_t,uint32_t);
#ifdef SANGUI_BRIGHTNESS_TEST
void sangui_brightness_test_roots(const char*,const char*);
#endif
#endif
