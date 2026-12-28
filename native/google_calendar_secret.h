#ifndef SANGUI_GOOGLE_CALENDAR_SECRET_H
#define SANGUI_GOOGLE_CALENDAR_SECRET_H
#include <gio/gio.h>
#include <stdint.h>
#include <stddef.h>

enum {GOOGLE_SECRET_OK=0,GOOGLE_SECRET_UNAVAILABLE,GOOGLE_SECRET_MISSING,GOOGLE_SECRET_LOCKED,GOOGLE_SECRET_AMBIGUOUS,GOOGLE_SECRET_ERROR,GOOGLE_SECRET_CANCELLED};
typedef struct {uint8_t *data;size_t length;} GoogleSecret;
void google_secret_clear_value(GoogleSecret *value);
gboolean google_secret_available(void);
int google_secret_load(const char *connection,gboolean explicit_unlock,GCancellable *cancel,GoogleSecret *value);
int google_secret_store(const char *connection,const uint8_t *data,size_t length,gboolean explicit_action,GCancellable *cancel);
int google_secret_erase(const char *connection,gboolean explicit_action,GCancellable *cancel);
#endif
