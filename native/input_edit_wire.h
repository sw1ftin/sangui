#ifndef SANGUI_INPUT_EDIT_WIRE_H
#define SANGUI_INPUT_EDIT_WIRE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>
/* Private typed adapter: no compositor discovery or general command API. The
 * supplied factory returns only the next private connected endpoint fd;
 * it must not block. Each fd is consumed once and closed by the adapter. */
typedef int (*InputEditNext)(void *context);
typedef struct {InputEditNext next;void *context;} InputEditWire;
typedef struct {pid_t pid;uid_t uid;uint64_t started;} InputEditPeer;
typedef struct {InputEditPeer peer;int id,units;} InputEditSeen;
enum {EDIT_READY=1,EDIT_UNAVAILABLE,EDIT_STALE,EDIT_NO_CHANGE,EDIT_OBSERVED,EDIT_UNKNOWN};
bool input_edit_config_line(int id,int units,char*out,size_t cap);
int input_edit_wire_observe(InputEditWire,int,InputEditSeen*,int);
int input_edit_wire_apply(InputEditWire,const InputEditSeen*,int,int);
#endif
