#include "google_calendar_settings_ui.h"
#include "google_calendar_settings.h"
#include "google_calendar_http.h"
#include "google_calendar_source_picker.h"
#include "config.h"
#include <string.h>
struct GoogleSettingsUi {GoogleCalendarSettings settings;GoogleJobs*jobs;char client[4096];int capability;uint64_t catalog_generation,revision;bool catalog_loading;int catalog_status,staged;GPtrArray*options[2],*stage[2];};
static GoogleSettingsUi *current;
static bool ui_reconcile(GoogleSettingsUi*u);
static void revision_bump(GoogleSettingsUi*u){if(!++u->revision)++u->revision;}
uint64_t google_settings_ui_revision(GoogleSettingsUi*u){if(u)ui_reconcile(u);return u?u->revision:0;}
static const char*saved_source(GoogleSettingsUi*u,int i){return i?u->settings.config.tasks:u->settings.config.calendar;}
static bool missing_source(GoogleSettingsUi*u,int i){const char*saved=saved_source(u,i);return *saved&&google_source_option_index(u->options[i],saved)<0;}
static const char*option_id(GoogleSettingsUi*u,int i,int value){if(value<0)return NULL;if(missing_source(u,i)){if(value==1)return NULL;if(value>1)value--;}return google_source_option_id(u->options[i],value);}
static void clear_catalog(GoogleSettingsUi*u){
 for(int i=0;i<2;i++){g_clear_pointer(&u->options[i],g_ptr_array_unref);g_clear_pointer(&u->stage[i],g_ptr_array_unref);}
 u->catalog_loading=false;u->staged=0;u->catalog_status=0;
}
static bool ui_reconcile(GoogleSettingsUi*u){
 if(!u||!google_calendar_settings_reconcile(&u->settings))return false;
 memset(u->client,0,sizeof u->client);clear_catalog(u);revision_bump(u);return true;
}
static int load(void*c,GoogleCalendarConfig*out){(void)c;return cfg_google_calendar_read(out);}
static int save(void*c,const GoogleCalendarConfig*v){(void)c;return cfg_google_calendar_write(v);}
static int capability(void*c){GoogleSettingsUi*u=c;return u->capability=google_http_available()&&google_secret_available();}
static int identity(void*c,char*out){(void)c;return google_provider_connection_id(out);}
static uint64_t start(void*c,const GoogleJobRequest*r){GoogleSettingsUi*u=c;if(!u->jobs)u->jobs=google_jobs_new();return google_jobs_start(u->jobs,r);}
static int info(void*c,uint64_t i,GoogleJobInfo*out){return google_jobs_info(((GoogleSettingsUi*)c)->jobs,i,out);}
static void cancel(void*c,uint64_t i){google_jobs_cancel(((GoogleSettingsUi*)c)->jobs,i);}
static int consume(void*c,uint64_t i){return google_jobs_consume(((GoogleSettingsUi*)c)->jobs,i);}
static void forget(void*c){google_jobs_forget(((GoogleSettingsUi*)c)->jobs);}
GoogleSettingsUi *google_settings_ui_new(void){
 GoogleSettingsUi*u=g_new0(GoogleSettingsUi,1);u->revision=1;GoogleCalendarSettingsOps ops={load,save,capability,identity,start,info,cancel,consume,forget};
 google_calendar_settings_init(&u->settings,&ops,u);capability(u);current=u;return u;
}
void google_settings_ui_free(GoogleSettingsUi*u){if(!u)return;if(current==u)current=NULL;clear_catalog(u);google_jobs_close(u->jobs);memset(u->client,0,sizeof u->client);g_free(u);}
int google_settings_ui_state(GoogleSettingsUi*u,int32_t out[7]){
 if(!u||!out)return -1;ui_reconcile(u);GoogleCalendarSettings*s=&u->settings;
 out[0]=s->ready;out[1]=u->capability;out[2]=s->config.enabled;out[3]=s->config.connected;out[4]=u->catalog_loading?3:s->kind;out[5]=u->catalog_status?u->catalog_status:s->status;out[6]=!!u->client[0];return 0;
}
static const int scope_choices[]={1,2,3,5,10,15,7,11};
static int scope_index(int scope){for(int i=0;i<8;i++)if(scope_choices[i]==scope)return i;return 2;}
int google_settings_ui_value(GoogleSettingsUi*u,int code){
 if(!u)return 0;GoogleCalendarSettings*s=&u->settings;
 if(code==396||code==397){int index=code-396;const char*id=saved_source(u,index);int value=google_source_option_index(u->options[index],id);return value<0?1:value;}
 return code==390?s->config.enabled:code==391?scope_index(s->config.scopes):0;
}
bool google_settings_ui_enabled(GoogleSettingsUi*u,int code){
 if(!u||!u->settings.ready)return false;GoogleCalendarSettings*s=&u->settings;
 if(code==390)return !s->job||s->kind==GOOGLE_JOB_CONNECT;
 if(u->catalog_loading)return false;
 if(code==398)return !s->job&&s->config.enabled&&s->config.connected&&u->capability;
 if(code==396||code==397)return !s->job&&s->config.enabled&&s->config.connected&&u->options[code-396]!=NULL;
 if(code==391)return !s->job&&!s->config.connection[0];
 if(code==392)return !s->job&&s->config.enabled&&!s->config.connected&&u->capability;
 if(code==393)return !s->job&&s->config.enabled&&!s->config.connected&&u->capability&&u->client[0];
 if(code==394)return !s->job&&s->config.connection[0];
 if(code==395)return s->job&&s->kind==GOOGLE_JOB_CONNECT&&!s->cancelled;
 return false;
}
int google_settings_ui_action(GoogleSettingsUi*u,int code,int value){
 if(ui_reconcile(u)||!google_settings_ui_enabled(u,code))return -1;revision_bump(u);GoogleCalendarSettings*s=&u->settings;
 if(code==390){int rc=google_calendar_settings_enable(s,value);if(!rc&&!value){memset(u->client,0,sizeof u->client);clear_catalog(u);}return rc;}
 if(code==391)return value>=0&&value<8?google_calendar_settings_scope(s,scope_choices[value]):-1;
 if(code==398){if(u->catalog_generation==UINT64_MAX)return -1;for(int i=0;i<2;i++)g_clear_pointer(&u->stage[i],g_ptr_array_unref);u->catalog_generation++;u->catalog_loading=true;u->catalog_status=0;u->staged=0;return 0;}
 if(code==396||code==397){int index=code-396;const char*id=option_id(u,index,value);if(!id)return -1;return google_calendar_settings_source(s,index+1,id);}
 if(code==393){int rc=google_calendar_settings_connect(s,u->client);memset(u->client,0,sizeof u->client);return rc;}
 if(code==394){memset(u->client,0,sizeof u->client);clear_catalog(u);return google_calendar_settings_disconnect(s);}
 if(code==395){google_calendar_settings_cancel(s);return 0;}
 return -1;
}
int google_settings_ui_action_current(GoogleSettingsUi*u,int code,int value,uint64_t revision){return !ui_reconcile(u)&&revision&&revision==google_settings_ui_revision(u)?google_settings_ui_action(u,code,value):-1;}
int google_settings_ui_choose(GoogleSettingsUi*u,const char*path){
 if(ui_reconcile(u)||!google_settings_ui_enabled(u,392)||!path||path[0]!='/'||strlen(path)>=sizeof u->client||!g_utf8_validate(path,-1,NULL))return -1;
 g_strlcpy(u->client,path,sizeof u->client);revision_bump(u);return 0;
}
int google_settings_ui_tick(GoogleSettingsUi*u){if(!u)return 0;if(ui_reconcile(u))return 1;int changed=google_calendar_settings_tick(&u->settings);if(changed){memset(u->client,0,sizeof u->client);clear_catalog(u);revision_bump(u);}return changed;}
bool google_settings_ui_busy(GoogleSettingsUi*u){return u&&u->settings.job!=0;}

