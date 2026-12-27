#ifndef SANGUI_CLIPBOARD_BRIDGE_H
#define SANGUI_CLIPBOARD_BRIDGE_H
#include "../clipboard/native/panel.h"
struct shell_clipboard {
 struct clip_history history;
 struct clip_wayland *adapter;
 uint32_t global;
 bool attempted,observed_available;
 size_t observed_count;
 uint64_t revision;
};
bool shell_clip_click_valid(bool pressed,bool inside,uint64_t press_revision,uint64_t render_revision,uint64_t current_revision,struct clip_target press,struct clip_target release);
bool shell_clip_sync(struct shell_clipboard *,struct wl_registry *,struct wl_seat *,bool enabled);
bool shell_clip_tick(struct shell_clipboard *,uint64_t now);
void shell_clip_detach(struct shell_clipboard *);
void shell_clip_roles(uint32_t roles[7]);
#endif
