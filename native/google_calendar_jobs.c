#define _GNU_SOURCE
#include "google_calendar_jobs.h"
#include "google_calendar_http.h"
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>

typedef struct {
 int (*connect)(gboolean,const GoogleOAuthClient*,const char*,int,GCancellable*,GoogleProviderSession*,GoogleProviderResult*);
 int (*refresh)(gboolean,const char*,int,gboolean,GCancellable*,GoogleProviderSession*,GoogleProviderResult*);
 int (*read)(gboolean,gboolean,const GoogleProviderSession*,int,const char*,const char*,const char*,const char*,const char*,GCancellable*,GooglePage*,GoogleSourcePage*,GoogleProviderResult*);
 int (*erase)(const char*,gboolean,GCancellable*);
 int (*write)(const char*,const GoogleProviderSession*,const GoogleMutation*,GCancellable*,GoogleProviderResult*);
} GoogleJobOps;
struct GoogleJobs {
 GMutex mutex;gatomicrefcount refs;GoogleJobOps ops;gboolean disposed,forget;uint64_t id;GCancellable *cancel;
 GoogleProviderSession session;GoogleJobInfo info;GooglePage rows;GoogleSourcePage sources;
};
typedef struct {GoogleJobs *owner;GoogleJobRequest request;uint64_t id;GCancellable *cancel;} Work;
static void jobs_wipe(void *p,size_t n){volatile uint8_t*q=p;while(n--)*q++=0;}
static void jobs_release(GoogleJobs *j){
 if(!g_atomic_ref_count_dec(&j->refs))return;
 google_provider_session_clear(&j->session);google_page_clear(&j->rows);google_sources_clear(&j->sources);
 g_clear_object(&j->cancel);g_mutex_clear(&j->mutex);g_free(j);
}
static GoogleJobs *jobs_new_with(const GoogleJobOps *ops){
 if(!ops||!ops->connect||!ops->refresh||!ops->read||!ops->erase||!ops->write)return NULL;
 GoogleJobs*j=g_new0(GoogleJobs,1);g_mutex_init(&j->mutex);g_atomic_ref_count_init(&j->refs);j->ops=*ops;return j;
}
GoogleJobs *google_jobs_new(void){
 const GoogleJobOps ops={google_provider_connect,google_provider_refresh,google_provider_read,google_secret_erase,google_provider_write};return jobs_new_with(&ops);
}
static gboolean valid_connection(const char *id){
 if(!id||strlen(id)!=32)return FALSE;for(size_t i=0;i<32;i++)if(!g_ascii_isdigit(id[i])&&(id[i]<'a'||id[i]>'f'))return FALSE;return TRUE;
}
static gboolean valid_scope(int s){return s>0&&(s&15)==s&&(s&3)&&(!(s&4)||(s&1))&&(!(s&8)||(s&2));}
static gboolean request_valid(const GoogleJobRequest *r){
 if(!r||r->kind<GOOGLE_JOB_CONNECT||r->kind>GOOGLE_JOB_WRITE||
 !memchr(r->connection,0,sizeof r->connection)||!valid_connection(r->connection)||
 !memchr(r->source,0,sizeof r->source)||!memchr(r->page,0,sizeof r->page)||!memchr(r->cursor,0,sizeof r->cursor)||
 !memchr(r->min,0,sizeof r->min)||!memchr(r->max,0,sizeof r->max)||!memchr(r->client_file,0,sizeof r->client_file))return FALSE;
 if(r->kind==GOOGLE_JOB_DISCONNECT)return r->explicit_action;
 if(!r->enabled||!valid_scope(r->scopes))return FALSE;
 if(r->kind==GOOGLE_JOB_WRITE){
  const GoogleMutation*m=&r->mutation;GoogleMutationRequest req={0};
  gboolean valid=r->explicit_action&&r->demand&&r->scopes==m->scopes&&m->enabled&&m->confirmed&&!r->source[0]&&!r->page[0]&&!r->cursor[0]&&!r->min[0]&&!r->max[0]&&!r->client_file[0]&&google_mutation_request(m,&req)==0;
  google_mutation_request_clear(&req);return valid;
 }
 if(r->kind==GOOGLE_JOB_CONNECT)return r->explicit_action&&r->client_file[0]=='/'&&valid_scope(r->scopes);
 if(!r->demand||r->client_file[0])return FALSE;
 gboolean tasks=r->kind==GOOGLE_JOB_TASK_LISTS||r->kind==GOOGLE_JOB_TASKS;
 gboolean list=r->kind==GOOGLE_JOB_CALENDARS||r->kind==GOOGLE_JOB_TASK_LISTS;
 if(!(r->scopes&(tasks?2:1)))return FALSE;
 if(r->unlock&&!r->explicit_action)return FALSE;
 return list?!r->source[0]&&!r->cursor[0]&&!r->min[0]&&!r->max[0]:r->source[0]!=0;
}
static int read_client(const char *path,GoogleOAuthClient *client){
 int fd=open(path,O_RDONLY|O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK);if(fd<0)return -1;
 struct stat st;int result=-1;uint8_t *data=NULL;size_t length=0;
 if(fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_uid!=getuid()||st.st_size<=0||st.st_size>32768)goto done;
 length=(size_t)st.st_size;data=g_malloc(length);size_t pos=0;
 while(pos<length){ssize_t n=read(fd,data+pos,length-pos);if(n<0&&errno==EINTR)continue;if(n<=0)goto done;pos+=(size_t)n;}
 uint8_t extra;ssize_t n;do{n=read(fd,&extra,1);}while(n<0&&errno==EINTR);if(n!=0)goto done;
 result=google_oauth_client_parse(data,length,client);
 done:close(fd);if(data){jobs_wipe(data,length);g_free(data);}return result;
}
static const char *opt(const char *s){return s&&*s?s:NULL;}
static gpointer run_job(gpointer data){
 Work*w=data;GoogleJobs*j=w->owner;GoogleJobRequest*r=&w->request;GoogleProviderResult result={.status=GOOGLE_PROVIDER_ERROR};GooglePage rows={0};GoogleSourcePage sources={0};gboolean write_started=FALSE;
 if(g_cancellable_is_cancelled(w->cancel))result.status=GOOGLE_PROVIDER_CANCELLED;
 else if(r->kind==GOOGLE_JOB_CONNECT){
  GoogleOAuthClient client={0};
  if(read_client(r->client_file,&client)==0)j->ops.connect(TRUE,&client,r->connection,r->scopes,w->cancel,&j->session,&result);
  google_oauth_client_clear(&client);
 }else if(r->kind==GOOGLE_JOB_DISCONNECT){
  int status=j->ops.erase(r->connection,TRUE,w->cancel);google_provider_session_clear(&j->session);
  result.status=status==GOOGLE_SECRET_OK||status==GOOGLE_SECRET_MISSING?GOOGLE_PROVIDER_OK:status==GOOGLE_SECRET_CANCELLED?GOOGLE_PROVIDER_CANCELLED:GOOGLE_PROVIDER_KEYRING;
 }else if(r->kind==GOOGLE_JOB_WRITE){
  int scope=r->mutation.provider==1?5:10;
  if(strcmp(j->session.connection,r->connection)||j->session.expires_at<=g_get_monotonic_time()+15*G_USEC_PER_SEC||!j->session.token.access[0]||!valid_scope(j->session.token.scopes)||(j->session.token.scopes&scope)!=scope)
   j->ops.refresh(TRUE,r->connection,scope,r->unlock,w->cancel,&j->session,&result);
  else result.status=GOOGLE_PROVIDER_OK;
  if(result.status==GOOGLE_PROVIDER_OK&&!g_cancellable_is_cancelled(w->cancel)){write_started=TRUE;j->ops.write(r->connection,&j->session,&r->mutation,w->cancel,&result);}
 }else{
  int op=r->kind-GOOGLE_JOB_CALENDARS+GOOGLE_HTTP_CALENDAR_LIST;
  int scope=op<=GOOGLE_HTTP_EVENTS?1:2;
  if(strcmp(j->session.connection,r->connection)||j->session.expires_at<=g_get_monotonic_time()+15*G_USEC_PER_SEC||!j->session.token.access[0]||!valid_scope(j->session.token.scopes)||!(j->session.token.scopes&scope)){
   j->ops.refresh(TRUE,r->connection,scope,r->unlock,w->cancel,&j->session,&result);
  }else result.status=GOOGLE_PROVIDER_OK;
  if(result.status==GOOGLE_PROVIDER_OK){
   gboolean list=op==GOOGLE_HTTP_CALENDAR_LIST||op==GOOGLE_HTTP_TASK_LIST;
   j->ops.read(TRUE,TRUE,&j->session,op,opt(r->source),opt(r->page),opt(r->cursor),opt(r->min),opt(r->max),w->cancel,list?NULL:&rows,list?&sources:NULL,&result);
  }
 }
 g_mutex_lock(&j->mutex);
 if(j->disposed||j->forget||g_cancellable_is_cancelled(w->cancel)){
  google_provider_session_clear(&j->session);google_page_clear(&rows);google_sources_clear(&sources);
  result.status=write_started?GOOGLE_PROVIDER_WRITE_UNCERTAIN:GOOGLE_PROVIDER_CANCELLED;result.retry_after=0;
 }
 j->rows=rows;j->sources=sources;j->forget=FALSE;j->info.phase=2;j->info.status=result.status;j->info.retry_after=result.retry_after;
 j->info.count=rows.rows?(int)rows.rows->len:sources.rows?(int)sources.rows->len:0;j->info.scopes=j->session.token.scopes;
 g_clear_object(&j->cancel);g_mutex_unlock(&j->mutex);
 g_object_unref(w->cancel);jobs_wipe(w,sizeof *w);g_free(w);jobs_release(j);return NULL;
}
uint64_t google_jobs_start(GoogleJobs *j,const GoogleJobRequest*r){
 if(!j||!request_valid(r))return 0;g_mutex_lock(&j->mutex);
 if(j->disposed||j->info.phase||j->id==UINT64_MAX){g_mutex_unlock(&j->mutex);return 0;}
 uint64_t id=++j->id;Work*w=g_new0(Work,1);w->owner=j;w->id=id;w->request=*r;w->cancel=g_cancellable_new();
 j->cancel=g_object_ref(w->cancel);j->info=(GoogleJobInfo){.phase=1,.kind=r->kind};g_atomic_ref_count_inc(&j->refs);
 GThread*t=g_thread_try_new("sangui-google",run_job,w,NULL);
 if(t)g_thread_unref(t);else{g_clear_object(&j->cancel);g_object_unref(w->cancel);jobs_wipe(w,sizeof *w);g_free(w);j->info=(GoogleJobInfo){0};jobs_release(j);id=0;}
 g_mutex_unlock(&j->mutex);return id;
}
int google_jobs_info(GoogleJobs*j,uint64_t id,GoogleJobInfo*info){
 if(!j||!info||!id)return -1;g_mutex_lock(&j->mutex);int rc=-1;
 if(id==j->id&&j->info.phase&&!j->disposed){*info=j->info;rc=0;}g_mutex_unlock(&j->mutex);return rc;
}
static void cancel_ref(GCancellable *cancel){if(cancel){g_cancellable_cancel(cancel);g_object_unref(cancel);}}
void google_jobs_cancel(GoogleJobs*j,uint64_t id){
 if(!j||!id)return;g_mutex_lock(&j->mutex);GCancellable *cancel=id==j->id&&j->cancel?g_object_ref(j->cancel):NULL;g_mutex_unlock(&j->mutex);cancel_ref(cancel);
}
void google_jobs_forget(GoogleJobs*j){
 if(!j)return;GCancellable *cancel=NULL;g_mutex_lock(&j->mutex);
 if(j->info.phase==1){j->forget=TRUE;if(j->cancel)cancel=g_object_ref(j->cancel);}
 else{google_provider_session_clear(&j->session);google_page_clear(&j->rows);google_sources_clear(&j->sources);j->info=(GoogleJobInfo){0};}
 g_mutex_unlock(&j->mutex);cancel_ref(cancel);
}
void google_jobs_close(GoogleJobs*j){
 if(!j)return;g_mutex_lock(&j->mutex);j->disposed=TRUE;GCancellable *cancel=j->cancel?g_object_ref(j->cancel):NULL;g_mutex_unlock(&j->mutex);cancel_ref(cancel);jobs_release(j);
}
int google_jobs_consume(GoogleJobs*j,uint64_t id){
 if(!j||!id)return -1;g_mutex_lock(&j->mutex);int rc=-1;
 if(id==j->id&&j->info.phase==2&&!j->disposed){google_page_clear(&j->rows);google_sources_clear(&j->sources);j->info=(GoogleJobInfo){0};rc=0;}
 g_mutex_unlock(&j->mutex);return rc;
}
static gboolean result_valid(GoogleJobs*j,uint64_t id){return id&&id==j->id&&j->info.phase==2&&j->info.status==GOOGLE_PROVIDER_OK&&!j->disposed;}
static const char *result_text(GoogleJobs*j,int row,int field){
 if(row<0){if(field==GOOGLE_JOB_NEXT)return j->rows.rows?j->rows.next:j->sources.next;if(field==GOOGLE_JOB_CURSOR)return j->rows.cursor;return NULL;}
 if(row>=j->info.count)return NULL;
 if(j->rows.rows){GoogleRecord*r=g_ptr_array_index(j->rows.rows,row);return field==GOOGLE_JOB_ID?r->id:field==GOOGLE_JOB_REVISION?r->revision:field==GOOGLE_JOB_TITLE?r->title:field==GOOGLE_JOB_SERIES?r->series:field==GOOGLE_JOB_PARENT?r->parent:NULL;}
 if(j->sources.rows){GoogleSource*s=g_ptr_array_index(j->sources.rows,row);return field==GOOGLE_JOB_ID?s->id:field==GOOGLE_JOB_TITLE?s->label:NULL;}return NULL;
}
int google_jobs_text(GoogleJobs*j,uint64_t id,int row,int field,char*out,size_t cap){
 if(!j||!out||!cap)return -1;out[0]=0;g_mutex_lock(&j->mutex);int rc=-1;
 if(result_valid(j,id)){const char*s=result_text(j,row,field);if(s&&strlen(s)<cap){size_t n=strlen(s);memcpy(out,s,n+1);rc=(int)n;}}
 g_mutex_unlock(&j->mutex);return rc;
}
int google_jobs_facts(GoogleJobs*j,uint64_t id,int row,int64_t*out,size_t count){
 if(!j||!out||count<8)return -1;g_mutex_lock(&j->mutex);int rc=-1;
 if(result_valid(j,id)&&row>=0&&row<j->info.count){
  memset(out,0,8*sizeof *out);
  if(j->rows.rows){GoogleRecord*r=g_ptr_array_index(j->rows.rows,row);out[0]=r->kind;out[1]=r->start;out[2]=r->end;out[3]=r->updated;out[4]=r->original_kind;out[5]=r->original_start;out[6]=(r->completed?1:0)|(r->deleted?2:0)|(r->editable?4:0);rc=0;}
  else if(j->sources.rows){GoogleSource*s=g_ptr_array_index(j->sources.rows,row);out[0]=s->readable;out[1]=s->writable;out[2]=s->primary;rc=0;}
 }
 g_mutex_unlock(&j->mutex);return rc;
}
