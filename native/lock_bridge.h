#ifndef SANGUI_LOCK_BRIDGE_H
#define SANGUI_LOCK_BRIDGE_H
#include <stdbool.h>
int sangui_lock_cli(bool check);
int sangui_lock_check(void);
int sangui_lock_launch(void);
int sangui_lock_launch_observed(void);
bool sangui_lock_confirmed(void);
int sangui_lock_observer_fd(void);
#endif
