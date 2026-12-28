#ifndef SANGUI_DISPLAY_PROTOCOL_BACKEND_H
#define SANGUI_DISPLAY_PROTOCOL_BACKEND_H
#include "display_guardian.h"
typedef struct DisplayProtocolBackend DisplayProtocolBackend;
/* Test-only adapter checkpoint. The caller owns the dedicated connection.
 * All deadlines are absolute CLOCK_MONOTONIC milliseconds. */
DisplayProtocolBackend *display_protocol_backend_open(struct wl_display*,int64_t deadline);
void display_protocol_backend_close(DisplayProtocolBackend*);
DisplayGuardBackend display_protocol_backend_api(DisplayProtocolBackend*);
#endif
