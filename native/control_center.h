#ifndef SANGUI_CC_H
#define SANGUI_CC_H
#include <stdint.h>
enum { CC_BATTERY=0, CC_CHARGING, CC_PROFILE, CC_PROFILES, CC_CAFFEINE, CC_AUDIO, CC_MUTE, CC_BRIGHTNESS, CC_WIFI, CC_BLUETOOTH, CC_NIGHT, CC_PRIVACY, CC_FIELDS };
enum { CC_POWER_MASK=1, CC_AUDIO_MASK=2, CC_BRIGHTNESS_MASK=4, CC_WIFI_MASK=8, CC_BT_MASK=16, CC_CAFFEINE_MASK=32 };
/* Negative fields are unavailable. Masks reflect visible demand, not saved settings. */
void sangui_shm_cc_enable(int mask);
int sangui_shm_cc_active(void);
/* Positive reported UPower estimate in seconds or -1; network primary 1 Ethernet, 2 Wi-Fi, 0 other/none, -1 unavailable. */
int64_t sangui_shm_cc_battery_time(void);
int sangui_shm_cc_network_type(void);
uint32_t sangui_shm_cc_revision(void);
void sangui_shm_cc_snapshot(int *out, uint64_t len);
void sangui_shm_cc_refresh(int mask);
int sangui_shm_cc_action(int field,int value);
#endif
