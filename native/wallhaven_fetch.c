#define _POSIX_C_SOURCE 200809L
#include "wallhaven_fetch.h"
#include "wallhaven_store.h"
#include <gio/gio.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>

#define SEARCH_MAX (128U*1024)
#define THUMB_MAX (2U*1024*1024)
#define IMAGE_MAX (32U*1024*1024)
#define WALLHAVEN_CURL "/usr/bin/curl"
static bool id_valid(const char *id){for(int i=0;i<6;i++)if(!((id[i]>='a'&&id[i]<='z')||(id[i]>='0'&&id[i]<='9')))return false;return true;}
int wallhaven_url_kind(const char *url){
 if(!url||strlen(url)>1024)return 0;
 if(g_regex_match_simple("\\Ahttps://wallhaven\\.cc/api/v1/search\\?purity=100&categories=111&sorting=(relevance|date_added|favorites|toplist)&order=desc&page=[1-5]&q=([a-zA-Z0-9._~-]|%[0-9A-F]{2})*\\z",url,0,0))return 1;
 const char *thumb="https://th.wallhaven.cc/lg/",*full="https://w.wallhaven.cc/full/";
 bool image=g_str_has_prefix(url,full);if(!image&&!g_str_has_prefix(url,thumb))return 0;
 const char*p=url+strlen(image?full:thumb);size_t n=strlen(p);if(n!=(image?23U:13U)||p[2]!='/')return 0;
 const char*id=p+3;if(image){if(memcmp(id,"wallhaven-",10))return 0;id+=10;}
 if(!id_valid(id)||p[0]!=id[0]||p[1]!=id[1])return 0;
 if(strcmp(id+6,".jpg")&&(!image||strcmp(id+6,".png")))return 0;
 return image?3:2;
}
struct wallhaven_fetch {unsigned refs;bool closed,running;uint64_t epoch,revision,result_serial;GCancellable *cancel;GBytes *result;gint64 starts[40];unsigned next_start,count;};
struct fetch_job {struct wallhaven_fetch*owner;uint64_t epoch,serial;int kind,width,height;bool raw;char*url,*exe,*root;};
static void unref(struct wallhaven_fetch*f){if(--f->refs)return;g_clear_pointer(&f->result,g_bytes_unref);g_clear_object(&f->cancel);g_free(f);}
struct wallhaven_fetch *wallhaven_fetch_new(void){struct wallhaven_fetch*f=g_new0(struct wallhaven_fetch,1);f->refs=1;return f;}
static void clear(struct wallhaven_fetch*f){g_clear_pointer(&f->result,g_bytes_unref);f->result_serial=0;}
void wallhaven_fetch_cancel(struct wallhaven_fetch*f){if(!f)return;f->epoch++;clear(f);if(f->cancel)g_cancellable_cancel(f->cancel);f->revision++;}
void wallhaven_fetch_free(struct wallhaven_fetch*f){if(!f||f->closed)return;f->closed=true;wallhaven_fetch_cancel(f);unref(f);}
static void free_job(gpointer data){struct fetch_job*j=data;g_free(j->url);g_free(j->exe);g_free(j->root);g_free(j);}
static void fetch_work(GTask*t,gpointer source,gpointer data,GCancellable*c){
 (void)source;struct fetch_job*j=data;size_t max=j->kind==1?SEARCH_MAX:j->kind==2?THUMB_MAX:IMAGE_MAX;
 if(g_cancellable_is_cancelled(c)){g_task_return_pointer(t,NULL,NULL);return;}
 char*limit=g_strdup_printf("%zu",max);
 const char*argv[]={j->exe,"-q","--silent","--show-error","--fail","--proto","=https","--proto-redir","=https","--connect-timeout","4","--max-time",j->kind==3?"20":"8","--max-filesize",limit,"--user-agent","Sangui wallpapers","--url",j->url,NULL};
 GSubprocess*p=g_subprocess_newv(argv,G_SUBPROCESS_FLAGS_STDOUT_PIPE|G_SUBPROCESS_FLAGS_STDERR_SILENCE,NULL);g_free(limit);
 if(!p){g_task_return_pointer(t,NULL,NULL);return;}
 GByteArray*b=g_byte_array_new();GInputStream*stream=g_subprocess_get_stdout_pipe(p);uint8_t buf[4096];gssize n;
 while((n=g_input_stream_read(stream,buf,sizeof buf,c,NULL))>0){if((size_t)n>max-b->len){n=-1;break;}g_byte_array_append(b,buf,(guint)n);}
 if(n<0||g_cancellable_is_cancelled(c))g_subprocess_force_exit(p);
 bool success=g_subprocess_wait(p,NULL,NULL)&&g_subprocess_get_successful(p);g_object_unref(p);
 bool valid=n==0&&success&&!g_cancellable_is_cancelled(c)&&b->len;
 if(valid&&j->kind==1)valid=!memchr(b->data,0,b->len)&&g_utf8_validate((const char*)b->data,b->len,NULL);
 if(!valid){g_byte_array_unref(b);g_task_return_pointer(t,NULL,NULL);return;}
 if(!j->raw&&j->kind==2){size_t n=0;uint8_t*png=wallhaven_thumbnail(b->data,b->len,&n);g_byte_array_unref(b);g_task_return_pointer(t,png?g_bytes_new_take(png,n):NULL,(GDestroyNotify)g_bytes_unref);return;}
 if(!j->raw&&j->kind==3){char*path=wallhaven_store_image(j->root,j->url,b->data,b->len,j->width,j->height);g_byte_array_unref(b);g_task_return_pointer(t,path?g_bytes_new_take(path,strlen(path)):NULL,(GDestroyNotify)g_bytes_unref);return;}
 g_task_return_pointer(t,g_byte_array_free_to_bytes(b),(GDestroyNotify)g_bytes_unref);
}
static void fetch_done(GObject*source,GAsyncResult*r,gpointer data){(void)source;(void)data;GTask*t=G_TASK(r);struct fetch_job*j=g_task_get_task_data(t);struct wallhaven_fetch*f=j->owner;GBytes*b=g_task_propagate_pointer(t,NULL);f->running=false;g_clear_object(&f->cancel);
 if(!f->closed&&f->epoch==j->epoch){clear(f);f->result_serial=j->serial;f->result=b;b=NULL;}if(b)g_bytes_unref(b);f->revision++;unref(f);
}
static int begin(struct wallhaven_fetch*f,uint64_t serial,const char*url,const char*exe,const char*root,int width,int height,bool raw){
 int kind=wallhaven_url_kind(url);if(!f||f->closed||!serial||!kind||!exe||access(exe,X_OK))return -1;if(f->running)return -2;if(!raw&&kind==3&&(!root||width<64||height<64||width>8192||height>8192||(uint64_t)width*height>16777216))return -1;
 gint64 now=g_get_monotonic_time();if(f->count==40&&now-f->starts[f->next_start]<60000000)return -3;f->starts[f->next_start]=now;f->next_start=(f->next_start+1)%40;if(f->count<40)f->count++;
 clear(f);f->running=true;f->cancel=g_cancellable_new();f->refs++;struct fetch_job*j=g_new0(struct fetch_job,1);j->owner=f;j->epoch=f->epoch;j->serial=serial;j->kind=kind;j->url=g_strdup(url);j->exe=g_strdup(exe);j->root=g_strdup(root);j->width=width;j->height=height;j->raw=raw;
 GTask*t=g_task_new(NULL,f->cancel,fetch_done,NULL);g_task_set_check_cancellable(t,FALSE);g_task_set_task_data(t,j,free_job);g_task_run_in_thread(t,fetch_work);g_object_unref(t);return 0;
}
int wallhaven_fetch_start(struct wallhaven_fetch*f,uint64_t serial,const char*url){return begin(f,serial,url,WALLHAVEN_CURL,NULL,0,0,false);}
int wallhaven_fetch_download(struct wallhaven_fetch*f,uint64_t serial,const char*url,const char*root,int width,int height){return wallhaven_url_kind(url)==3?begin(f,serial,url,WALLHAVEN_CURL,root,width,height,false):-1;}
int wallhaven_fetch_busy(const struct wallhaven_fetch*f){return f&&f->running;}
uint64_t wallhaven_fetch_revision(const struct wallhaven_fetch*f){return f?f->revision:0;}
uint8_t*wallhaven_fetch_take(struct wallhaven_fetch*f,uint64_t serial,size_t*size){if(size)*size=0;if(!f||!size||!serial||serial!=f->result_serial)return NULL;if(!f->result){clear(f);return NULL;}gsize n=0;const void*p=g_bytes_get_data(f->result,&n);uint8_t*b=g_memdup2(p,n);*size=n;clear(f);return b;}
#ifdef SANGUI_WALLHAVEN_TEST
int wallhaven_fetch_fixture(struct wallhaven_fetch*f,uint64_t serial,const char*url,const char*exe){return begin(f,serial,url,exe,NULL,0,0,true);}
#endif
#ifdef SANGUI_WALLHAVEN_UI_TEST
int wallhaven_fetch_ui_fixture(struct wallhaven_fetch*f,uint64_t serial,const char*url,const char*exe,const char*root,int width,int height){return begin(f,serial,url,exe,width>0&&height>0?root:NULL,width,height,false);}
#endif
