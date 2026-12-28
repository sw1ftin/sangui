#include "listener.h"
#include <stdint.h>
#include <string.h>

typedef struct {
    PolkitAgentListener parent_instance;
#ifdef SANGUI_POLKIT_TEST
    GMainContext *context;
    GThread *owner;
    GTask *pending;
    GSource *deadline;
    gulong cancel_handler;
    guint64 state[5],generation;
    gchar *action,*message;
    gboolean fixture;
#endif
} SanguiPolkitListener;
typedef struct {PolkitAgentListenerClass parent_class;} SanguiPolkitListenerClass;
G_DEFINE_TYPE(SanguiPolkitListener,sangui_polkit_listener,POLKIT_AGENT_TYPE_LISTENER)

#ifdef SANGUI_POLKIT_TEST
/* These inputs exist only in the inert test executable. No cookie, credentials,
 * PolkitAgentSession, registration handle or success completion is accepted. */
extern int32_t sangui_polkit_lifecycle_step(uint64_t*,uint64_t,int32_t,uint64_t,uint64_t,int32_t,int32_t);
static guint64 now_ms(void){return (guint64)g_get_monotonic_time()/1000;}
static gboolean step(SanguiPolkitListener*l,int event,guint64 id,guint64 now,int flags,int identities){return sangui_polkit_lifecycle_step(l->state,5,event,id,now,flags,identities)!=0;}
static void fail_pending(SanguiPolkitListener*l,GIOErrorEnum code){
    if(!l->pending)return;
    GTask*task=l->pending;l->pending=NULL;
    if(l->cancel_handler){GCancellable*c=g_task_get_cancellable(task);gulong id=l->cancel_handler;l->cancel_handler=0;if(c)g_cancellable_disconnect(c,id);}
    if(l->deadline){g_source_destroy(l->deadline);g_clear_pointer(&l->deadline,g_source_unref);}
    (void)step(l,2,l->generation,now_ms(),0,0);(void)step(l,4,l->generation,now_ms(),0,0);
    g_clear_pointer(&l->action,g_free);g_clear_pointer(&l->message,g_free);
    g_task_return_new_error(task,G_IO_ERROR,code,"Inert Polkit lifecycle fixture ended without authentication");g_object_unref(task);
}
typedef struct {SanguiPolkitListener*l;guint64 generation;} Cancel;
static void cancel_free(gpointer data){Cancel*c=data;g_object_unref(c->l);g_free(c);}
static gboolean cancel_on_owner(gpointer data){Cancel*c=data;if(c->l->pending&&step(c->l,2,c->generation,now_ms(),0,0))fail_pending(c->l,G_IO_ERROR_CANCELLED);return G_SOURCE_REMOVE;}
static void cancelled(GCancellable*c,gpointer data){
    (void)c;Cancel*original=data;Cancel*copy=g_new(Cancel,1);*copy=(Cancel){g_object_ref(original->l),original->generation};
    GSource*s=g_idle_source_new();g_source_set_callback(s,cancel_on_owner,copy,cancel_free);g_source_attach(s,copy->l->context);g_source_unref(s);
}
static gboolean deadline_on_owner(gpointer data){SanguiPolkitListener*l=data;if(!l->pending)return G_SOURCE_REMOVE;if(step(l,3,l->generation,now_ms(),0,0)){fail_pending(l,G_IO_ERROR_TIMED_OUT);return G_SOURCE_REMOVE;}return G_SOURCE_CONTINUE;}
static gboolean valid_action(const gchar*s){
    if(!s||!*s||strlen(s)>256)return FALSE;
    for(;*s;s++)if(!g_ascii_isalnum(*s)&&*s!='.'&&*s!='_'&&*s!='-')return FALSE;
    return TRUE;
}
static gboolean valid_message(const gchar*s){
    if(!s||!*s||strlen(s)>1024||!g_utf8_validate(s,-1,NULL))return FALSE;
    for(;*s;s=g_utf8_next_char(s)){gunichar c=g_utf8_get_char(s);if((g_unichar_iscntrl(c)&&c!='\n'&&c!='\t')||(c>=0x202a&&c<=0x202e)||(c>=0x2066&&c<=0x2069))return FALSE;}
    return TRUE;
}
static int identity_count(GList*ids){int n=0;for(;ids;ids=ids->next){if(!POLKIT_IS_UNIX_USER(ids->data)||++n>8)return 0;}return n;}
static gboolean fixture_begin(SanguiPolkitListener*l,GTask*task,const gchar*action,const gchar*message,GList*identities){
    if(!l->fixture)return FALSE;
    if(g_thread_self()!=l->owner){g_task_return_new_error(task,G_IO_ERROR,G_IO_ERROR_INVALID_ARGUMENT,"Wrong fixture context");return TRUE;}
    if(l->pending){g_task_return_new_error(task,G_IO_ERROR,G_IO_ERROR_PENDING,"Another inert request is active");return TRUE;}
    GCancellable*c=g_task_get_cancellable(task);if(c&&g_cancellable_is_cancelled(c)){g_task_return_new_error(task,G_IO_ERROR,G_IO_ERROR_CANCELLED,"Inert request cancelled");return TRUE;}
    int n=identity_count(identities);
    if(!valid_action(action)||!valid_message(message)||!n||l->generation==G_MAXUINT64||!step(l,1,l->generation+1,now_ms(),7,n)){
        g_task_return_new_error(task,G_IO_ERROR,G_IO_ERROR_INVALID_ARGUMENT,"Invalid inert authority metadata");return TRUE;
    }
    l->generation++;l->pending=g_object_ref(task);l->action=g_strdup(action);l->message=g_strdup(message);
    if(c){Cancel*data=g_new(Cancel,1);*data=(Cancel){g_object_ref(l),l->generation};l->cancel_handler=g_cancellable_connect(c,G_CALLBACK(cancelled),data,cancel_free);}
    l->deadline=g_timeout_source_new(180000);g_source_set_callback(l->deadline,deadline_on_owner,g_object_ref(l),g_object_unref);g_source_attach(l->deadline,l->context);
    return TRUE;
}
#endif

