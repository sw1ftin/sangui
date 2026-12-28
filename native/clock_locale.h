#ifndef SANGUI_CLOCK_LOCALE_H
#define SANGUI_CLOCK_LOCALE_H
#include <stddef.h>
int clock_locale_read(const char *name,int year,int month,int day,int weekday,int year_day,int token,char *out,size_t cap);
int clock_locale_week_start(const char *name);
void clock_locale_clear(void);
#endif
