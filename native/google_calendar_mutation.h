#ifndef SANGUI_GOOGLE_CALENDAR_MUTATION_H
#define SANGUI_GOOGLE_CALENDAR_MUTATION_H
#include <glib.h>
#include <stdint.h>
enum { GOOGLE_MUTATION_CREATE=1,GOOGLE_MUTATION_PATCH,GOOGLE_MUTATION_DELETE };
typedef struct {
 int provider,operation,scopes,kind,fields;gboolean enabled,confirmed,writable,completed;
 char source[513],id[513],revision[513],title[257],start[65],end[65],creation_id[33];
} GoogleMutation;
typedef struct {char *url,*body,*etag;int operation;} GoogleMutationRequest;
int google_mutation_request(const GoogleMutation *,GoogleMutationRequest *);
void google_mutation_request_clear(GoogleMutationRequest *);
/* No automatic retry of a write after uncertain transport or response. */
int google_mutation_status(int operation,int transport,long http);
#endif
