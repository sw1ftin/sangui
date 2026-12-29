#ifndef PULSE_LOCK_PROFILE_H
#define PULSE_LOCK_PROFILE_H
#include <stdbool.h>
// Presentation-only profile. This module has no account/authentication APIs.
void pulse_lock_profile_open(void);
void pulse_lock_profile_close(void);
bool pulse_lock_profile_animated(void);
bool pulse_lock_profile_frame(unsigned frame);
#endif
