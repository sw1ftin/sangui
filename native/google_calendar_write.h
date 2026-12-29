#ifndef SANGUI_GOOGLE_CALENDAR_WRITE_H
#define SANGUI_GOOGLE_CALENDAR_WRITE_H
#include "google_calendar_provider.h"
#include "google_calendar_mutation.h"
enum {GOOGLE_PROVIDER_WRITE_CONFLICT=10,GOOGLE_PROVIDER_WRITE_UNCERTAIN=11};
int google_provider_write(const char *connection,const GoogleProviderSession *,const GoogleMutation *,GCancellable *,GoogleProviderResult *);
#endif
