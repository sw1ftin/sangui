#ifndef SANGUI_PASTE_TRANSPORT_H
#define SANGUI_PASTE_TRANSPORT_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <poll.h>
#include <wayland-client.h>
enum { PASTE_LIMIT=255, PASTE_TIMEOUT_MS=2000 };
struct paste_transport;
/* Core Wayland selection metadata only. Receive is called solely by explicit
 * paste, not focus/selection notification; independent of clipboard history. */
struct paste_transport *paste_transport_open(struct wl_registry *,struct wl_seat *,uint32_t name,uint32_t version);
void paste_transport_close(struct paste_transport *);
void paste_transport_focus_lost(struct paste_transport *);
void paste_transport_cancel(struct paste_transport *);
bool paste_transport_request(struct paste_transport *,uint64_t now);
bool paste_transport_tick(struct paste_transport *,uint64_t now,bool focused);
size_t paste_transport_poll(const struct paste_transport *,struct pollfd *,int *timeout,uint64_t now);
int paste_transport_take(struct paste_transport *,unsigned char *out,size_t cap);
bool paste_text_valid(const unsigned char *,size_t);
int paste_focused_field(int mode,bool focused,bool menu,int context,bool entry_focus,bool setting_edit,bool editor_active);
#endif
