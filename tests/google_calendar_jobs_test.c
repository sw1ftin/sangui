#include "../native/google_calendar_jobs.c"
#ifdef SANGUI_GOOGLE_BLOOD_FIXTURE
#define sangui_shm_google_jobs_new sangui_google_fixture_unused_production_jobs
#endif
#include "../native/google_calendar_bridge.c"
#ifdef SANGUI_GOOGLE_BLOOD_FIXTURE
#undef sangui_shm_google_jobs_new
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>
#ifdef SANGUI_GOOGLE_BLOOD_FIXTURE
extern int32_t sangui_google_read_fixture(uint64_t h);
void sangui_google_fixture_wait(void){g_usleep(1000);}
#endif
static int reads,refreshes,connects,catalog_reads;
static gboolean fixture_unlock;static int writes,write_status,write_cancel;
static gint slow_read;
static int fake_connect(gboolean action,const GoogleOAuthClient*c,const char*id,int scopes,GCancellable*cancel,GoogleProviderSession*s,GoogleProviderResult*r){
 (void)cancel;assert(action&&c&&scopes==1&&!strcmp(c->secret,"inert-secret"));connects++;g_strlcpy(s->connection,id,33);g_strlcpy(s->token.access,"inert-access",sizeof s->token.access);s->token.scopes=scopes;s->expires_at=g_get_monotonic_time()+60000000;return r->status=0;
}
static int fake_refresh(gboolean enabled,const char*id,int scopes,gboolean unlock,GCancellable*cancel,GoogleProviderSession*s,GoogleProviderResult*r){
 (void)cancel;assert(enabled&&unlock==fixture_unlock);refreshes++;g_strlcpy(s->connection,id,33);s->token.scopes=scopes;g_strlcpy(s->token.access,"inert-access",sizeof s->token.access);s->expires_at=g_get_monotonic_time()+60000000;return r->status=0;
}
static int fake_read(gboolean enabled,gboolean demand,const GoogleProviderSession*s,int op,const char*source,const char*page,const char*cursor,const char*min,const char*max,GCancellable*cancel,GooglePage*rows,GoogleSourcePage*sources,GoogleProviderResult*r){
 (void)page;(void)cursor;(void)min;(void)max;
 if(op==GOOGLE_HTTP_CALENDAR_LIST){assert(enabled&&demand&&s->token.access[0]&&!source&&!rows&&sources);catalog_reads++;const char *json="{\"kind\":\"calendar#calendarList\",\"items\":[{\"id\":\"fixture\",\"summary\":\"Inert calendar\",\"accessRole\":\"owner\",\"primary\":true}]}";assert(!google_sources_parse((const uint8_t*)json,strlen(json),1,sources));return r->status=0;}
 assert(enabled&&demand&&s->token.access[0]&&op==GOOGLE_HTTP_EVENTS&&!strcmp(source,"fixture")&&rows&&!sources);reads++;
 if(g_atomic_int_get(&slow_read)){for(int i=0;i<500&&!g_cancellable_is_cancelled(cancel);i++)g_usleep(1000);}
 if(g_cancellable_is_cancelled(cancel))return r->status=GOOGLE_PROVIDER_CANCELLED;
 const char*json="{\"kind\":\"calendar#events\",\"items\":[{\"id\":\"event\",\"etag\":\"revision\",\"summary\":\"Inert event\",\"status\":\"confirmed\",\"start\":{\"date\":\"2026-12-28\"},\"end\":{\"date\":\"2026-12-29\"}}],\"nextSyncToken\":\"fixture-cursor\"}";
 assert(!google_page_parse((const uint8_t*)json,strlen(json),1,rows));return r->status=0;
}
static int fake_write(const char*connection,const GoogleProviderSession*s,const GoogleMutation*m,GCancellable*cancel,GoogleProviderResult*r){
 assert(!strcmp(connection,s->connection)&&m->confirmed&&m->writable&&m->scopes==(m->provider==1?5:10)&&(s->token.scopes&m->scopes)==m->scopes);writes++;if(write_cancel)g_cancellable_cancel(cancel);return r->status=write_status;
}
static int fake_erase(const char*connection,gboolean action,GCancellable*cancel){(void)cancel;assert(strlen(connection)==32&&action);return GOOGLE_SECRET_OK;}
#ifdef SANGUI_GOOGLE_BLOOD_FIXTURE
extern int32_t sangui_google_popup_fixture(void);
extern int32_t sangui_google_settings_catalog_fixture(void);
extern int32_t sangui_google_write_fixture(uint64_t);
extern int32_t sangui_google_editor_fixture(void);
static int popup_enabled;
static uint64_t settings_demand;static int settings_commits,settings_status;
uint64_t sangui_shm_google_jobs_new(void){GoogleJobOps ops={fake_connect,fake_refresh,fake_read,fake_erase,fake_write};return (uint64_t)(uintptr_t)jobs_new_with(&ops);}
int32_t sangui_shm_google_popup_config(int32_t *flags,uint64_t count,uint8_t*out,uint64_t cap){
 static const uint8_t raw[]="00112233445566778899aabbccddeeff\0\0";assert(count==3&&cap>=sizeof raw);flags[0]=popup_enabled;flags[1]=1;flags[2]=1;memcpy(out,raw,sizeof raw);return sizeof raw;
}
int32_t sangui_shm_google_popup_month(int32_t year,int32_t month,uint8_t*out,uint64_t cap){assert(year==2026&&month==12&&cap>=130);memset(out,0,130);strcpy((char*)out,"2026-12-01T00:00:00Z");strcpy((char*)out+65,"2027-01-01T00:00:00Z");return 0;}
int32_t sangui_shm_google_popup_day(int32_t year,int32_t month,int32_t day,int64_t*out,uint64_t cap){assert(year==2026&&month==12&&day==28&&cap>=2);out[0]=100;out[1]=200;return 0;}
int32_t sangui_shm_google_popup_local(int64_t t,int32_t*out,uint64_t cap){(void)t;(void)out;(void)cap;return -1;}
int32_t sangui_shm_google_editor_utc(int32_t y,int32_t m,int32_t d,int32_t minute,uint8_t*out,uint64_t cap){assert(cap==65);if(minute<0||minute>=1440)return -1;g_snprintf((char*)out,cap,"%04d-%02d-%02dT%02d:%02d:00Z",y,m,d,minute/60,minute%60);return 0;}
int32_t sangui_shm_google_editor_identity(uint8_t*out,uint64_t cap){assert(cap==33);memcpy(out,"00112233445566778899aabbccddeeff",33);return 0;}
void sangui_google_fixture_enable(int32_t enabled){popup_enabled=enabled;}
uint64_t sangui_shm_google_settings_demand(uint64_t h){assert(h==123);return settings_demand;}
int32_t sangui_shm_google_settings_catalog_commit(uint64_t h,uint64_t generation,int32_t provider,const uint8_t*data,uint64_t n){
 static const uint8_t expected[]="fixture\0Inert calendar";assert(h==123&&generation==settings_demand&&provider==1&&n==sizeof expected&&!memcmp(data,expected,n));settings_commits++;return 0;
}
void sangui_shm_google_settings_catalog_finish(uint64_t h,uint64_t generation,int32_t status){assert(h==123&&generation==settings_demand);settings_status=status;settings_demand=0;}
void sangui_google_fixture_settings_enable(void){popup_enabled=1;settings_demand=1;fixture_unlock=TRUE;}

