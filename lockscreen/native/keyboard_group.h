#ifndef PULSE_LOCK_KEYBOARD_GROUP_H
#define PULSE_LOCK_KEYBOARD_GROUP_H
#include <stdbool.h>
#include <xkbcommon/xkbcommon.h>
// Only layout/modifier metadata; no password data crosses this interface.
struct lock_keyboard_group {
    xkb_layout_index_t server,local;
    xkb_mod_mask_t depressed,latched,locked;
    bool known,initialized;
};
void lock_group_modifiers(struct lock_keyboard_group*,struct xkb_state*,xkb_mod_mask_t,xkb_mod_mask_t,xkb_mod_mask_t,xkb_layout_index_t,bool,bool);
void lock_group_begin(struct lock_keyboard_group*,struct xkb_state*,bool);
bool lock_group_cycle(struct lock_keyboard_group*,struct xkb_state*);
bool lock_group_ready(const struct lock_keyboard_group*,struct xkb_state*);
// 0 unknown; 1 English; 2 Russian; 10+actual zero-based group for others.
int lock_group_label(const struct lock_keyboard_group*,struct xkb_state*);
xkb_layout_index_t lock_group_effective(const struct lock_keyboard_group*,struct xkb_state*);
#endif
