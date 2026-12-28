#ifndef SANGUI_AUDIO_MIXER_H
#define SANGUI_AUDIO_MIXER_H
#include <stdint.h>
void sangui_shm_mixer_enable(int enabled);
void sangui_shm_mixer_refresh(void);
uint32_t sangui_shm_mixer_revision(void);
int sangui_shm_mixer_status(void);
int sangui_shm_mixer_count(int kind);
/* Rows: index, volume percent, muted, selected default; negative unavailable. */
int sangui_shm_mixer_row(int kind,int index,int32_t*out,uint64_t len);
int sangui_shm_mixer_icon(int kind,int index,uint8_t*out,uint64_t len);
int sangui_shm_mixer_label(int kind,int index,uint8_t*out,uint64_t len);
/* Actions: 0 volume, 1 mute, 2 default device. Exact snapshot revision required. */
int sangui_shm_mixer_action(int kind,int index,int action,int value,uint32_t revision);
#endif