#endif
static void wait_done(GoogleJobs*j,uint64_t id,GoogleJobInfo *info){
 for(int i=0;i<200;i++){assert(google_jobs_info(j,id,info)==0);if(info->phase==2)return;g_usleep(1000);}assert(!"worker did not finish");
}
int main(void){
 GoogleJobOps ops={fake_connect,fake_refresh,fake_read,fake_erase,fake_write};
 GoogleJobs*j=jobs_new_with(&ops);assert(j);GoogleJobRequest q={0};GoogleJobInfo info={0};
 q.kind=GOOGLE_JOB_EVENTS;q.scopes=1;strcpy(q.connection,"00112233445566778899aabbccddeeff");strcpy(q.source,"fixture");
 assert(!google_jobs_start(j,&q)&&!reads&&!refreshes);
 q.enabled=TRUE;q.demand=TRUE;for(int mask=4;mask<=15;mask++){if(mask==5||mask==7||mask==10||mask==11||mask==15)continue;q.scopes=mask;assert(!google_jobs_start(j,&q)&&!reads&&!refreshes);}q.scopes=1;uint64_t id=google_jobs_start(j,&q);assert(id);wait_done(j,id,&info);assert(info.status==0&&info.count==1&&reads==1&&refreshes==1);
 char out[64];assert(google_jobs_text(j,id,0,GOOGLE_JOB_TITLE,out,sizeof out)==(int)strlen("Inert event")&&!strcmp(out,"Inert event"));
 assert(google_jobs_text(j,id,-1,GOOGLE_JOB_CURSOR,out,sizeof out)==(int)strlen("fixture-cursor")&&!strcmp(out,"fixture-cursor"));
 int64_t facts[8];assert(google_jobs_facts(j,id,0,facts,8)==0&&facts[0]==1&&facts[2]>facts[1]);
 assert(!google_jobs_start(j,&q));assert(google_jobs_consume(j,id)==0);
 id=google_jobs_start(j,&q);assert(id);wait_done(j,id,&info);assert(info.status==0&&reads==2&&refreshes==1);assert(!google_jobs_consume(j,id));
 google_jobs_forget(j);id=google_jobs_start(j,&q);assert(id);wait_done(j,id,&info);assert(info.status==0&&reads==3&&refreshes==2);assert(!google_jobs_consume(j,id));
 g_atomic_int_set(&slow_read,1);id=google_jobs_start(j,&q);assert(id);google_jobs_cancel(j,id);wait_done(j,id,&info);assert(info.status==GOOGLE_PROVIDER_CANCELLED&&info.count==0);assert(!google_jobs_consume(j,id));g_atomic_int_set(&slow_read,0);
 char *root=g_dir_make_tmp("sangui-google-client-XXXXXX",NULL);assert(root);char *file=g_build_filename(root,"client.json",NULL),*link=g_build_filename(root,"link.json",NULL);
 assert(g_file_set_contents(file,"{\"installed\":{\"client_id\":\"123-fixture.apps.googleusercontent.com\",\"client_secret\":\"inert-secret\"}}",-1,NULL));assert(!symlink(file,link));
 q.kind=GOOGLE_JOB_CONNECT;q.explicit_action=FALSE;g_strlcpy(q.client_file,file,sizeof q.client_file);assert(!google_jobs_start(j,&q)&&!connects);
 q.explicit_action=TRUE;for(int mask=4;mask<=15;mask++){if(mask==5||mask==7||mask==10||mask==11||mask==15)continue;q.scopes=mask;assert(!google_jobs_start(j,&q)&&!connects);}q.scopes=1;g_strlcpy(q.client_file,link,sizeof q.client_file);id=google_jobs_start(j,&q);assert(id);wait_done(j,id,&info);assert(info.status==GOOGLE_PROVIDER_ERROR&&!connects);assert(!google_jobs_consume(j,id));
 g_strlcpy(q.client_file,file,sizeof q.client_file);id=google_jobs_start(j,&q);assert(id);wait_done(j,id,&info);assert(info.status==0&&connects==1&&info.scopes==1);assert(!google_jobs_consume(j,id));
 assert(!unlink(link)&&!unlink(file)&&!rmdir(root));g_free(link);g_free(file);g_free(root);
 q.kind=GOOGLE_JOB_DISCONNECT;q.demand=FALSE;q.explicit_action=FALSE;assert(!google_jobs_start(j,&q));q.explicit_action=TRUE;id=google_jobs_start(j,&q);assert(id);wait_done(j,id,&info);assert(info.status==0);assert(!google_jobs_consume(j,id));
 q.kind=GOOGLE_JOB_EVENTS;q.enabled=TRUE;q.demand=TRUE;q.explicit_action=FALSE;
 static const uint8_t payload[]="00112233445566778899aabbccddeeff\0fixture\0\0\0\0\0";
 assert(!sangui_shm_google_job_start((uint64_t)(uintptr_t)j,GOOGLE_JOB_EVENTS,1,16,payload,sizeof payload));
 assert(!sangui_shm_google_job_start((uint64_t)(uintptr_t)j,GOOGLE_JOB_EVENTS,1,3,payload,sizeof payload-1));
 id=sangui_shm_google_job_start((uint64_t)(uintptr_t)j,GOOGLE_JOB_EVENTS,1,3,payload,sizeof payload);assert(id);wait_done(j,id,&info);
 int32_t raw[6];assert(!sangui_shm_google_job_info((uint64_t)(uintptr_t)j,id,raw,6)&&raw[0]==2&&raw[2]==0&&raw[3]==1);
 assert(sangui_shm_google_job_text((uint64_t)(uintptr_t)j,id,0,GOOGLE_JOB_TITLE,(uint8_t*)out,sizeof out)==(int)strlen("Inert event"));
 assert(!sangui_shm_google_job_consume((uint64_t)(uintptr_t)j,id));
 #ifdef SANGUI_GOOGLE_BLOOD_FIXTURE
 int previous=reads;assert(sangui_google_read_fixture((uint64_t)(uintptr_t)j)==0&&reads==previous+1);puts("PASS: actual Blood read flow drives inert async native jobs and commits only complete pages");
 previous=reads;assert(sangui_google_popup_fixture()==0&&reads==previous+1&&catalog_reads==1);puts("PASS: popup demand starts bounded catalog/event read only after explicit synthetic opt-in");
 previous=catalog_reads;assert(sangui_google_settings_catalog_fixture()==0&&catalog_reads==previous+1&&settings_commits==1&&settings_status==0);puts("PASS: explicit Settings source refresh commits the actual Blood catalog without reading event content");
#endif
 #ifdef SANGUI_GOOGLE_BLOOD_FIXTURE
 fixture_unlock=TRUE;write_status=GOOGLE_PROVIDER_WRITE_CONFLICT;int prior_writes=writes;assert(sangui_google_write_fixture((uint64_t)(uintptr_t)j)==0&&writes==prior_writes+1);puts("PASS: actual Blood conditional write gate rejects stale and unconfirmed edits, conflict leaves local snapshot intact");
 prior_writes=writes;assert(sangui_google_editor_fixture()==0&&writes==prior_writes+6);puts("PASS: actual editor conditional create/edit/delete, no-change/stale no send, changed-field conflict draft and manual review without replay");writes=0;
 #endif
 fixture_unlock=FALSE;
 GoogleJobRequest write={.kind=GOOGLE_JOB_WRITE,.scopes=5,.enabled=TRUE,.demand=TRUE,.explicit_action=FALSE};strcpy(write.connection,q.connection);
 write.mutation=(GoogleMutation){.provider=1,.operation=2,.scopes=5,.kind=1,.fields=3,.enabled=TRUE,.confirmed=TRUE,.writable=TRUE,.source="fixture",.id="event",.revision="\"etag\"",.title="Meeting",.start="2026-12-28",.end="2026-12-29"};
 assert(!google_jobs_start(j,&write)&&!writes);write.explicit_action=TRUE;write.scopes=write.mutation.scopes=1;assert(!google_jobs_start(j,&write)&&!writes);write.scopes=write.mutation.scopes=5;write_status=GOOGLE_PROVIDER_WRITE_CONFLICT;
 id=google_jobs_start(j,&write);assert(id);wait_done(j,id,&info);assert(info.status==GOOGLE_PROVIDER_WRITE_CONFLICT&&writes==1);assert(!google_jobs_consume(j,id));
 write_status=0;write_cancel=1;id=google_jobs_start(j,&write);assert(id);wait_done(j,id,&info);assert(info.status==GOOGLE_PROVIDER_WRITE_UNCERTAIN&&writes==2);assert(!google_jobs_consume(j,id));puts("PASS: inert write worker requires explicit consent and reports conflict/uncertain cancellation without replay");
 google_jobs_close(j);puts("PASS: actual async job transport stays idle until demand, reuses only native access token, exposes bounded nonsecret rows, and clears session explicitly");
}
