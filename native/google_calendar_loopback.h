#ifndef SANGUI_GOOGLE_CALENDAR_LOOPBACK_H
#define SANGUI_GOOGLE_CALENDAR_LOOPBACK_H
#include "google_calendar_oauth.h"
typedef struct {int fd;uint16_t port;} GoogleOAuthListener;
#define GOOGLE_OAUTH_LISTENER_INIT {.fd=-1,.port=0}
int google_oauth_listener_open(gboolean explicit_action,GoogleOAuthListener *listener);
void google_oauth_listener_close(GoogleOAuthListener *listener);
int google_oauth_listener_receive(GoogleOAuthListener *listener,GoogleOAuthAttempt *attempt,GCancellable *cancel);
#endif
