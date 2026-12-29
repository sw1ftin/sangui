#include "../native/google_calendar_settings_ui.h"
#include "../native/google_calendar_settings.h"
#include <assert.h>
#include <string.h>
static GoogleCalendarConfig config={.enabled=true,.connected=true,.scopes=3,.connection="00112233445566778899aabbccddeeff"};
static int saves,fail;
int cfg_google_calendar_read(GoogleCalendarConfig *out){*out=config;return 0;}
int cfg_google_calendar_write(const GoogleCalendarConfig *v){if(fail)return -1;config=*v;saves++;return 0;}
gboolean google_http_available(void){return TRUE;}
gboolean google_secret_available(void){return TRUE;}
int google_provider_connection_id(char id[33]){(void)id;assert(!"unexpected identity generation");return -1;}
GoogleJobs *google_jobs_new(void){assert(!"unexpected native OAuth job");return NULL;}
void google_jobs_close(GoogleJobs*j){assert(!j);}
void google_jobs_forget(GoogleJobs*j){assert(!j);}
uint64_t google_jobs_start(GoogleJobs*j,const GoogleJobRequest*r){(void)j;(void)r;assert(!"unexpected native OAuth job");return 0;}
int google_jobs_info(GoogleJobs*j,uint64_t i,GoogleJobInfo*out){(void)j;(void)i;(void)out;return -1;}
void google_jobs_cancel(GoogleJobs*j,uint64_t i){(void)j;(void)i;assert(!"unexpected native OAuth job");}
int google_jobs_consume(GoogleJobs*j,uint64_t i){(void)j;(void)i;return -1;}
int main(void){
 GoogleSettingsUi*u=google_settings_ui_new();assert(u&&!google_settings_ui_demand(u)&&google_settings_ui_enabled(u,398));
 assert(!google_settings_ui_enabled(u,396)&&google_settings_ui_options(396)==1);
 uint64_t old_revision=google_settings_ui_revision(u);assert(old_revision&&!google_settings_ui_action_current(u,398,1,old_revision));assert(google_settings_ui_revision(u)!=old_revision);uint64_t generation=google_settings_ui_demand(u);assert(generation&&!google_settings_ui_enabled(u,396));
 static const uint8_t calendar[]="a\0Personal\0b\0Work",tasks[]="x\0Tasks";
 assert(!google_settings_ui_catalog_commit(u,generation,1,calendar,sizeof calendar));
 assert(google_settings_ui_catalog_commit(u,generation,1,calendar,sizeof calendar)<0);
 assert(google_settings_ui_options(396)==1);
 assert(!google_settings_ui_catalog_commit(u,generation,2,tasks,sizeof tasks));
 uint64_t loading_revision=google_settings_ui_revision(u);google_settings_ui_catalog_finish(u,generation,0);assert(google_settings_ui_revision(u)!=loading_revision);assert(google_settings_ui_action_current(u,396,2,loading_revision)<0&&!config.calendar[0]&&!saves);
 assert(!google_settings_ui_demand(u)&&google_settings_ui_enabled(u,396)&&google_settings_ui_options(396)==3);
 assert(!strcmp(google_settings_ui_label(396,2),"Work"));
 fail=1;assert(google_settings_ui_action(u,396,2)<0&&!config.calendar[0]);fail=0;
 assert(!google_settings_ui_action_current(u,396,2,google_settings_ui_revision(u))&&!strcmp(config.calendar,"b")&&google_settings_ui_value(u,396)==2&&saves==1);
 assert(!google_settings_ui_action(u,397,1)&&!strcmp(config.tasks,"x"));
 assert(!google_settings_ui_action(u,398,1));uint64_t missing=google_settings_ui_demand(u);
 static const uint8_t absent[]="a\0Personal";assert(!google_settings_ui_catalog_commit(u,missing,1,absent,sizeof absent));assert(!google_settings_ui_catalog_commit(u,missing,2,tasks,sizeof tasks));google_settings_ui_catalog_finish(u,missing,0);
 int before=saves;assert(google_settings_ui_value(u,396)==1&&google_settings_ui_options(396)==3);
 assert(!strcmp(google_settings_ui_label(396,0),"Automatic")&&!strcmp(google_settings_ui_label(396,1),"Saved source unavailable"));
 assert(!google_settings_ui_option_enabled(396,1)&&google_settings_ui_option_enabled(396,0)&&google_settings_ui_option_enabled(396,2));
 assert(google_settings_ui_action(u,396,1)<0&&saves==before&&!strcmp(config.calendar,"b"));
 assert(!google_settings_ui_action(u,396,0)&&!config.calendar[0]&&saves==before+1);
 assert(!google_settings_ui_action(u,398,1));uint64_t later=google_settings_ui_demand(u);assert(later!=generation);
 assert(!google_settings_ui_action(u,390,0)&&!config.enabled&&!google_settings_ui_demand(u));
 assert(google_settings_ui_catalog_commit(u,later,1,calendar,sizeof calendar)<0&&!google_settings_ui_enabled(u,396));
 uint64_t stale=google_settings_ui_revision(u);int after=saves;config.enabled=true;config.scopes=3;strcpy(config.connection,"ffeeddccbbaa99887766554433221100");strcpy(config.calendar,"new-source");
 assert(google_settings_ui_action_current(u,390,0,stale)<0&&config.enabled&&!strcmp(config.calendar,"new-source")&&saves==after&&google_settings_ui_revision(u)!=stale);
 assert(!google_settings_ui_demand(u)&&!google_settings_ui_enabled(u,396)&&google_settings_ui_value(u,396)==1);
 uint64_t fresh=google_settings_ui_revision(u);assert(!google_settings_ui_action_current(u,398,1,fresh));uint64_t pending=google_settings_ui_demand(u);config.enabled=false;
 assert(google_settings_ui_catalog_commit(u,pending,1,calendar,sizeof calendar)<0&&!google_settings_ui_demand(u)&&!config.enabled&&saves==after);
 google_settings_ui_free(u);g_print("PASS: Settings source refresh is explicit, stages all pages before display, stores exact selection, disables stale callbacks\n");
}
