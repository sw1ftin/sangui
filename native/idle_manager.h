#ifndef SANGUI_IDLE_MANAGER_H
#define SANGUI_IDLE_MANAGER_H
#include <poll.h>
#include <stdbool.h>
void idle_manager_sync(void);
void idle_manager_close(void);
bool idle_manager_active(void);
int idle_manager_poll(struct pollfd*,int*);
void idle_manager_after_poll(const struct pollfd*,int);
int idle_manager_status(void);
#endif
