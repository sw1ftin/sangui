#ifndef SANGUI_LIST_SCROLL_H
#define SANGUI_LIST_SCROLL_H
#include <stdint.h>
/* All offsets are logical pixels. Caller owns monotonic timestamps and stops
 * frame callbacks when current reaches target. Direct input uses current;
 * wheel input accumulates target. Reduced/Off use duration zero. */
double sangui_shm_list_scroll_clamp(double offset,int32_t content,int32_t viewport);
double sangui_shm_list_scroll_target(double current,double target,double delta,int32_t content,int32_t viewport,int32_t direct);
double sangui_shm_list_scroll_sample(double from,double target,uint64_t age,int32_t duration,int32_t content,int32_t viewport);
double sangui_shm_list_scroll_reveal(double current,int32_t item_start,int32_t item_end,int32_t content,int32_t viewport);
#endif
