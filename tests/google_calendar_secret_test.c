#define SANGUI_GOOGLE_SECRET_TEST 1
#include "../native/google_calendar_secret.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int scenario, searches, stores, clears;
static const char connection[]="00112233445566778899aabbccddeeff";
static const char fixture[]="{\"refresh\":\"inert-fixture\"}";
static void check_attrs(const SecretSchema *schema,GHashTable *attrs) {
 assert(!strcmp(schema->name,"org.sangui.GoogleCalendar"));
 assert(g_hash_table_size(attrs)==1&&!strcmp(g_hash_table_lookup(attrs,"connection"),connection));
}
static SecretService *fake_service(SecretServiceFlags flags,GCancellable *cancel,GError **error) {
 (void)cancel;(void)error;assert(flags==SECRET_SERVICE_OPEN_SESSION);
 return (SecretService*)g_object_new(G_TYPE_OBJECT,NULL);
}
static GList *fake_search(SecretService *service,const SecretSchema *schema,GHashTable *attrs,SecretSearchFlags flags,GCancellable *cancel,GError **error) {
 (void)cancel;assert(service);check_attrs(schema,attrs);searches++;
 assert(flags&SECRET_SEARCH_ALL);
 assert(!!(flags&SECRET_SEARCH_UNLOCK)==(scenario==3));
 assert(flags&SECRET_SEARCH_LOAD_SECRETS);
 if(scenario==5){g_set_error_literal(error,G_IO_ERROR,G_IO_ERROR_FAILED,"private backend data");return NULL;}
 if(scenario==1)return NULL;
 GList *list=g_list_append(NULL,g_object_new(G_TYPE_OBJECT,NULL));
 if(scenario==4)list=g_list_append(list,g_object_new(G_TYPE_OBJECT,NULL));return list;
}
static gboolean fake_locked(SecretItem *item){assert(item);return scenario==2;}
static SecretValue *fake_secret(SecretItem *item){assert(item);return (SecretValue*)fixture;}
static const gchar *fake_value(SecretValue *value,gsize *length){assert(value==(SecretValue*)fixture);*length=strlen(fixture);return fixture;}
static void fake_unref(gpointer value){assert(value==(SecretValue*)fixture);}
static gboolean fake_store(const SecretSchema *schema,GHashTable *attrs,const gchar *collection,const gchar *label,const gchar *password,GCancellable *cancel,GError **error){
 (void)cancel;(void)error;check_attrs(schema,attrs);assert(!strcmp(collection,SECRET_COLLECTION_DEFAULT)&&!strcmp(label,"Sangui Google Calendar")&&!strcmp(password,fixture));stores++;return TRUE;
}
static gboolean fake_clear(const SecretSchema *schema,GHashTable *attrs,GCancellable *cancel,GError **error){
 (void)cancel;(void)error;check_attrs(schema,attrs);clears++;return TRUE;
}
int main(void){
 GoogleSecretApi api={.service_get_sync=fake_service,.service_search_sync=fake_search,.item_get_locked=fake_locked,.item_get_secret=fake_secret,.value_get=fake_value,.value_unref=fake_unref,.password_storev_sync=fake_store,.password_clearv_sync=fake_clear};
 GoogleSecret value={0};GCancellable *cancel=g_cancellable_new();
 assert(secret_load_with(&api,connection,FALSE,cancel,&value)==GOOGLE_SECRET_OK&&value.length==strlen(fixture)&&!memcmp(value.data,fixture,value.length));google_secret_clear_value(&value);assert(!value.data&&!value.length);
 scenario=1;assert(secret_load_with(&api,connection,FALSE,cancel,&value)==GOOGLE_SECRET_MISSING&&!value.data);
 scenario=2;assert(secret_load_with(&api,connection,FALSE,cancel,&value)==GOOGLE_SECRET_LOCKED&&!value.data);
 scenario=3;assert(secret_load_with(&api,connection,TRUE,cancel,&value)==GOOGLE_SECRET_OK);google_secret_clear_value(&value);
 scenario=4;assert(secret_load_with(&api,connection,FALSE,cancel,&value)==GOOGLE_SECRET_AMBIGUOUS&&!value.data);
 scenario=5;assert(secret_load_with(&api,connection,FALSE,cancel,&value)==GOOGLE_SECRET_ERROR&&!value.data);
 int before=searches;assert(secret_load_with(&api,"email@example.com",FALSE,cancel,&value)==GOOGLE_SECRET_ERROR&&searches==before);
 assert(secret_store_with(&api,connection,(const uint8_t*)fixture,strlen(fixture),FALSE,cancel)==GOOGLE_SECRET_ERROR&&!stores);
 assert(secret_store_with(&api,connection,(const uint8_t*)fixture,strlen(fixture),TRUE,cancel)==GOOGLE_SECRET_OK&&stores==1);
 assert(secret_erase_with(&api,connection,FALSE,cancel)==GOOGLE_SECRET_ERROR&&!clears);
 assert(secret_erase_with(&api,connection,TRUE,cancel)==GOOGLE_SECRET_OK&&clears==1);
 g_cancellable_cancel(cancel);assert(secret_load_with(&api,connection,FALSE,cancel,&value)==GOOGLE_SECRET_CANCELLED&&searches==before);
 g_object_unref(cancel);puts("PASS: optional Secret Service inert adapter rejects implicit unlock/write/delete and ambiguous or unavailable secret");
}
