#ifndef SANGUI_DISPLAY_GUARDIAN_H
#define SANGUI_DISPLAY_GUARDIAN_H
#include "display_snapshot.h"
typedef struct {char connector[128];int32_t width,height,mhz,x,y,scale,transform;} DisplayEdit;
typedef struct {
 void *context;
 /* All operations must return by their monotonic deadline. The production
  * adapter must use exact live object identity and the latest serial. */
 int (*read)(void*,DisplaySnapshot*,int64_t);
 int (*test)(void*,const DisplaySnapshot*,int64_t);
 int (*apply)(void*,const DisplaySnapshot*,int64_t);
} DisplayGuardBackend;
#define DISPLAY_GUARD_WIRE_VERSION 1u
typedef struct {uint64_t token;int64_t deadline_ms;uint32_t version;int32_t status;} DisplayGuardEvent;
typedef struct {uint64_t token;uint32_t version;int32_t action;} DisplayGuardCommand;
enum {DISPLAY_GUARD_READY='A',DISPLAY_GUARD_KEEP='K',DISPLAY_GUARD_REVERT='R',DISPLAY_GUARD_RESTORED='S',DISPLAY_GUARD_UNKNOWN='U',DISPLAY_GUARD_REJECTED='X',DISPLAY_GUARD_UNCHANGED='N'};
bool display_guard_can_edit(const DisplaySnapshot*);
int display_guard_plan(const DisplaySnapshot*,const DisplayEdit*,DisplaySnapshot*);
bool display_guard_topology_same(const DisplaySnapshot*,const DisplaySnapshot*);
bool display_guard_same(const DisplaySnapshot*,const DisplaySnapshot*);
/* Run inside an independent owner process, never the UI event loop. Input
 * channel is private SOCK_SEQPACKET; only matching-generation K/R after READY is accepted. No live adapter yet. */
int display_guardian_run(int channel,const DisplaySnapshot*,const DisplayEdit*,const DisplayGuardBackend*,uint64_t token,int timeout_ms);
#endif