static void initiate(PolkitAgentListener*listener,const gchar*action,const gchar*message,const gchar*icon,PolkitDetails*details,const gchar*cookie,GList*identities,GCancellable*cancellable,GAsyncReadyCallback callback,gpointer user_data){
    (void)icon;(void)details;(void)cookie;
    GTask*task=g_task_new(listener,cancellable,callback,user_data);g_task_set_check_cancellable(task,FALSE);
#ifdef SANGUI_POLKIT_TEST
    if(fixture_begin((SanguiPolkitListener*)listener,task,action,message,identities)){g_object_unref(task);return;}
#else
    (void)action;(void)message;(void)identities;
#endif
    g_task_return_new_error(task,G_IO_ERROR,G_IO_ERROR_NOT_SUPPORTED,"Sangui has no reviewed secure Polkit input surface");g_object_unref(task);
}
static gboolean finish(PolkitAgentListener*listener,GAsyncResult*result,GError**error){
    if(!g_task_is_valid(result,listener)){g_set_error_literal(error,G_IO_ERROR,G_IO_ERROR_INVALID_ARGUMENT,"Invalid request result");return FALSE;}
    return g_task_propagate_boolean(G_TASK(result),error);
}
static void listener_finalize(GObject*object){
#ifdef SANGUI_POLKIT_TEST
    SanguiPolkitListener*l=(SanguiPolkitListener*)object;g_clear_pointer(&l->context,g_main_context_unref);g_clear_pointer(&l->action,g_free);g_clear_pointer(&l->message,g_free);
#endif
    G_OBJECT_CLASS(sangui_polkit_listener_parent_class)->finalize(object);
}
static void sangui_polkit_listener_class_init(SanguiPolkitListenerClass*klass){
    G_OBJECT_CLASS(klass)->finalize=listener_finalize;PolkitAgentListenerClass*l=POLKIT_AGENT_LISTENER_CLASS(klass);l->initiate_authentication=initiate;l->initiate_authentication_finish=finish;
}
static void sangui_polkit_listener_init(SanguiPolkitListener*l){
#ifdef SANGUI_POLKIT_TEST
    l->context=g_main_context_ref_thread_default();l->owner=g_thread_self();
#else
    (void)l;
#endif
}
PolkitAgentListener *sangui_polkit_listener_new(void){return g_object_new(sangui_polkit_listener_get_type(),NULL);}
#ifdef SANGUI_POLKIT_TEST
PolkitAgentListener *sangui_polkit_fixture_listener_new(void){SanguiPolkitListener*l=(SanguiPolkitListener*)sangui_polkit_listener_new();l->fixture=TRUE;return POLKIT_AGENT_LISTENER(l);}
gboolean sangui_polkit_fixture_pending(PolkitAgentListener*l){return ((SanguiPolkitListener*)l)->pending!=NULL;}
const char *sangui_polkit_fixture_action(PolkitAgentListener*l){return ((SanguiPolkitListener*)l)->action?((SanguiPolkitListener*)l)->action:"";}
const char *sangui_polkit_fixture_message(PolkitAgentListener*l){return ((SanguiPolkitListener*)l)->message?((SanguiPolkitListener*)l)->message:"";}
guint64 sangui_polkit_fixture_generation(PolkitAgentListener*l){return ((SanguiPolkitListener*)l)->generation;}
void sangui_polkit_fixture_cancel(PolkitAgentListener*l,guint64 generation){SanguiPolkitListener*a=(SanguiPolkitListener*)l;if(a->pending&&step(a,2,generation,now_ms(),0,0))fail_pending(a,G_IO_ERROR_CANCELLED);}
void sangui_polkit_fixture_expire(PolkitAgentListener*l,guint64 now){SanguiPolkitListener*a=(SanguiPolkitListener*)l;if(a->pending&&step(a,3,a->generation,now,0,0))fail_pending(a,G_IO_ERROR_TIMED_OUT);}
void sangui_polkit_fixture_disconnect(PolkitAgentListener*l){SanguiPolkitListener*a=(SanguiPolkitListener*)l;if(a->pending&&step(a,5,a->generation,now_ms(),0,0))fail_pending(a,G_IO_ERROR_CANCELLED);}
#endif
