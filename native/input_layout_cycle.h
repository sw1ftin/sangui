#ifndef SANGUI_INPUT_LAYOUT_CYCLE_H
#define SANGUI_INPUT_LAYOUT_CYCLE_H
#include "input_snapshot.h"
typedef struct {char name[192],active[192];int index,count;} InputCycleTarget;
typedef struct {void*context;int(*read)(void*,InputSnapshot*);int(*next)(void*,const char*);} InputCycleBackend;
int input_cycle_target(const InputSnapshot*,InputCycleTarget*);
/* Explicit caller only. Returns 1 after ACK+matching observed next index;
 * 0 for an unresolved attempt; -1 if no command was sent. Observation, when
 * available, is real compositor state and never predicted state. */
int input_cycle_session(const char*expected_device,InputCycleTarget*observed,const InputCycleBackend*);
int input_layout_cycle(const char*expected_device,InputCycleTarget*observed);
#endif
