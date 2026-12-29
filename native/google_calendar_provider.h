#ifndef SANGUI_GOOGLE_CALENDAR_PROVIDER_H
#define SANGUI_GOOGLE_CALENDAR_PROVIDER_H
#include "google_calendar_oauth.h"
#include "google_calendar_json.h"
enum {GOOGLE_PROVIDER_OK=0,GOOGLE_PROVIDER_DISABLED,GOOGLE_PROVIDER_UNAVAILABLE,GOOGLE_PROVIDER_CANCELLED,GOOGLE_PROVIDER_KEYRING,GOOGLE_PROVIDER_REAUTHORIZE,GOOGLE_PROVIDER_RETRY,GOOGLE_PROVIDER_ERROR,GOOGLE_PROVIDER_CURSOR_EXPIRED,GOOGLE_PROVIDER_NEEDS_TOKEN};
typedef struct {char connection[33];GoogleOAuthToken token;gint64 expires_at;} GoogleProviderSession;
typedef struct {int status;uint32_t retry_after;} GoogleProviderResult;
int google_provider_connection_id(char id[33]);
void google_provider_session_clear(GoogleProviderSession *session);
int google_provider_connect(gboolean explicit_action,const GoogleOAuthClient *client,const char *connection,int scopes,GCancellable *cancel,GoogleProviderSession *session,GoogleProviderResult *result);
int google_provider_refresh(gboolean enabled,const char *connection,int scopes,gboolean explicit_unlock,GCancellable *cancel,GoogleProviderSession *session,GoogleProviderResult *result);
int google_provider_read(gboolean enabled,gboolean approved_demand,const GoogleProviderSession *session,int operation,const char *source,const char *page,const char *cursor,const char *min,const char *max,GCancellable *cancel,GooglePage *rows,GoogleSourcePage *sources,GoogleProviderResult *result);
#endif
