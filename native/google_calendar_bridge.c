#include "google_calendar_jobs.h"
#include "google_calendar_http.h"
#include <string.h>
#include <stdint.h>
static GoogleJobs *jobs(uint64_t handle){return (GoogleJobs*)(uintptr_t)handle;}
int32_t sangui_shm_google_capability(void){return google_http_available()&&google_secret_available()?1:0;}
int32_t sangui_shm_google_connection_id(uint8_t*out,uint64_t cap){
 if(!out||cap<33)return -1;char id[33];if(google_provider_connection_id(id))return -1;memcpy(out,id,33);return 32;
}
uint64_t sangui_shm_google_jobs_new(void){return (uint64_t)(uintptr_t)google_jobs_new();}
void sangui_shm_google_jobs_close(uint64_t h){google_jobs_close(jobs(h));}
void sangui_shm_google_jobs_forget(uint64_t h){google_jobs_forget(jobs(h));}
static gboolean field(const uint8_t *data,size_t length,size_t *at,char *out,size_t cap){
 if(*at>=length)return FALSE;const uint8_t *start=data+*at,*end=memchr(start,0,length-*at);
 if(!end||(size_t)(end-start)>=cap)return FALSE;size_t n=(size_t)(end-start);memcpy(out,start,n);out[n]=0;*at+=n+1;return TRUE;
}
uint64_t sangui_shm_google_job_start(uint64_t h,int32_t kind,int32_t scopes,int32_t flags,const uint8_t *data,uint64_t length){
 if(!h||!data||!length||length>sizeof(GoogleJobRequest)||flags<0||(flags&15)!=flags)return 0;
 GoogleJobRequest r={.kind=kind,.scopes=scopes,.enabled=!!(flags&1),.demand=!!(flags&2),.explicit_action=!!(flags&4),.unlock=!!(flags&8)};
 size_t at=0;if(!field(data,length,&at,r.connection,sizeof r.connection)||!field(data,length,&at,r.source,sizeof r.source)||
 !field(data,length,&at,r.page,sizeof r.page)||!field(data,length,&at,r.cursor,sizeof r.cursor)||!field(data,length,&at,r.min,sizeof r.min)||
 !field(data,length,&at,r.max,sizeof r.max)||!field(data,length,&at,r.client_file,sizeof r.client_file)||at!=length)return 0;
 return google_jobs_start(jobs(h),&r);
}
int32_t sangui_shm_google_job_info(uint64_t h,uint64_t id,int32_t *out,uint64_t count){
 if(!h||!out||count<6)return -1;GoogleJobInfo info={0};
 if(google_jobs_info(jobs(h),id,&info))return -1;
 out[0]=info.phase;out[1]=info.kind;out[2]=info.status;out[3]=info.count;out[4]=info.scopes;out[5]=(int32_t)info.retry_after;return 0;
}
void sangui_shm_google_job_cancel(uint64_t h,uint64_t id){google_jobs_cancel(jobs(h),id);}
int32_t sangui_shm_google_job_consume(uint64_t h,uint64_t id){return google_jobs_consume(jobs(h),id);}
int32_t sangui_shm_google_job_text(uint64_t h,uint64_t id,int32_t row,int32_t field_id,uint8_t*out,uint64_t cap){
 if(!h||cap>4096)return -1;return google_jobs_text(jobs(h),id,row,field_id,(char*)out,cap);
}
int32_t sangui_shm_google_job_facts(uint64_t h,uint64_t id,int32_t row,int64_t*out,uint64_t count){
 if(!h||count!=8)return -1;return google_jobs_facts(jobs(h),id,row,out,count);
}

uint64_t sangui_shm_google_mutation_start(uint64_t h,int32_t scopes,int32_t flags,int32_t operation,int32_t kind,int32_t completed,int32_t fields,const uint8_t*data,uint64_t length){
 if(!h||!data||!length||length>4096||flags<0||(flags&31)!=flags||completed<0||completed>1||fields<0||fields>7)return 0;
 GoogleJobRequest r={.kind=GOOGLE_JOB_WRITE,.scopes=scopes,.enabled=!!(flags&1),.demand=!!(flags&2),.explicit_action=!!(flags&4),.unlock=!!(flags&8)};
 GoogleMutation*m=&r.mutation;m->scopes=scopes;m->enabled=r.enabled;m->confirmed=r.explicit_action;m->writable=!!(flags&16);m->operation=operation;m->kind=kind;m->completed=completed;m->fields=fields;
 size_t at=0;if(!field(data,length,&at,r.connection,sizeof r.connection)||!field(data,length,&at,m->source,sizeof m->source)||!field(data,length,&at,m->id,sizeof m->id)||!field(data,length,&at,m->revision,sizeof m->revision)||!field(data,length,&at,m->title,sizeof m->title)||!field(data,length,&at,m->start,sizeof m->start)||!field(data,length,&at,m->end,sizeof m->end)||!field(data,length,&at,m->creation_id,sizeof m->creation_id)||at>=length)return 0;
 if(length-at!=2||data[at+1]!=0||(data[at]!='1'&&data[at]!='2'))return 0;m->provider=data[at]-'0';return google_jobs_start(jobs(h),&r);
}
