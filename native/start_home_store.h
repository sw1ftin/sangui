#ifndef SANGUI_START_HOME_STORE_H
#define SANGUI_START_HOME_STORE_H
#include <glib.h>
char *start_home_read(int history);
int start_home_write(int history,const char *text,gsize length);
int start_home_clear(void);
#endif
