#ifndef SANGUI_GOOGLE_CALENDAR_SOURCE_PICKER_H
#define SANGUI_GOOGLE_CALENDAR_SOURCE_PICKER_H
#include <glib.h>
#include <stdint.h>
GPtrArray *google_source_options_parse(const uint8_t *,size_t);
const char *google_source_option_id(GPtrArray *,int index);
const char *google_source_option_label(GPtrArray *,int index);
int google_source_option_index(GPtrArray *,const char *id);
#endif
