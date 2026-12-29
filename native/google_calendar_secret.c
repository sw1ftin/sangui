#include "google_calendar_secret.h"
#include <dlfcn.h>
#include <string.h>
#define GOOGLE_SECRET_LIMIT 16384u
static void secret_wipe(void *data,size_t n){volatile uint8_t *p=data;while(n--)*p++=0;}
void google_secret_clear_value(GoogleSecret *v){
 if(!v)return;if(v->data){secret_wipe(v->data,v->length);g_free(v->data);}memset(v,0,sizeof *v);
}
#if !defined(SANGUI_GOOGLE_SECRET_DISABLED) && __has_include(<libsecret/secret.h>)
#include <libsecret/secret.h>
typedef struct {
 SecretService *(*service_get_sync)(SecretServiceFlags,GCancellable*,GError**);
 GList *(*service_search_sync)(SecretService*,const SecretSchema*,GHashTable*,SecretSearchFlags,GCancellable*,GError**);
 gboolean (*item_get_locked)(SecretItem*);
 SecretValue *(*item_get_secret)(SecretItem*);
 const gchar *(*value_get)(SecretValue*,gsize*);
 void (*value_unref)(gpointer);
 gboolean (*password_storev_sync)(const SecretSchema*,GHashTable*,const gchar*,const gchar*,const gchar*,GCancellable*,GError**);
 gboolean (*password_clearv_sync)(const SecretSchema*,GHashTable*,GCancellable*,GError**);
} GoogleSecretApi;
static GoogleSecretApi secret_api;
static gsize secret_initialized;
static gboolean secret_ready;
static const SecretSchema connection_schema={
 .name="org.sangui.GoogleCalendar",.flags=SECRET_SCHEMA_NONE,
 .attributes={{"connection",SECRET_SCHEMA_ATTRIBUTE_STRING},{NULL,0}}
};
static gboolean load_secret_api(void){
 if(g_once_init_enter(&secret_initialized)){
  void *lib=dlopen("libsecret-1.so.0",RTLD_NOW|RTLD_LOCAL);
  if(lib){
#define LOAD(name) secret_api.name=(__typeof__(secret_api.name))dlsym(lib,"secret_" #name)
   LOAD(service_get_sync);LOAD(service_search_sync);LOAD(item_get_locked);LOAD(item_get_secret);
   LOAD(value_get);LOAD(value_unref);LOAD(password_storev_sync);LOAD(password_clearv_sync);
#undef LOAD
   secret_ready=secret_api.service_get_sync&&secret_api.service_search_sync&&secret_api.item_get_locked&&secret_api.item_get_secret&&secret_api.value_get&&secret_api.value_unref&&secret_api.password_storev_sync&&secret_api.password_clearv_sync;
   if(!secret_ready){memset(&secret_api,0,sizeof secret_api);dlclose(lib);}
  }
  g_once_init_leave(&secret_initialized,1);
 }
 return secret_ready;
}
static GHashTable *secret_attributes(const char *connection){
 if(!connection||strlen(connection)!=32)return NULL;
 for(size_t i=0;i<32;i++)if(!g_ascii_isdigit(connection[i])&&(connection[i]<'a'||connection[i]>'f'))return NULL;
 GHashTable *attrs=g_hash_table_new(g_str_hash,g_str_equal);g_hash_table_insert(attrs,(gpointer)"connection",(gpointer)connection);return attrs;
}
static gboolean cancelled(GCancellable *cancel){return cancel&&g_cancellable_is_cancelled(cancel);}
static int secret_load_with(GoogleSecretApi *api,const char *connection,gboolean unlock,GCancellable *cancel,GoogleSecret *value){
 if(!value)return GOOGLE_SECRET_ERROR;google_secret_clear_value(value);
 if(cancelled(cancel))return GOOGLE_SECRET_CANCELLED;
 if(!api)return GOOGLE_SECRET_UNAVAILABLE;
 GHashTable *attrs=secret_attributes(connection);if(!attrs)return GOOGLE_SECRET_ERROR;
 GError *error=NULL;SecretService *service=api->service_get_sync(SECRET_SERVICE_OPEN_SESSION,cancel,&error);int result=GOOGLE_SECRET_ERROR;
 if(!service||error)goto done;
 SecretSearchFlags flags=SECRET_SEARCH_ALL|SECRET_SEARCH_LOAD_SECRETS;
 if(unlock)flags|=SECRET_SEARCH_UNLOCK;
 GList *items=api->service_search_sync(service,&connection_schema,attrs,flags,cancel,&error);
 if(error)goto items_done;
 if(!items){result=GOOGLE_SECRET_MISSING;goto items_done;}
 if(items->next){result=GOOGLE_SECRET_AMBIGUOUS;goto items_done;}
 SecretItem *item=items->data;if(!item)goto items_done;
 if(api->item_get_locked(item)){result=GOOGLE_SECRET_LOCKED;goto items_done;}
 SecretValue *secret=api->item_get_secret(item);if(!secret)goto items_done;
 gsize n=0;const gchar *data=api->value_get(secret,&n);
 if(data&&n&&n<=GOOGLE_SECRET_LIMIT&&!memchr(data,0,n)&&g_utf8_validate(data,(gssize)n,NULL)){
  value->data=g_malloc(n+1);memcpy(value->data,data,n);value->data[n]=0;value->length=n;result=GOOGLE_SECRET_OK;
 }
 api->value_unref(secret);
 items_done:g_list_free_full(items,g_object_unref);
 done:if(service)g_object_unref(service);g_hash_table_unref(attrs);g_clear_error(&error);
 if(cancelled(cancel)){google_secret_clear_value(value);return GOOGLE_SECRET_CANCELLED;}
 return result;
}
static int secret_store_with(GoogleSecretApi *api,const char *connection,const uint8_t *data,size_t length,gboolean explicit_action,GCancellable *cancel){
 if(!explicit_action||!data||!length||length>GOOGLE_SECRET_LIMIT||memchr(data,0,length)||!g_utf8_validate((const gchar*)data,(gssize)length,NULL))return GOOGLE_SECRET_ERROR;
 if(cancelled(cancel))return GOOGLE_SECRET_CANCELLED;
 if(!api)return GOOGLE_SECRET_UNAVAILABLE;
 GHashTable *attrs=secret_attributes(connection);if(!attrs)return GOOGLE_SECRET_ERROR;
 char *copy=g_malloc(length+1);memcpy(copy,data,length);copy[length]=0;GError *error=NULL;
 gboolean ok=api->password_storev_sync(&connection_schema,attrs,SECRET_COLLECTION_DEFAULT,"Sangui Google Calendar",copy,cancel,&error);
 secret_wipe(copy,length);g_free(copy);g_hash_table_unref(attrs);gboolean failed=error!=NULL;g_clear_error(&error);
 return ok&&!failed?GOOGLE_SECRET_OK:cancelled(cancel)?GOOGLE_SECRET_CANCELLED:GOOGLE_SECRET_ERROR;
}
static int secret_erase_with(GoogleSecretApi *api,const char *connection,gboolean explicit_action,GCancellable *cancel){
 if(!explicit_action)return GOOGLE_SECRET_ERROR;if(cancelled(cancel))return GOOGLE_SECRET_CANCELLED;if(!api)return GOOGLE_SECRET_UNAVAILABLE;
 GHashTable *attrs=secret_attributes(connection);if(!attrs)return GOOGLE_SECRET_ERROR;
 GError *error=NULL;gboolean ok=api->password_clearv_sync(&connection_schema,attrs,cancel,&error);
 g_hash_table_unref(attrs);gboolean failed=error!=NULL;g_clear_error(&error);
 return ok&&!failed?GOOGLE_SECRET_OK:cancelled(cancel)?GOOGLE_SECRET_CANCELLED:GOOGLE_SECRET_ERROR;
}
gboolean google_secret_available(void){return load_secret_api();}
int google_secret_load(const char *connection,gboolean unlock,GCancellable *cancel,GoogleSecret *value){
 return secret_load_with(load_secret_api()?&secret_api:NULL,connection,unlock,cancel,value);
}
int google_secret_store(const char *connection,const uint8_t *data,size_t length,gboolean explicit_action,GCancellable *cancel){
 if(!explicit_action)return GOOGLE_SECRET_ERROR;
 return secret_store_with(load_secret_api()?&secret_api:NULL,connection,data,length,explicit_action,cancel);
}
int google_secret_erase(const char *connection,gboolean explicit_action,GCancellable *cancel){
 if(!explicit_action)return GOOGLE_SECRET_ERROR;
 return secret_erase_with(load_secret_api()?&secret_api:NULL,connection,explicit_action,cancel);
}
#else
gboolean google_secret_available(void){return FALSE;}
int google_secret_load(const char *connection,gboolean unlock,GCancellable *cancel,GoogleSecret *value){(void)connection;(void)unlock;(void)cancel;google_secret_clear_value(value);return GOOGLE_SECRET_UNAVAILABLE;}
int google_secret_store(const char *connection,const uint8_t *data,size_t length,gboolean explicit_action,GCancellable *cancel){(void)connection;(void)data;(void)length;(void)explicit_action;(void)cancel;return GOOGLE_SECRET_UNAVAILABLE;}
int google_secret_erase(const char *connection,gboolean explicit_action,GCancellable *cancel){(void)connection;(void)explicit_action;(void)cancel;return GOOGLE_SECRET_UNAVAILABLE;}
#endif
