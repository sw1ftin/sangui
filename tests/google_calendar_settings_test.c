#include "../native/google_calendar_settings.h"
#include <assert.h>
#include <string.h>
static GoogleCalendarConfig stored;
static int fail,saves,starts,cancels,forgets,phase,status,scopes,available=1,change_on_consume;
static GoogleJobRequest request;
static int load(void*c,GoogleCalendarConfig*out){assert(c);*out=stored;return 0;}
static int save(void*c,const GoogleCalendarConfig*v){assert(c);saves++;if(fail)return -1;stored=*v;return 0;}
static int capability(void*c){assert(c);return available;}
static int identity(void*c,char*out){assert(c);strcpy(out,"00112233445566778899aabbccddeeff");return 0;}
static uint64_t start(void*c,const GoogleJobRequest*r){assert(c&&stored.connection[0]);starts++;request=*r;phase=1;return starts;}
static int info(void*c,uint64_t i,GoogleJobInfo*out){assert(c&&i==(uint64_t)starts);*out=(GoogleJobInfo){.phase=phase,.kind=request.kind,.status=status,.scopes=scopes};return 0;}
static void cancel(void*c,uint64_t i){assert(c&&i==(uint64_t)starts);cancels++;}
static int consume(void*c,uint64_t i){assert(c&&i==(uint64_t)starts&&phase==2);if(change_on_consume){stored.enabled=false;stored.connected=false;strcpy(stored.connection,"ffeeddccbbaa99887766554433221100");}return 0;}
static void forget(void*c){assert(c);forgets++;}
int main(void){
 GoogleCalendarSettings s={0};GoogleCalendarSettingsOps ops={load,save,capability,identity,start,info,cancel,consume,forget};
 assert(!google_calendar_settings_init(&s,&ops,&s));
 assert(google_calendar_settings_connect(&s,"/fixture/client.json")<0&&!starts);
 assert(!google_calendar_settings_enable(&s,1)&&stored.enabled&&stored.scopes==3&&!starts);
 fail=1;assert(google_calendar_settings_connect(&s,"/fixture/client.json")<0&&!starts&&!stored.connection[0]);fail=0;
 assert(!google_calendar_settings_connect(&s,"/fixture/client.json")&&starts==1&&!stored.connected&&request.explicit_action);
 assert(google_calendar_settings_scope(&s,1)<0&&google_calendar_settings_connect(&s,"/fixture/another.json")<0&&starts==1);
 phase=2;status=0;scopes=3;assert(google_calendar_settings_tick(&s)==1&&stored.connected&&s.config.connected);
 assert(google_calendar_settings_scope(&s,1)<0);assert(!google_calendar_settings_enable(&s,0)&&!stored.enabled&&stored.connected&&forgets);
 available=0;assert(!google_calendar_settings_disconnect(&s)&&starts==2&&request.kind==GOOGLE_JOB_DISCONNECT&&request.explicit_action&&!request.enabled);
 phase=2;status=0;assert(google_calendar_settings_tick(&s)==1&&!stored.connected&&!stored.connection[0]);
 available=1;assert(google_calendar_settings_scope(&s,4)<0);assert(!google_calendar_settings_scope(&s,5)&&stored.scopes==5);assert(!google_calendar_settings_scope(&s,1)&&stored.scopes==1);
 assert(!google_calendar_settings_enable(&s,1)&&!google_calendar_settings_connect(&s,"/fixture/client.json")&&starts==3);
 assert(!google_calendar_settings_enable(&s,0)&&cancels==1&&!stored.enabled&&stored.connection[0]);
 phase=2;status=0;assert(google_calendar_settings_tick(&s)==1&&!stored.connected&&stored.connection[0]);
 // External reload while a pending consent job exists: cancel, forget only native session, and never write new metadata.
 assert(!google_calendar_settings_enable(&s,1)&&!google_calendar_settings_connect(&s,"/fixture/client.json")&&starts==4);int old_saves=saves,old_cancels=cancels;
 stored.enabled=false;stored.scopes=2;strcpy(stored.connection,"ffeeddccbbaa99887766554433221100");assert(google_calendar_settings_tick(&s)==1&&cancels==old_cancels+1&&!s.job&&saves==old_saves&&!s.config.enabled&&s.config.scopes==2);
 phase=2;status=0;scopes=3;assert(!google_calendar_settings_tick(&s)&&!stored.enabled&&!stored.connected&&saves==old_saves);
 // External metadata changes between the initial result check and successful consumption.
 stored.enabled=true;stored.connection[0]=0;assert(google_calendar_settings_reconcile(&s)==1);assert(!google_calendar_settings_connect(&s,"/fixture/client.json")&&starts==5);old_saves=saves;change_on_consume=1;phase=2;status=0;scopes=3;assert(google_calendar_settings_tick(&s)==1&&!stored.enabled&&!stored.connected&&saves==old_saves&&!strcmp(stored.connection,"ffeeddccbbaa99887766554433221100"));change_on_consume=0;
 stored.enabled=true;old_saves=saves;assert(google_calendar_settings_enable(&s,0)<0&&stored.enabled&&saves==old_saves); // stale consent action refused rather than silently overwrite the reload
 g_print("PASS: Settings explicit consent, persisted identity, cancellation, disconnect, external reload and late completion preserve newer consent\n");
}