uint64_t google_settings_ui_demand(GoogleSettingsUi*u){return u&&!ui_reconcile(u)&&u->catalog_loading&&u->settings.config.enabled&&u->settings.config.connected?u->catalog_generation:0;}
int google_settings_ui_catalog_commit(GoogleSettingsUi*u,uint64_t generation,int provider,const uint8_t*data,size_t len){
 if(!u||generation!=google_settings_ui_demand(u)||!generation||provider<1||provider>2||!(u->settings.config.scopes&provider)||(u->staged&provider))return -1;
 GPtrArray*items=google_source_options_parse(data,len);if(!items)return -1;
 u->stage[provider-1]=items;u->staged|=provider;return 0;
}
void google_settings_ui_catalog_finish(GoogleSettingsUi*u,uint64_t generation,int status){
 if(!u||!generation||generation!=google_settings_ui_demand(u))return;
 if(!status&&u->staged==(u->settings.config.scopes&3)){for(int i=0;i<2;i++){g_clear_pointer(&u->options[i],g_ptr_array_unref);u->options[i]=u->stage[i];u->stage[i]=NULL;}}
 else {for(int i=0;i<2;i++)g_clear_pointer(&u->stage[i],g_ptr_array_unref);if(!status)status=7;}
 u->catalog_loading=false;u->catalog_status=status;u->staged=0;revision_bump(u);
}
int google_settings_ui_options(int code){if(!current||code<396||code>397)return 0;GPtrArray*a=current->options[code-396];return 1+(a?(int)a->len:0)+(missing_source(current,code-396)?1:0);}
const char *google_settings_ui_label(int code,int index){
 if(!current||code<396||code>397)return "";int i=code-396;GPtrArray*a=current->options[i];
 if(missing_source(current,i)){if(index==1)return a?"Saved source unavailable":"Saved source · refresh to verify";if(index>1)index--;}
 const char*label=google_source_option_label(a,index);return label?label:"";
}

bool google_settings_ui_option_enabled(int code,int index){return current&&code>=396&&code<=397&&google_settings_ui_enabled(current,code)&&option_id(current,code-396,index)!=NULL;}
