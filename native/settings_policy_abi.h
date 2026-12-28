#ifndef SANGUI_SETTINGS_POLICY_ABI_H
#define SANGUI_SETTINGS_POLICY_ABI_H
#include <stdint.h>
/* Pure presentation metadata and stepping implemented in src/settings/settings_policy.blood. */
int32_t sangui_shm_settings_policy_options(int32_t code);
int32_t sangui_shm_settings_policy_label(int32_t code,int32_t option,uint8_t*out,uint64_t len);
int32_t sangui_shm_settings_policy_unit(int32_t code);
int32_t sangui_shm_settings_policy_step(int32_t code,int32_t value,int32_t direction);
int32_t sangui_shm_settings_clock_seconds(int32_t mode,int32_t stored);
#endif
