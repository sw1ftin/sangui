#ifndef SANGUI_GOOGLE_CALENDAR_OAUTH_H
#define SANGUI_GOOGLE_CALENDAR_OAUTH_H
#include "google_calendar_secret.h"
#define GOOGLE_OAUTH_CALENDAR_READ 1
#define GOOGLE_OAUTH_TASKS_READ 2
#define GOOGLE_OAUTH_CALENDAR_WRITE 4
#define GOOGLE_OAUTH_TASKS_WRITE 8
typedef struct {char id[257],secret[513];} GoogleOAuthClient;
typedef struct {char state[44],verifier[44],code[4097];uint16_t port;int scopes;gboolean consumed;} GoogleOAuthAttempt;
typedef struct {char access[4097],refresh[4097];int scopes;uint32_t expires;} GoogleOAuthToken;
void google_oauth_client_clear(GoogleOAuthClient *client);
void google_oauth_attempt_clear(GoogleOAuthAttempt *attempt);
void google_oauth_token_clear(GoogleOAuthToken *token);
int google_oauth_client_parse(const uint8_t *body,size_t length,GoogleOAuthClient *client);
char *google_oauth_challenge(const char *verifier);
int google_oauth_attempt_create(uint16_t port,int scopes,GoogleOAuthAttempt *attempt);
char *google_oauth_auth_url(const GoogleOAuthClient *client,const GoogleOAuthAttempt *attempt);
int google_oauth_callback(GoogleOAuthAttempt *attempt,const char *target);
int google_oauth_code_form(const GoogleOAuthClient *client,const GoogleOAuthAttempt *attempt,GoogleSecret *form);
int google_oauth_refresh_form(const GoogleOAuthClient *client,const char *refresh,GoogleSecret *form);
int google_oauth_token_parse(const uint8_t *body,size_t length,int requested,int previous,gboolean initial,GoogleOAuthToken *token);
#endif
