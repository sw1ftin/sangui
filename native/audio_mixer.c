#define _POSIX_C_SOURCE 200809L
#include "audio_mixer.h"
#include <gio/gio.h>
#include <json-c/json.h>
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

#define LIMIT 48
#define OUTPUT_CAP (256*1024)
struct row {int32_t id,volume,mute,selected;char label[128],identity[512],icon[128];};
struct snapshot {int count[3];struct row rows[3][LIMIT];int denied;};
struct job {unsigned generation;int action,kind,value;struct row target;};
static struct snapshot current;
static int visible,status,pending_refresh;
static uint32_t revision;
static unsigned generation;
static GCancellable *cancel;
static const char*list_names[]={"sink-inputs","sinks","sources"};

static char *run(const char *const *argv,GCancellable*c){
 if(g_cancellable_is_cancelled(c))return NULL;
 char *program=g_find_program_in_path("pactl");if(!program)return NULL;
 int fd[2];if(pipe(fd)<0){g_free(program);return NULL;}
 posix_spawn_file_actions_t a;if(posix_spawn_file_actions_init(&a)){close(fd[0]);close(fd[1]);g_free(program);return NULL;}
 int e=posix_spawn_file_actions_adddup2(&a,fd[1],STDOUT_FILENO);
 e|=posix_spawn_file_actions_addopen(&a,STDERR_FILENO,"/dev/null",O_WRONLY,0);
 e|=posix_spawn_file_actions_addclose(&a,fd[0]);e|=posix_spawn_file_actions_addclose(&a,fd[1]);
 pid_t pid;char **env=g_get_environ();env=g_environ_setenv(env,"LC_NUMERIC","C",TRUE);
 if(!e)e=posix_spawn(&pid,program,&a,NULL,(char*const*)argv,env);g_strfreev(env);
 posix_spawn_file_actions_destroy(&a);close(fd[1]);g_free(program);
 if(e){close(fd[0]);return NULL;}
 if(fcntl(fd[0],F_SETFL,O_NONBLOCK)<0){close(fd[0]);kill(pid,SIGKILL);while(waitpid(pid,NULL,0)<0&&errno==EINTR){}return NULL;}
 char *out=g_malloc(OUTPUT_CAP+1);size_t n=0;int exit_status=0,done=0,eof=0,ok=1;gint64 deadline=g_get_monotonic_time()+900000;
 while(g_get_monotonic_time()<deadline&&!g_cancellable_is_cancelled(c)){
  ssize_t got=read(fd[0],out+n,OUTPUT_CAP-n);
  if(got>0){n+=(size_t)got;if(n==OUTPUT_CAP){ok=0;break;}}
  else if(got<0&&errno!=EAGAIN&&errno!=EINTR){ok=0;break;}
  if(!done&&waitpid(pid,&exit_status,WNOHANG)==pid)done=1;
  if(got==0)eof=1;if(done&&eof)break;if(eof)g_usleep(1000);
  struct pollfd p={fd[0],POLLIN|POLLHUP,0};poll(&p,1,20);
 }
 if(!done){kill(pid,SIGKILL);while(waitpid(pid,&exit_status,0)<0&&errno==EINTR){}ok=0;}
 close(fd[0]);out[n]=0;
 if(!ok||!eof||g_cancellable_is_cancelled(c)||!WIFEXITED(exit_status)||WEXITSTATUS(exit_status)!=0||memchr(out,0,n)){g_free(out);return NULL;}
 return out;
}
static json_object*field(json_object*o,const char*k){json_object*v=NULL;return o&&json_object_object_get_ex(o,k,&v)?v:NULL;}
static const char*str_field(json_object*o,const char*k){json_object*v=field(o,k);if(!v||!json_object_is_type(v,json_type_string))return NULL;const char*s=json_object_get_string(v);return s&&strlen(s)==(size_t)json_object_get_string_len(v)?s:NULL;}
static int number(json_object*o,const char*k){json_object*v=field(o,k);if(!v||!json_object_is_type(v,json_type_int))return -1;int64_t n=json_object_get_int64(v);return n>=0&&n<=INT32_MAX?(int)n:-1;}
static int boolean(json_object*o,const char*k){json_object*v=field(o,k);return v&&json_object_is_type(v,json_type_boolean)?json_object_get_boolean(v):-1;}
static json_object *parse(const char*text,enum json_type expected){
 if(!text)return NULL;struct json_tokener*t=json_tokener_new_ex(24);if(!t)return NULL;
 json_tokener_set_flags(t,JSON_TOKENER_STRICT);size_t n=strlen(text);
 json_object *o=json_tokener_parse_ex(t,text,(int)n+1);
 if(json_tokener_get_error(t)!=json_tokener_success||!o||!json_object_is_type(o,expected)){if(o)json_object_put(o);o=NULL;}
 json_tokener_free(t);return o;
}
static int volume(json_object*obj){
 json_object*v=field(obj,"volume");if(!v||!json_object_is_type(v,json_type_object))return -1;
 int64_t total=0;int count=0;
 json_object_object_foreach(v,key,channel){(void)key;int n=number(channel,"value");if(n<0||count>=64)return -1;total+=n;count++;}
 return count?(int)MIN(100,(total*100+32768LL*count)/(65536LL*count)):-1;
}
static void display_label(char *out,size_t cap,const char*raw){
 char *valid=g_utf8_make_valid(raw?raw:"",-1);size_t n=0;
 for(const char*p=valid;*p;){const char*q=g_utf8_next_char(p);gunichar c=g_utf8_get_char(p);if(g_unichar_isprint(c)&&n+(size_t)(q-p)<cap){memcpy(out+n,p,(size_t)(q-p));n+=(size_t)(q-p);}p=q;}
 out[n]=0;g_free(valid);
}
static int identity(json_object*o,int kind,char*out,size_t cap){
 if(kind){const char*name=str_field(o,"name");if(!name||!*name||strlen(name)>=cap)return 0;g_strlcpy(out,name,cap);return 1;}
 json_object*p=field(o,"properties");int client=number(o,"client");
 const char*serial=str_field(p,"object.serial"),*pid=str_field(p,"application.process.id"),*app=str_field(p,"application.name"),*binary=str_field(p,"application.process.binary");
 if(client<0||(!serial&&!pid&&!app&&!binary))return 0;
 const char *v[]={serial?serial:"",pid?pid:"",app?app:"",binary?binary:""};
 int n=snprintf(out,cap,"%d",client);if(n<0||(size_t)n>=cap)return 0;size_t used=(size_t)n;
 for(int i=0;i<4;i++){n=snprintf(out+used,cap-used,":%zu:%s",strlen(v[i]),v[i]);if(n<0||(size_t)n>=cap-used)return 0;used+=(size_t)n;}return 1;
}
static int valid_icon(const char*s){
 if(!s||!*s||s[0]=='.'||strlen(s)>=128)return 0;
 for(;*s;s++)if(!g_ascii_isalnum(*s)&&*s!='.'&&*s!='_'&&*s!='-'&&*s!='+')return 0;
 return 1;
}
static int read_kind(struct snapshot*s,int kind,const char*default_name,GCancellable*c){
 const char*const args[]={"pactl","--format=json","list",list_names[kind],NULL};char*raw=run(args,c);
 json_object*list=parse(raw,json_type_array);g_free(raw);if(!list)return -1;
 size_t count=json_object_array_length(list);
 for(size_t i=0;i<count&&s->count[kind]<LIMIT;i++){
  json_object*o=json_object_array_get_idx(list,i);struct row r={.id=number(o,"index"),.volume=volume(o),.mute=boolean(o,"mute"),.selected=-1};
  if(r.id<0||!identity(o,kind,r.identity,sizeof r.identity))continue;
  if(kind&&default_name)r.selected=strcmp(default_name,r.identity)==0;
  const char*name=kind?str_field(o,"description"):str_field(field(o,"properties"),"application.name");
  if(!name||!*name)name=kind?str_field(o,"name"):str_field(field(o,"properties"),"media.name");
  display_label(r.label,sizeof r.label,name);if(!*r.label)snprintf(r.label,sizeof r.label,"%s %d",kind?"Device":"Application",r.id);
  if(!kind){
   json_object*p=field(o,"properties");const char*icon=str_field(p,"application.icon_name");
   if(!valid_icon(icon))icon=str_field(p,"application.process.binary");
   if(valid_icon(icon))g_strlcpy(r.icon,icon,sizeof r.icon);
  }
  int duplicate=0;for(int j=0;j<s->count[kind];j++)if(s->rows[kind][j].id==r.id)duplicate=1;
  if(!duplicate)s->rows[kind][s->count[kind]++]=r;
 }
 json_object_put(list);return 0;
}
static struct snapshot*read_snapshot(GCancellable*c){
 struct snapshot*s=g_new0(struct snapshot,1);const char*const args[]={"pactl","--format=json","info",NULL};char*raw=run(args,c);
 json_object*info=parse(raw,json_type_object);g_free(raw);if(!info){g_free(s);return NULL;}
 const char*sink=str_field(info,"default_sink_name"),*source=str_field(info,"default_source_name");
 int ok=read_kind(s,0,NULL,c)==0&&read_kind(s,1,sink,c)==0&&read_kind(s,2,source,c)==0;
 json_object_put(info);if(!ok){g_free(s);return NULL;}return s;
}
static int dispatch(struct job*j,GCancellable*c){
 struct snapshot*check=g_new0(struct snapshot,1);int seen=0;
 if(read_kind(check,j->kind,NULL,c)==0)for(int i=0;i<check->count[j->kind];i++){
  struct row*r=&check->rows[j->kind][i];
  if(r->id==j->target.id&&!strcmp(r->identity,j->target.identity)&&(j->action!=0||r->volume>=0)&&(j->action!=1||r->mute>=0))seen=1;
 }
 g_free(check);if(!seen||g_cancellable_is_cancelled(c))return -1;
 char id[16],value[8];snprintf(id,sizeof id,"%d",j->target.id);
 snprintf(value,sizeof value,j->action==0?"%d%%":"%d",j->value);
 const char*verb=j->action==0?"set-sink-input-volume":j->action==1?"set-sink-input-mute":j->kind==1?"set-default-sink":"set-default-source";
 const char*const args[]={"pactl",verb,id,j->action==2?NULL:value,NULL};char*out=run(args,c);int ok=out!=NULL;g_free(out);return ok?0:-1;
}
static void work(GTask*t,gpointer source,gpointer data,GCancellable*c){
 (void)source;struct job*j=data;int denied=j->action>=0&&dispatch(j,c)<0;
 struct snapshot*s=g_cancellable_is_cancelled(c)?NULL:read_snapshot(c);
 if(s)s->denied=denied;g_task_return_pointer(t,s,g_free);
}
static void start(int kind,int action,int value,const struct row*target);
static void complete(GObject*source,GAsyncResult*r,gpointer user){
 (void)source;(void)user;GTask*t=G_TASK(r);struct job*j=g_task_get_task_data(t);
 struct snapshot*s=g_task_propagate_pointer(t,NULL);
 if(visible&&j->generation==generation){g_clear_object(&cancel);if(s){current=*s;status=s->denied?3:2;}else{memset(&current,0,sizeof current);status=4;}revision++;if(pending_refresh){pending_refresh=0;start(0,-1,0,NULL);}}
 g_free(s);
}
static void start(int kind,int action,int value,const struct row*target){
 cancel=g_cancellable_new();GTask*t=g_task_new(NULL,cancel,complete,NULL);struct job*j=g_new0(struct job,1);
 j->generation=generation;j->kind=kind;j->action=action;j->value=value;if(target)j->target=*target;
 g_task_set_task_data(t,j,g_free);status=1;revision++;g_task_run_in_thread(t,work);g_object_unref(t);
}
void sangui_shm_mixer_enable(int enabled){
 enabled=!!enabled;if(enabled==visible)return;visible=enabled;generation++;pending_refresh=0;
 if(cancel)g_cancellable_cancel(cancel);g_clear_object(&cancel);memset(&current,0,sizeof current);status=0;revision++;
 if(visible)start(0,-1,0,NULL);
}
void sangui_shm_mixer_refresh(void){if(!visible)return;if(status==1){pending_refresh=1;return;}start(0,-1,0,NULL);}
uint32_t sangui_shm_mixer_revision(void){return revision;}
int sangui_shm_mixer_status(void){return status;}
int sangui_shm_mixer_count(int kind){return visible&&kind>=0&&kind<3?current.count[kind]:0;}
static struct row*row_at(int kind,int i){return i>=0&&i<sangui_shm_mixer_count(kind)?&current.rows[kind][i]:NULL;}
int sangui_shm_mixer_row(int kind,int i,int32_t*out,uint64_t len){struct row*r=row_at(kind,i);if(!r||!out||len<4)return 0;out[0]=r->id;out[1]=r->volume;out[2]=r->mute;out[3]=r->selected;if(len>=5)out[4]=(int32_t)g_str_hash(r->identity);return 1;}
int sangui_shm_mixer_label(int kind,int i,uint8_t*out,uint64_t len){struct row*r=row_at(kind,i);if(!r||!out)return -1;size_t n=strlen(r->label);if(n>len)return -1;memcpy(out,r->label,n);return (int)n;}
int sangui_shm_mixer_icon(int kind,int i,uint8_t*out,uint64_t len){struct row*r=row_at(kind,i);if(!r||!out)return -1;size_t n=strlen(r->icon);if(n>len)return -1;memcpy(out,r->icon,n);return (int)n;}
int sangui_shm_mixer_action(int kind,int i,int action,int value,uint32_t rev){
 struct row*r=row_at(kind,i);if(!r||(status!=2&&status!=3)||rev!=revision)return -1;
 if(kind==0){if(action==0){if(value<0||value>100||r->volume<0)return -1;}else if(action==1){if(value<0||value>1||r->mute<0)return -1;}else return -1;}
 else if(action!=2||value!=1||r->selected!=0)return -1;
 start(kind,action,value,r);return 0;
}
