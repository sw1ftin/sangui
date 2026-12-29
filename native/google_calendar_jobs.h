#ifndef SANGUI_GOOGLE_CALENDAR_JOBS_H
#define SANGUI_GOOGLE_CALENDAR_JOBS_H
#include "google_calendar_provider.h"
#include "google_calendar_write.h"
enum {GOOGLE_JOB_CONNECT=1,GOOGLE_JOB_DISCONNECT,GOOGLE_JOB_CALENDARS,GOOGLE_JOB_EVENTS,GOOGLE_JOB_TASK_LISTS,GOOGLE_JOB_TASKS,GOOGLE_JOB_WRITE};
enum {GOOGLE_JOB_ID=1,GOOGLE_JOB_REVISION,GOOGLE_JOB_TITLE,GOOGLE_JOB_SERIES,GOOGLE_JOB_NEXT,GOOGLE_JOB_CURSOR,GOOGLE_JOB_PARENT};
typedef struct GoogleJobs GoogleJobs;
typedef struct {
 int kind,scopes;gboolean enabled,demand,explicit_action,unlock;
 char connection[33],source[513],page[2049],cursor[2049],min[65],max[65],client_file[4096];
 GoogleMutation mutation;
} GoogleJobRequest;
typedef struct {int phase,kind,status,count,scopes;uint32_t retry_after;} GoogleJobInfo;
GoogleJobs *google_jobs_new(void);
void google_jobs_close(GoogleJobs *jobs);
void google_jobs_forget(GoogleJobs *jobs);
uint64_t google_jobs_start(GoogleJobs *jobs,const GoogleJobRequest *request);
int google_jobs_info(GoogleJobs *jobs,uint64_t id,GoogleJobInfo *info);
void google_jobs_cancel(GoogleJobs *jobs,uint64_t id);
int google_jobs_consume(GoogleJobs *jobs,uint64_t id);
int google_jobs_text(GoogleJobs *jobs,uint64_t id,int row,int field,char *out,size_t cap);
int google_jobs_facts(GoogleJobs *jobs,uint64_t id,int row,int64_t *out,size_t count);
#endif
