#ifndef SANGUI_DISPLAY_SESSION_INTERNAL_H
#define SANGUI_DISPLAY_SESSION_INTERNAL_H
#include "display_snapshot.h"
#include "wlr-output-management-unstable-v1-client-protocol.h"
typedef struct ReadContext ReadContext;
typedef struct HeadRow HeadRow;
typedef struct {HeadRow*owner;struct zwlr_output_mode_v1*proxy;DisplayMode value;bool live,size;} ModeRow;
struct HeadRow {
    ReadContext *owner;
    struct zwlr_output_head_v1 *proxy;
    struct zwlr_output_mode_v1 *current;
    DisplayHead value;
    ModeRow modes[DISPLAY_MODE_LIMIT];
    int used;
    bool live,enabled_seen,position_seen,transform_seen,scale_seen;
};
struct ReadContext {
    struct wl_display *connection;
    struct wl_registry *registry;
    struct wl_callback *sync;
    struct zwlr_output_manager_v1 *manager;
    uint32_t version,serial,global;
    HeadRow heads[DISPLAY_HEAD_LIMIT];
    DisplaySnapshot committed;
    uint64_t next_token;
    int used;
    bool failed,done,dirty,persistent,discovered,sync_complete;
};
int64_t display_session_now(void);
ReadContext *display_session_open(struct wl_display*,int64_t deadline,bool persistent);
int display_session_read(ReadContext*,DisplaySnapshot*,int64_t deadline);
void display_session_close(ReadContext*);
int display_session_pump(ReadContext*,int64_t deadline,bool(*ready)(ReadContext*,void*),void*);
#endif
