#include "google_calendar_settings_ui.h"
#include "google_calendar_settings.h"
#include "google_calendar_http.h"
#include "config.h"
#include <string.h>
struct GoogleSettingsUi {GoogleCalendarSettings settings;GoogleJobs*jobs;char client[4096];int capability;};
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
 GoogleSettingsUi*u=g_new0(GoogleSettingsUi,1);GoogleCalendarSettingsOps ops={load,save,capability,identity,start,info,cancel,consume,forget};
 google_calendar_settings_init(&u->settings,&ops,u);capability(u);return u;
}
void google_settings_ui_free(GoogleSettingsUi*u){if(!u)return;google_jobs_close(u->jobs);memset(u->client,0,sizeof u->client);g_free(u);}
int google_settings_ui_state(GoogleSettingsUi*u,int32_t out[7]){
 if(!u||!out)return -1;GoogleCalendarSettings*s=&u->settings;
 out[0]=s->ready;out[1]=u->capability;out[2]=s->config.enabled;out[3]=s->config.connected;out[4]=s->kind;out[5]=s->status;out[6]=!!u->client[0];return 0;
}
int google_settings_ui_value(GoogleSettingsUi*u,int code){
 if(!u)return 0;GoogleCalendarSettings*s=&u->settings;
 return code==390?s->config.enabled:code==391?(s->config.scopes==1?0:s->config.scopes==2?1:2):0;
}
bool google_settings_ui_enabled(GoogleSettingsUi*u,int code){
 if(!u||!u->settings.ready)return false;GoogleCalendarSettings*s=&u->settings;
 if(code==390)return !s->job||s->kind==GOOGLE_JOB_CONNECT;
 if(code==391)return !s->job&&!s->config.connection[0];
 if(code==392)return !s->job&&s->config.enabled&&!s->config.connected&&u->capability;
 if(code==393)return !s->job&&s->config.enabled&&!s->config.connected&&u->capability&&u->client[0];
 if(code==394)return !s->job&&s->config.connection[0];
 if(code==395)return s->job&&s->kind==GOOGLE_JOB_CONNECT&&!s->cancelled;
 return false;
}
int google_settings_ui_action(GoogleSettingsUi*u,int code,int value){
 if(!google_settings_ui_enabled(u,code))return -1;GoogleCalendarSettings*s=&u->settings;
 if(code==390){int rc=google_calendar_settings_enable(s,value);if(!rc&&!value)memset(u->client,0,sizeof u->client);return rc;}
 if(code==391)return google_calendar_settings_scope(s,value+1);
 if(code==393){int rc=google_calendar_settings_connect(s,u->client);memset(u->client,0,sizeof u->client);return rc;}
 if(code==394){memset(u->client,0,sizeof u->client);return google_calendar_settings_disconnect(s);}
 if(code==395){google_calendar_settings_cancel(s);return 0;}
 return -1;
}
int google_settings_ui_choose(GoogleSettingsUi*u,const char*path){
 if(!google_settings_ui_enabled(u,392)||!path||path[0]!='/'||strlen(path)>=sizeof u->client||!g_utf8_validate(path,-1,NULL))return -1;
 g_strlcpy(u->client,path,sizeof u->client);return 0;
}
int google_settings_ui_tick(GoogleSettingsUi*u){return u?google_calendar_settings_tick(&u->settings):0;}
bool google_settings_ui_busy(GoogleSettingsUi*u){return u&&u->settings.job!=0;}
