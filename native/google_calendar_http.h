#ifndef SANGUI_GOOGLE_CALENDAR_HTTP_H
#define SANGUI_GOOGLE_CALENDAR_HTTP_H
#include <gio/gio.h>
#include <stdint.h>
#include <stddef.h>
#include "google_calendar_mutation.h"

enum { GOOGLE_HTTP_CALENDAR_LIST=1,GOOGLE_HTTP_EVENTS=2,GOOGLE_HTTP_TASK_LIST=3,GOOGLE_HTTP_TASKS=4,
       GOOGLE_HTTP_TOKEN=5,GOOGLE_HTTP_REVOKE=6 };
typedef struct {GByteArray *body;long status;uint32_t retry_after;} GoogleHttpResponse;
void google_http_response_clear(GoogleHttpResponse *response);
gboolean google_http_available(void);
int google_http_get(int operation,const char *source,const char *page,const char *cursor,
    const char *min,const char *max,const char *bearer,GCancellable *cancel,GoogleHttpResponse *response);
int google_http_mutation(const GoogleMutation *mutation,const char *bearer,GCancellable *cancel,GoogleHttpResponse *response);
int google_http_oauth(int operation,const uint8_t *form,size_t length,GCancellable *cancel,GoogleHttpResponse *response);
#endif
