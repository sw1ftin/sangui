#define _POSIX_C_SOURCE 200809L
#include "brightness_transport.h"
#include "brightness_devices.h"
#include <gio/gio.h>
#include <stdbool.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

struct brightness_row {int32_t kind,raw,max,actionable,id;char label[96],reply[129];struct brightness_device kernel;struct brightness_ddc ddc;};
struct brightness_snapshot {int count,denied;struct brightness_row rows[SANGUI_BRIGHTNESS_LIMIT];};
struct brightness_job {unsigned generation;int action,raw;struct brightness_row target;char*class_root,*drm_root;};
struct transport {GCancellable*cancel;gint64 deadline;};
static struct brightness_snapshot current;
static int visible,status,pending_refresh;
static unsigned generation;
static uint32_t revision;
static GCancellable*cancel;
static const char*class_root="/sys/class",*drm_root="/sys/class/drm";
#ifdef SANGUI_BRIGHTNESS_TEST
void sangui_brightness_test_roots(const char*c,const char*d){if(!visible){class_root=c;drm_root=d;}}
#endif

static int exchange(const char*const*argv,char*out,size_t cap,void*user){
 struct transport*t=user;if(!t||g_cancellable_is_cancelled(t->cancel)||g_get_monotonic_time()>=t->deadline||!argv||!argv[0]||(strcmp(argv[0],"brightnessctl")&&strcmp(argv[0],"ddcutil")))return -1;
 char*program=g_find_program_in_path(argv[0]);if(!program)return -1;int fd[2];if(pipe(fd)<0){g_free(program);return -1;}
 posix_spawn_file_actions_t actions;if(posix_spawn_file_actions_init(&actions)){close(fd[0]);close(fd[1]);g_free(program);return -1;}
 int err=posix_spawn_file_actions_adddup2(&actions,fd[1],STDOUT_FILENO);err|=posix_spawn_file_actions_addopen(&actions,STDERR_FILENO,"/dev/null",O_WRONLY,0);err|=posix_spawn_file_actions_addclose(&actions,fd[0]);err|=posix_spawn_file_actions_addclose(&actions,fd[1]);
 pid_t pid;char**env=g_get_environ();env=g_environ_setenv(env,"LC_ALL","C",TRUE);if(!err)err=posix_spawn(&pid,program,&actions,NULL,(char*const*)argv,env);g_strfreev(env);g_free(program);posix_spawn_file_actions_destroy(&actions);close(fd[1]);if(err){close(fd[0]);return -1;}
 bool ok=fcntl(fd[0],F_SETFL,O_NONBLOCK)==0,done=false,eof=false;size_t n=0;char buffer[4097];int result=0;
 gint64 deadline=MIN(t->deadline,g_get_monotonic_time()+2500000);
 while(ok&&g_get_monotonic_time()<deadline&&!g_cancellable_is_cancelled(t->cancel)){
  ssize_t got=read(fd[0],buffer+n,sizeof buffer-1-n);if(got>0){n+=(size_t)got;if(n==sizeof buffer-1){ok=false;break;}}
  else if(got==0)eof=true;else if(errno!=EAGAIN&&errno!=EINTR){ok=false;break;}
  if(!done&&waitpid(pid,&result,WNOHANG)==pid)done=true;if(done&&eof)break;
  if(eof)g_usleep(1000);else{struct pollfd p={fd[0],POLLIN|POLLHUP,0};poll(&p,1,20);}
 }
 if(!done){kill(pid,SIGKILL);while(waitpid(pid,&result,0)<0&&errno==EINTR){}ok=false;}close(fd[0]);
 if(!ok||!done||!eof||g_cancellable_is_cancelled(t->cancel)||!WIFEXITED(result)||WEXITSTATUS(result)!=0||memchr(buffer,0,n)||(out&&(!cap||n>=cap)))return -1;
 if(out){memcpy(out,buffer,n);out[n]=0;}return 0;
}
static int kernel_exchange(const char*const*argv,void*user){return exchange(argv,NULL,0,user);}
static bool program_available(const char*name){char*p=g_find_program_in_path(name);bool found=p!=NULL;g_free(p);return found;}
static struct brightness_snapshot*read_snapshot(const struct brightness_job*j,struct transport*t){
 if(g_cancellable_is_cancelled(t->cancel))return NULL;struct brightness_snapshot*s=g_new0(struct brightness_snapshot,1);struct brightness_devices k;
 bool kernel_available=program_available("brightnessctl"),ddc_available=program_available("ddcutil");
 if(brightness_devices_read(j->class_root,&k)>=0)for(int i=0;i<k.count&&s->count<SANGUI_BRIGHTNESS_LIMIT;i++){
  const struct brightness_device*d=&k.rows[i];struct brightness_row*r=&s->rows[s->count];r->kind=d->kind;r->raw=d->value;r->max=d->max;r->actionable=kernel_available;r->id=++s->count;r->kernel=*d;g_strlcpy(r->label,d->name,sizeof r->label);
 }
 struct brightness_ddc_list ddc;if(brightness_ddc_read(j->drm_root,&ddc)>=0)for(int i=0;i<ddc.count&&s->count<SANGUI_BRIGHTNESS_LIMIT&&!g_cancellable_is_cancelled(t->cancel);i++){
  struct brightness_row*r=&s->rows[s->count];r->kind=2;r->raw=r->max=-1;r->id=++s->count;r->ddc=ddc.rows[i];if(*r->ddc.model)snprintf(r->label,sizeof r->label,"%s · %.72s",r->ddc.model,r->ddc.connector);else g_strlcpy(r->label,r->ddc.connector,sizeof r->label);
  struct brightness_ddc_value v;if(ddc_available&&brightness_ddc_probe(j->drm_root,&r->ddc,exchange,t,&v)==0){r->raw=v.raw;r->max=v.max;r->actionable=1;g_strlcpy(r->reply,v.reply,sizeof r->reply);}
 }
 if(g_cancellable_is_cancelled(t->cancel)){g_free(s);return NULL;}return s;
}
static int apply(const struct brightness_job*j,struct transport*t){
 if(g_cancellable_is_cancelled(t->cancel)||!j->target.actionable)return -1;
 if(j->target.kind==2){struct brightness_ddc_value v;return brightness_ddc_apply(j->drm_root,&j->target.ddc,j->raw,j->target.max,exchange,t,&v);}
 return brightness_device_apply(j->class_root,&j->target.kernel,j->raw,kernel_exchange,t);
}
static void job_free(gpointer data){struct brightness_job*j=data;g_free(j->class_root);g_free(j->drm_root);g_free(j);}
static void work(GTask*task,gpointer source,gpointer data,GCancellable*c){
 (void)source;const struct brightness_job*j=data;struct transport t={.cancel=c,.deadline=g_get_monotonic_time()+10000000};int denied=j->action&&apply(j,&t)<0;
 struct brightness_snapshot*s=read_snapshot(j,&t);if(s)s->denied=denied;g_task_return_pointer(task,s,g_free);
}
static void start(int action,int raw,const struct brightness_row*target);
static void complete(GObject*source,GAsyncResult*result,gpointer user){
 (void)source;(void)user;GTask*task=G_TASK(result);const struct brightness_job*j=g_task_get_task_data(task);struct brightness_snapshot*s=g_task_propagate_pointer(task,NULL);
 if(visible&&generation==j->generation){g_clear_object(&cancel);if(s){current=*s;status=s->denied?3:2;}else{memset(&current,0,sizeof current);status=4;}revision++;if(pending_refresh){pending_refresh=0;start(0,0,NULL);}}
 g_free(s);
}
static void start(int action,int raw,const struct brightness_row*target){
 cancel=g_cancellable_new();GTask*task=g_task_new(NULL,cancel,complete,NULL);struct brightness_job*j=g_new0(struct brightness_job,1);j->generation=generation;j->action=action;j->raw=raw;j->class_root=g_strdup(class_root);j->drm_root=g_strdup(drm_root);if(target)j->target=*target;
 g_task_set_task_data(task,j,job_free);status=1;revision++;g_task_run_in_thread(task,work);g_object_unref(task);
}
void sangui_shm_brightness_enable(int32_t enabled){enabled=!!enabled;if(enabled==visible)return;visible=enabled;generation++;pending_refresh=0;if(cancel)g_cancellable_cancel(cancel);g_clear_object(&cancel);memset(&current,0,sizeof current);status=0;revision++;if(visible)start(0,0,NULL);}
void sangui_shm_brightness_refresh(void){if(!visible)return;if(status==1){pending_refresh=1;return;}start(0,0,NULL);}
uint32_t sangui_shm_brightness_revision(void){return revision;}
int32_t sangui_shm_brightness_status(void){return status;}
int32_t sangui_shm_brightness_count(void){return visible?current.count:0;}
static struct brightness_row*row_at(int i){return i>=0&&i<sangui_shm_brightness_count()?&current.rows[i]:NULL;}
int32_t sangui_shm_brightness_row(int32_t i,int32_t*out,uint64_t len){struct brightness_row*r=row_at(i);if(!r||!out||len<5)return 0;out[0]=r->kind;out[1]=r->raw;out[2]=r->max;out[3]=r->actionable;out[4]=r->id;return 1;}
static int32_t copy(const char*s,uint8_t*out,uint64_t len){if(!s||!out)return -1;size_t n=strlen(s);if(n>len)return -1;memcpy(out,s,n);return (int32_t)n;}
int32_t sangui_shm_brightness_label(int32_t i,uint8_t*out,uint64_t len){struct brightness_row*r=row_at(i);return r?copy(r->label,out,len):-1;}
int32_t sangui_shm_brightness_reply(int32_t i,uint8_t*out,uint64_t len){struct brightness_row*r=row_at(i);return r&&r->kind==2?copy(r->reply,out,len):-1;}
int32_t sangui_shm_brightness_action(int32_t i,int32_t id,int32_t raw,uint32_t rev){
 struct brightness_row*r=row_at(i);if(!r||(status!=2&&status!=3)||rev!=revision||id!=r->id||!r->actionable||raw<0||raw>r->max||(r->kind!=3&&raw==0))return -1;
 start(1,raw,r);return 0;
}
