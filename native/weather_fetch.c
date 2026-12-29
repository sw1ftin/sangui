#define _POSIX_C_SOURCE 200809L
#include "weather_fetch.h"
#include <gio/gio.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>

#define WEATHER_RESPONSE_MAX 32768U
#define WEATHER_URL_MAX 1024U
#define WEATHER_CURL "/usr/bin/curl"
static const char forecast_prefix[]="https://api.open-meteo.com/v1/forecast?";
static const char search_prefix[]="https://geocoding-api.open-meteo.com/v1/search?";
struct job {uint64_t token,epoch;char*url,*exe;};
// All control state belongs to the shell's main GLib context. The worker
// reads a bounded pipe; it never touches configuration or retained results.
static uint64_t epoch,revision,result_token;
static GCancellable*cancel;
static bool running;
static GBytes*result;

static bool safe_url(const uint8_t*u,uint64_t n){
 if(!u||n==0||n>WEATHER_URL_MAX||memchr(u,0,(size_t)n))return false;
 size_t f=sizeof forecast_prefix-1,q=sizeof search_prefix-1;
 if(!((n>f&&!memcmp(u,forecast_prefix,f))||(n>q&&!memcmp(u,search_prefix,q))))return false;
 for(uint64_t i=0;i<n;i++){
   unsigned c=u[i];if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||strchr(":/?&=,.-_%~",(int)c))continue;
   return false;
 }
 return true;
}
static void free_job(gpointer data){struct job*j=data;g_free(j->url);g_free(j->exe);g_free(j);}
static void clear_result(void){g_clear_pointer(&result,g_bytes_unref);result_token=0;}
static void work(GTask*t,gpointer source,gpointer data,GCancellable*c){
 (void)source;struct job*j=data;
 if(g_cancellable_is_cancelled(c)){g_task_return_pointer(t,NULL,NULL);return;}
 const char*argv[]={j->exe,"-q","--silent","--show-error","--fail","--proto","=https","--proto-redir","=https","--connect-timeout","4","--max-time","8","--max-filesize","32768","--user-agent","Sangui weather","--url",j->url,NULL};
 GSubprocess*p=g_subprocess_newv(argv,G_SUBPROCESS_FLAGS_STDOUT_PIPE|G_SUBPROCESS_FLAGS_STDERR_SILENCE,NULL);
 if(!p){g_task_return_pointer(t,NULL,NULL);return;}
 GByteArray*b=g_byte_array_new();GInputStream*stream=g_subprocess_get_stdout_pipe(p);uint8_t buf[4096];gssize n;
 while((n=g_input_stream_read(stream,buf,sizeof buf,c,NULL))>0){
   if((size_t)n>WEATHER_RESPONSE_MAX-b->len){n=-1;break;}
   g_byte_array_append(b,buf,(guint)n);
 }
 if(n<0||g_cancellable_is_cancelled(c))g_subprocess_force_exit(p);
 bool waited=g_subprocess_wait(p,NULL,NULL);bool success=waited&&g_subprocess_get_successful(p);g_object_unref(p);
 if(n<0||!success||g_cancellable_is_cancelled(c)||!b->len||memchr(b->data,0,b->len)||!g_utf8_validate((const char*)b->data,b->len,NULL)){
   g_byte_array_unref(b);g_task_return_pointer(t,NULL,NULL);return;
 }
 g_task_return_pointer(t,g_byte_array_free_to_bytes(b),(GDestroyNotify)g_bytes_unref);
}
static void complete(GObject*source,GAsyncResult*r,gpointer user){
 (void)source;(void)user;GTask*t=G_TASK(r);struct job*j=g_task_get_task_data(t);
 GBytes*bytes=g_task_propagate_pointer(t,NULL);running=false;g_clear_object(&cancel);
 if(j->epoch==epoch){clear_result();result_token=j->token;result=bytes;bytes=NULL;}
 if(bytes)g_bytes_unref(bytes);revision++;
}
static int32_t start(uint64_t token,const uint8_t*url,uint64_t len,const char*exe){
 if(!token||!safe_url(url,len)||!exe||access(exe,X_OK))return -1;
 if(running)return -2;
 clear_result();running=true;cancel=g_cancellable_new();
 struct job*j=g_new0(struct job,1);j->token=token;j->epoch=epoch;j->url=g_strndup((const char*)url,(gsize)len);j->exe=g_strdup(exe);
 GTask*t=g_task_new(NULL,cancel,complete,NULL);g_task_set_check_cancellable(t,FALSE);g_task_set_task_data(t,j,free_job);g_task_run_in_thread(t,work);g_object_unref(t);return 0;
}
int32_t sangui_shm_weather_fetch_available(void){return access(WEATHER_CURL,X_OK)==0;}
int32_t sangui_shm_weather_fetch_start(uint64_t token,const uint8_t*url,uint64_t len){return start(token,url,len,WEATHER_CURL);}
void sangui_shm_weather_fetch_cancel(void){epoch++;clear_result();if(cancel)g_cancellable_cancel(cancel);revision++;}
int32_t sangui_shm_weather_fetch_busy(void){return running;}
uint64_t sangui_shm_weather_fetch_revision(void){return revision;}
uint64_t sangui_shm_weather_fetch_token(void){return result_token;}
int32_t sangui_shm_weather_fetch_read(uint64_t token,uint8_t*out,uint64_t len){
 if(!token||token!=result_token)return -1;
 if(!result){clear_result();return -1;}
 gsize n=0;const void*bytes=g_bytes_get_data(result,&n);
 if(!out||n>len)return -1;
 memcpy(out,bytes,n);clear_result();return (int32_t)n;
}
#ifdef SANGUI_WEATHER_TEST
int32_t sangui_shm_weather_fetch_fixture(uint64_t token,const uint8_t*url,uint64_t len,const char*exe){return start(token,url,len,exe);}
#endif
