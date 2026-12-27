#ifndef SANGUI_AGENT_HUB_H
#define SANGUI_AGENT_HUB_H
#include <stdint.h>
uint64_t sangui_shm_acp_open(const uint8_t*,uint64_t,const uint8_t*,uint64_t);
void sangui_shm_acp_close(uint64_t);
int32_t sangui_shm_acp_send(uint64_t,const uint8_t*,uint64_t);
int32_t sangui_shm_acp_next(uint64_t);
int32_t sangui_shm_acp_get(uint64_t,const uint8_t*,uint64_t,uint8_t*,uint64_t);
#endif
