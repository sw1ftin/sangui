#include "google_calendar_settings.h"
#include <string.h>
static bool config_equal(const GoogleCalendarConfig*a,const GoogleCalendarConfig*b){
 return a->enabled==b->enabled&&a->connected==b->connected&&a->scopes==b->scopes&&!strcmp(a->connection,b->connection)&&!strcmp(a->calendar,b->calendar)&&!strcmp(a->tasks,b->tasks);
}
int google_calendar_settings_reconcile(GoogleCalendarSettings*s){
 if(!s||!s->ops.load)return 0;
 GoogleCalendarConfig fresh={0};bool valid=!s->ops.load(s->context,&fresh);
 if((valid&&s->ready&&config_equal(&fresh,&s->config))||(!valid&&!s->ready&&!s->job))return 0;
 if(s->job&&!s->cancelled)s->ops.cancel(s->context,s->job);
 s->ops.forget(s->context);s->job=0;s->kind=0;s->cancelled=false;s->ready=valid;s->config=valid?fresh:(GoogleCalendarConfig){0};
 s->status=valid?GOOGLE_PROVIDER_CANCELLED:GOOGLE_PROVIDER_ERROR;return 1;
}
static int save(GoogleCalendarSettings*s,const GoogleCalendarConfig*next){
 if(google_calendar_settings_reconcile(s)||!s->ready)return -1;
 if(s->ops.save(s->context,next)){s->status=GOOGLE_PROVIDER_ERROR;return -1;}
 s->config=*next;return 0;
}
int google_calendar_settings_init(GoogleCalendarSettings*s,const GoogleCalendarSettingsOps*ops,void*context){
 if(!s||!ops||!ops->load||!ops->save||!ops->capability||!ops->identity||!ops->start||!ops->info||!ops->cancel||!ops->consume||!ops->forget)return -1;
 memset(s,0,sizeof *s);s->ops=*ops;s->context=context;
 if(ops->load(context,&s->config))return -1;
 s->ready=true;return 0;
}
void google_calendar_settings_cancel(GoogleCalendarSettings*s){
 if(!s||!s->ready||!s->job||s->cancelled)return;
 s->cancelled=true;s->ops.cancel(s->context,s->job);
}
int google_calendar_settings_enable(GoogleCalendarSettings*s,int enabled){
 if(!s||google_calendar_settings_reconcile(s)||!s->ready||(enabled!=0&&enabled!=1))return -1;
 if(s->config.enabled==(enabled!=0))return 0;
 GoogleCalendarConfig next=s->config;next.enabled=enabled!=0;if(!next.scopes)next.scopes=3;
 if(save(s,&next))return -1;
 if(!enabled){if(s->job){if(s->kind!=GOOGLE_JOB_DISCONNECT)google_calendar_settings_cancel(s);}else s->ops.forget(s->context);}
 return 0;
}
int google_calendar_settings_scope(GoogleCalendarSettings*s,int scope){
 if(!s||google_calendar_settings_reconcile(s)||!s->ready||s->job||s->config.connection[0]||!google_calendar_scopes_valid(scope))return -1;
 GoogleCalendarConfig next=s->config;next.scopes=scope;return save(s,&next);
}
int google_calendar_settings_source(GoogleCalendarSettings*s,int provider,const char*id){
 if(!s||google_calendar_settings_reconcile(s)||!s->ready||s->job||!s->config.enabled||!s->config.connected||(provider!=1&&provider!=2)||!(s->config.scopes&provider)||!id||strlen(id)>512)return -1;
 GoogleCalendarConfig next=s->config;g_strlcpy(provider==2?next.tasks:next.calendar,id,513);return save(s,&next);
}
static int start(GoogleCalendarSettings*s,GoogleJobRequest*r){
 if(google_calendar_settings_reconcile(s)||!s->ready)return -1;
 if(r->kind!=GOOGLE_JOB_DISCONNECT&&!s->ops.capability(s->context)){s->status=GOOGLE_PROVIDER_UNAVAILABLE;return -1;}
 uint64_t id=s->ops.start(s->context,r);if(!id){s->status=GOOGLE_PROVIDER_ERROR;return -1;}
 s->job=id;s->kind=r->kind;s->status=GOOGLE_PROVIDER_OK;s->cancelled=false;return 0;
}
int google_calendar_settings_connect(GoogleCalendarSettings*s,const char*client_file){
 if(!s||google_calendar_settings_reconcile(s)||!s->ready||s->job||!s->config.enabled||s->config.connected||!client_file||client_file[0]!='/'||strlen(client_file)>=sizeof((GoogleJobRequest*)0)->client_file)return -1;
 if(!s->ops.capability(s->context)){s->status=GOOGLE_PROVIDER_UNAVAILABLE;return -1;}
 if(!s->config.connection[0]){
  GoogleCalendarConfig next=s->config;
  if(s->ops.identity(s->context,next.connection)||save(s,&next))return -1;
 }
 GoogleJobRequest r={.kind=GOOGLE_JOB_CONNECT,.scopes=s->config.scopes,.enabled=TRUE,.explicit_action=TRUE};
 g_strlcpy(r.connection,s->config.connection,sizeof r.connection);
 g_strlcpy(r.client_file,client_file,sizeof r.client_file);return start(s,&r);
}
int google_calendar_settings_disconnect(GoogleCalendarSettings*s){
 if(!s||google_calendar_settings_reconcile(s)||!s->ready||s->job||!s->config.connection[0])return -1;
 GoogleJobRequest r={.kind=GOOGLE_JOB_DISCONNECT,.scopes=s->config.scopes,.enabled=s->config.enabled,.explicit_action=TRUE};
 g_strlcpy(r.connection,s->config.connection,sizeof r.connection);return start(s,&r);
}
int google_calendar_settings_tick(GoogleCalendarSettings*s){
 if(!s)return 0;if(google_calendar_settings_reconcile(s))return 1;if(!s->ready||!s->job)return 0;
 GoogleJobInfo info={0};if(s->ops.info(s->context,s->job,&info)||info.kind!=s->kind){s->ops.forget(s->context);s->job=0;s->status=GOOGLE_PROVIDER_ERROR;return 1;}
 if(info.phase!=2)return 0;
 if(s->ops.consume(s->context,s->job)){s->ops.forget(s->context);s->job=0;s->status=GOOGLE_PROVIDER_ERROR;return 1;}
 s->job=0;s->status=info.status;
 if(info.status==GOOGLE_PROVIDER_OK){
  GoogleCalendarConfig next=s->config;
  if(s->kind==GOOGLE_JOB_CONNECT&&!s->cancelled&&next.enabled&&(info.scopes&next.scopes)==next.scopes){next.connected=true;save(s,&next);}
  else if(s->kind==GOOGLE_JOB_DISCONNECT){next.connected=false;next.connection[0]=next.calendar[0]=next.tasks[0]=0;save(s,&next);}
  else s->status=s->cancelled?GOOGLE_PROVIDER_CANCELLED:GOOGLE_PROVIDER_REAUTHORIZE;
 }
 if(!s->config.enabled||s->cancelled||s->status!=GOOGLE_PROVIDER_OK)s->ops.forget(s->context);
 s->cancelled=false;s->kind=0;return 1;
}
