#pragma once
#include <stdint.h>
int32_t sangui_shm_weather_fetch_available(void);
int32_t sangui_shm_weather_fetch_start(uint64_t token,const uint8_t*url,uint64_t len);
void sangui_shm_weather_fetch_cancel(void);
int32_t sangui_shm_weather_fetch_busy(void);
uint64_t sangui_shm_weather_fetch_revision(void);
uint64_t sangui_shm_weather_fetch_token(void);
int32_t sangui_shm_weather_fetch_read(uint64_t token,uint8_t*out,uint64_t len);
#ifdef SANGUI_WEATHER_TEST
int32_t sangui_shm_weather_fetch_fixture(uint64_t token,const uint8_t*url,uint64_t len,const char*exe);
#endif
