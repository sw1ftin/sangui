#ifndef SANGUI_IDLE_ENGINE_H
#define SANGUI_IDLE_ENGINE_H
#include <stdbool.h>
#include <stdint.h>
struct idle_engine {int idled,fired;bool screen_off,restore_requested;uint64_t lock_deadline,restore_due;uint32_t restore_delay;};
struct idle_gate {bool enabled,ready,active,blocked,confirmed;};
enum {IDLE_LOCK=1,IDLE_DISPLAY_OFF,IDLE_SUSPEND,IDLE_DISPLAY_ON};
typedef int (*idle_dispatch)(void*,int);
void idle_engine_idled(struct idle_engine*,int);
void idle_engine_resumed(struct idle_engine*,uint64_t,idle_dispatch,void*);
void idle_engine_restore_tick(struct idle_engine*,uint64_t,idle_dispatch,void*);
uint64_t idle_engine_restore_due(const struct idle_engine*);
void idle_engine_tick(struct idle_engine*,struct idle_gate,uint64_t,idle_dispatch,void*);
bool idle_engine_pending(const struct idle_engine*);
#endif
