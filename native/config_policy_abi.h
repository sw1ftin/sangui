#ifndef SANGUI_CONFIG_POLICY_ABI_H
#define SANGUI_CONFIG_POLICY_ABI_H
#include <stdint.h>
int32_t sangui_shm_cfg_name_allowed(const uint8_t*,uint64_t,int32_t);
uint32_t sangui_shm_cfg_hex_color(const uint8_t*,uint64_t,uint32_t);
uint32_t sangui_shm_cfg_mix_color(uint32_t,uint32_t,uint32_t);
uint32_t sangui_shm_cfg_on_accent(uint32_t);
uint32_t sangui_shm_cfg_builtin_color(int32_t,int32_t);
int32_t sangui_shm_cfg_motion_options(int32_t);
int32_t sangui_shm_cfg_motion_style(int32_t,int32_t);
int32_t sangui_shm_cfg_motion_default(int32_t);
int32_t sangui_shm_cfg_motion_duration(int32_t);
int32_t sangui_shm_cfg_motion_read_duration(int32_t,int32_t);
int32_t sangui_shm_cfg_avatar_frame(uint64_t,int32_t);
int32_t sangui_shm_cfg_avatar_delay(uint64_t);
int32_t sangui_shm_cfg_image_allowed(const uint8_t*,uint64_t,int32_t);
int32_t sangui_shm_cfg_widget_decode(const uint8_t*,uint64_t,int32_t*,uint64_t,int32_t*,uint64_t,uint8_t*,uint64_t);
int32_t sangui_shm_cfg_widget_encode(const int32_t*,uint64_t,const int32_t*,uint64_t,const uint8_t*,uint64_t,uint8_t*,uint64_t);
int32_t sangui_shm_cfg_workspace_action(const uint8_t*,uint64_t,const uint8_t*,uint64_t,const uint8_t*,uint64_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint8_t*,uint64_t,uint8_t*,uint64_t,uint8_t*,uint64_t,int32_t*,uint64_t);
int32_t sangui_shm_cfg_workspace_meta(const uint8_t*,uint64_t,int32_t,int32_t*,uint64_t);
int32_t sangui_shm_cfg_widget_valid(const int32_t*,uint64_t,const uint8_t*,uint64_t);
int32_t sangui_shm_cfg_widget_apply(int32_t,int32_t,int32_t,int32_t,const uint8_t*,uint64_t,int32_t,int32_t*,uint64_t,int32_t*,uint64_t,uint8_t*,uint64_t);
enum cfg_list_op {CFG_LIST_TOGGLE,CFG_LIST_PIN_ORDER,CFG_LIST_TRAY,CFG_LIST_FORCED,CFG_LIST_FILTER,CFG_LIST_REMOVE,CFG_LIST_APPEND,CFG_LIST_STRICT};
int32_t sangui_shm_cfg_list_plan(int32_t,const int32_t*,uint64_t,const int32_t*,uint64_t,int32_t,int32_t,int32_t*,uint64_t);
int32_t sangui_shm_cfg_alias_step(int32_t,const uint8_t*,uint64_t,int32_t,int32_t,int32_t*,uint64_t);
int32_t sangui_shm_cfg_places_legacy(const uint8_t*,uint64_t);
int32_t sangui_shm_cfg_text_kind(const uint8_t*,uint64_t,int32_t);
int32_t sangui_shm_cfg_list_stream(int32_t,int32_t,int32_t,int32_t,int32_t*,uint64_t);
int32_t sangui_shm_cfg_lock_numeric(int32_t,int32_t,int32_t);
int32_t sangui_shm_cfg_lock_write(int32_t,int32_t);
int32_t sangui_shm_cfg_lock_cycle(int32_t,int32_t);
int32_t sangui_shm_cfg_lock_text(int32_t,const uint8_t*,uint64_t);
int32_t sangui_shm_cfg_effect_text(const uint8_t*,uint64_t);
int32_t sangui_shm_cfg_effect_choice(int32_t,int32_t);
int32_t sangui_shm_cfg_effect_preset_for_choice(int32_t);
int32_t sangui_shm_cfg_opacity_group(int32_t);
int32_t sangui_shm_cfg_opacity_read(int32_t,int32_t,int32_t,int32_t);
int32_t sangui_shm_cfg_runner_position(const uint8_t*,uint64_t,int32_t);
int32_t sangui_shm_cfg_idle_read(int32_t,int32_t,int32_t);
int32_t sangui_shm_cfg_idle_write(int32_t,int32_t);
#endif
