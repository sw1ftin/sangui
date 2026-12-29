#ifndef SANGUI_GOOGLE_CALENDAR_JSON_H
#define SANGUI_GOOGLE_CALENDAR_JSON_H
#include <glib.h>
#include <stdint.h>
#include <stddef.h>

typedef struct {
 char *id,*revision,*title,*series,*parent;
 int64_t updated,start,end,original_start;
 int32_t kind,original_kind;
 gboolean completed,deleted,editable;
} GoogleRecord;
typedef struct {GPtrArray *rows;char *next,*cursor;} GooglePage;
void google_page_clear(GooglePage *page);
int google_page_parse(const uint8_t *body,size_t length,int provider,GooglePage *page);
char *google_calendar_events_url(const char *id,const char *sync,const char *page,const char *min,const char *max);
char *google_tasks_url(const char *id,const char *page,const char *updated);
typedef struct {char *id,*label;gboolean readable,writable,primary;} GoogleSource;
typedef struct {GPtrArray *rows;char *next;} GoogleSourcePage;
void google_sources_clear(GoogleSourcePage *page);
int google_sources_parse(const uint8_t *body,size_t length,int provider,GoogleSourcePage *page);
char *google_sources_url(int provider,const char *page);
#endif
