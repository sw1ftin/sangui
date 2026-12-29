#ifndef SANGUI_TEST_INPUT_EDIT_WIRE_H
#define SANGUI_TEST_INPUT_EDIT_WIRE_H
#include <stdbool.h>
#include <stdint.h>
#include <sys/types.h>
/* Test-only adapter: no compositor discovery, FFI, or production link. The
 * supplied factory may return only the next private connected fixture fd;
 * it must not block. Each fd is consumed once and closed by the adapter. */
typedef int (*InputEditNext)(void *context);
typedef struct {InputEditNext next;void *context;} InputEditWire;
typedef struct {pid_t pid;uid_t uid;uint64_t started;} InputEditPeer;
typedef struct {InputEditPeer peer;int id,units;} InputEditSeen;
enum {EDIT_READY=1,EDIT_UNAVAILABLE,EDIT_STALE,EDIT_NO_CHANGE,EDIT_OBSERVED,EDIT_UNKNOWN};
int input_edit_wire_observe(InputEditWire,int,InputEditSeen*,int);
int input_edit_wire_apply(InputEditWire,const InputEditSeen*,int,int);
#endif
