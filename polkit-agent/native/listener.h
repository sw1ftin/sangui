#ifndef SANGUI_POLKIT_LISTENER_H
#define SANGUI_POLKIT_LISTENER_H
#define POLKIT_AGENT_I_KNOW_API_IS_SUBJECT_TO_CHANGE 1
#include <polkitagent/polkitagent.h>

/* No registration or credential interface exists in this stage. */
PolkitAgentListener *sangui_polkit_listener_new(void);
#ifdef SANGUI_POLKIT_TEST
PolkitAgentListener *sangui_polkit_fixture_listener_new(void);
gboolean sangui_polkit_fixture_pending(PolkitAgentListener *listener);
const char *sangui_polkit_fixture_action(PolkitAgentListener *listener);
const char *sangui_polkit_fixture_message(PolkitAgentListener *listener);
guint64 sangui_polkit_fixture_generation(PolkitAgentListener *listener);
void sangui_polkit_fixture_cancel(PolkitAgentListener *listener,guint64 generation);
void sangui_polkit_fixture_expire(PolkitAgentListener *listener,guint64 now_ms);
void sangui_polkit_fixture_disconnect(PolkitAgentListener *listener);
#endif
#endif
