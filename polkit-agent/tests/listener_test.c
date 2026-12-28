#include "../native/listener.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
struct result {unsigned callbacks;GError *error;};
static void done(GObject*o,GAsyncResult*r,gpointer data){
 struct result*out=data;out->callbacks++;gboolean ok=polkit_agent_listener_initiate_authentication_finish(POLKIT_AGENT_LISTENER(o),r,&out->error);assert(!ok&&out->error);
}
static gpointer cancel_thread(gpointer data){g_cancellable_cancel(data);return NULL;}
static void drain(void){while(g_main_context_pending(NULL))g_main_context_iteration(NULL,FALSE);}
static void expect(struct result*r,GIOErrorEnum code){drain();assert(r->callbacks==1&&g_error_matches(r->error,G_IO_ERROR,code));g_clear_error(&r->error);}
static void request(PolkitAgentListener*listener,GCancellable*c,struct result*r,const char*action,const char*message){
 PolkitIdentity*identity=polkit_unix_user_new(1000);GList*ids=g_list_append(NULL,identity);PolkitDetails*details=polkit_details_new();
 polkit_agent_listener_initiate_authentication(listener,action,message,NULL,details,"fixture-opaque-cookie",ids,c,done,r);
 g_object_unref(details);g_list_free_full(ids,g_object_unref);
}
int main(void){
 struct result production={0};PolkitAgentListener*disabled=sangui_polkit_listener_new();assert(disabled);
 request(disabled,NULL,&production,"org.example.inert","Inert test only");expect(&production,G_IO_ERROR_NOT_SUPPORTED);g_object_unref(disabled);
 PolkitAgentListener*l=sangui_polkit_fixture_listener_new();assert(l);GCancellable*c=g_cancellable_new();struct result first={0},busy={0};
 request(l,c,&first,"org.example.fixture","Read-only demo request");drain();assert(!first.callbacks&&sangui_polkit_fixture_pending(l));
 assert(!strcmp(sangui_polkit_fixture_action(l),"org.example.fixture")&&!strcmp(sangui_polkit_fixture_message(l),"Read-only demo request"));
 guint64 generation=sangui_polkit_fixture_generation(l);assert(generation);
 request(l,NULL,&busy,"org.example.other","Concurrent demo");expect(&busy,G_IO_ERROR_PENDING);
 sangui_polkit_fixture_cancel(l,generation+1);drain();assert(!first.callbacks&&sangui_polkit_fixture_pending(l));
 GThread*worker=g_thread_new("inert-cancel",cancel_thread,c);g_thread_join(worker);expect(&first,G_IO_ERROR_CANCELLED);assert(!sangui_polkit_fixture_pending(l));assert(!*sangui_polkit_fixture_action(l)&&!*sangui_polkit_fixture_message(l));g_object_unref(c);
 struct result stale={0};request(l,NULL,&stale,"org.example.next","Next demo");guint64 next=sangui_polkit_fixture_generation(l);assert(next>generation);
 sangui_polkit_fixture_cancel(l,generation);drain();assert(!stale.callbacks);sangui_polkit_fixture_disconnect(l);expect(&stale,G_IO_ERROR_CANCELLED);
 struct result timeout={0};request(l,NULL,&timeout,"org.example.timeout","Timeout demo");sangui_polkit_fixture_expire(l,G_MAXUINT64);expect(&timeout,G_IO_ERROR_TIMED_OUT);assert(!sangui_polkit_fixture_pending(l));
 struct result malformed={0};request(l,NULL,&malformed,"invalid\nname","Malformed demo");expect(&malformed,G_IO_ERROR_INVALID_ARGUMENT);
 struct result bidi={0};request(l,NULL,&bidi,"org.example.bidi","Inert \xe2\x80\xae text");expect(&bidi,G_IO_ERROR_INVALID_ARGUMENT);
 GCancellable*racing=g_cancellable_new();struct result old={0},current={0};request(l,racing,&old,"org.example.old","Old demo");
 g_cancellable_cancel(racing);sangui_polkit_fixture_disconnect(l);request(l,NULL,&current,"org.example.current","Current demo");
 expect(&old,G_IO_ERROR_CANCELLED);assert(!current.callbacks&&sangui_polkit_fixture_pending(l));sangui_polkit_fixture_disconnect(l);expect(&current,G_IO_ERROR_CANCELLED);g_object_unref(racing);
 GCancellable*already=g_cancellable_new();g_cancellable_cancel(already);struct result cancelled={0};request(l,already,&cancelled,"org.example.cancelled","Already cancelled");expect(&cancelled,G_IO_ERROR_CANCELLED);g_object_unref(already);
 struct result closing={0};request(l,NULL,&closing,"org.example.close","Closing demo");sangui_polkit_fixture_disconnect(l);expect(&closing,G_IO_ERROR_CANCELLED);g_object_unref(l);
 puts("PASS: official listener callback surface, disabled production, single-flight, cancellation, stale generation, timeout, malformed metadata; no auth registration or session");
}
