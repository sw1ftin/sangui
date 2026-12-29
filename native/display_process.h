#ifndef SANGUI_DISPLAY_PROCESS_H
#define SANGUI_DISPLAY_PROCESS_H
#include "display_protocol_backend.h"
#include <sys/types.h>
#define DISPLAY_PROCESS_FD 3
#define DISPLAY_PROCESS_VERSION 1u
typedef struct {uint32_t version,status;uint64_t token;DisplaySnapshot snapshot;} DisplayProcessSnapshot;
typedef struct {uint32_t version,action;uint64_t token,head_token;DisplayEdit edit;} DisplayProcessRequest;
typedef struct {int fd;pid_t pid;uint64_t token,deadline;bool submitted,ready;} DisplayProcess;
void display_process_init(DisplayProcess*);
int display_process_start(DisplayProcess*,DisplaySnapshot*);
int display_process_submit(DisplayProcess*,const DisplaySnapshot*,int head,int mode,int scale,int transform,int x,int y);
int display_process_event(DisplayProcess*);
int display_process_decide(DisplayProcess*,bool keep);
void display_process_close(DisplayProcess*);
bool display_process_pending(DisplayProcess*);
int display_process_child(int fd);
/* Exact same-runtime display socket; used by the bounded child and inert tests. */
int display_process_path(const char*runtime,const char*display,char*out,size_t cap);
struct wl_display*display_process_connect(const char*runtime,const char*display,int64_t deadline);
/* Same handshake in the synthetic tests. Never connects a compositor itself. */
int display_process_serve(int fd,uint64_t token,const DisplayGuardBackend*,int edit_ms,int confirm_ms);
#endif
