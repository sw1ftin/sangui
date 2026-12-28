#define _GNU_SOURCE
#include "recording_sources.h"
#include <errno.h>
#include <fcntl.h>
#include <glib.h>
#include <json-c/json.h>
#include <poll.h>
#include <signal.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#define SOURCE_REPLY_CAP (256*1024)
extern char **environ;
static const char*text(json_object*o,const char*key){
 json_object*v=NULL;if(!o||!json_object_object_get_ex(o,key,&v)||!json_object_is_type(v,json_type_string))return NULL;
 const char*s=json_object_get_string(v);return s&&strlen(s)==(size_t)json_object_get_string_len(v)?s:NULL;
}
static int source_name(const char*n){
 if(!n||strlen(n)>128)return 0;
 size_t len=strlen(n);
 if(!((len>11&&!strncmp(n,"alsa_input.",11))||(len>12&&!strncmp(n,"bluez_input.",12))))return 0;
 if(len>=8&&!g_ascii_strcasecmp(n+len-8,".monitor"))return 0;
 for(;*n;n++)if(!g_ascii_isalnum(*n)&&*n!='_'&&*n!='.'&&*n!='-')return 0;
 return 1;
}
static int not_monitor(json_object*o){
 /* Require explicit non-monitor metadata from Pulse pactl JSON. */
 json_object*v=NULL;int known=0;
 const char*keys[]={"monitor_source","monitor_of_sink","monitor_of_sink_name"};
 for(size_t i=0;i<sizeof keys/sizeof *keys;i++){
   if(!json_object_object_get_ex(o,keys[i],&v))continue;
   if(v&&!json_object_is_type(v,json_type_null))return 0;
   known=1;
 }
 return known;
}
static void label(char*out,size_t cap,const char*s){
 char*t=g_utf8_make_valid(s,-1);size_t used=0;
 for(const char*p=t;*p;){
   const char*q=g_utf8_next_char(p);size_t n=q-p;
   if(g_unichar_isprint(g_utf8_get_char(p))&&g_unichar_type(g_utf8_get_char(p))!=G_UNICODE_FORMAT&&used+n<cap){memcpy(out+used,p,n);used+=n;}
   p=q;
 }
 out[used]=0;g_free(t);
}
int recording_sources_has(const RecordingSources*s,const char*name){
 if(!s||!source_name(name))return 0;
 for(int i=0;i<s->count;i++)if(!strcmp(name,s->rows[i].name))return 1;
 return 0;
}
int recording_sources_parse(const char*wire,size_t n,RecordingSources*out){
 if(!out)return -1;
 memset(out,0,sizeof *out);
 if(!wire||!n||n>SOURCE_REPLY_CAP||memchr(wire,0,n))return -1;
 struct json_tokener*t=json_tokener_new_ex(24);if(!t)return -1;
 json_tokener_set_flags(t,JSON_TOKENER_STRICT|JSON_TOKENER_VALIDATE_UTF8);
 json_object*a=json_tokener_parse_ex(t,wire,(int)n);size_t end=json_tokener_get_parse_end(t);
 int ok=json_tokener_get_error(t)==json_tokener_success&&json_object_is_type(a,json_type_array);json_tokener_free(t);
 while(end<n&&(wire[end]==' '||wire[end]=='\n'||wire[end]=='\r'||wire[end]=='\t'))end++;
 if(!ok||end!=n){if(a)json_object_put(a);return -1;}
 for(size_t i=0;i<json_object_array_length(a)&&out->count<RECORDING_SOURCE_LIMIT;i++){
   json_object*o=json_object_array_get_idx(a,i);
   if(!json_object_is_type(o,json_type_object)||!not_monitor(o))continue;
   const char*name=text(o,"name");if(!source_name(name)||recording_sources_has(out,name))continue;
   RecordingSource*r=&out->rows[out->count++];
   snprintf(r->name,sizeof r->name,"%s",name);const char*description=text(o,"description");
   label(r->label,sizeof r->label,description&&*description?description:name);
   if(!*r->label)snprintf(r->label,sizeof r->label,"Microphone %d",out->count);
 }
 json_object_put(a);return 0;
}
int recording_sources_read(RecordingSources*out){
 if(!out)return -1;
 memset(out,0,sizeof *out);
 char*exe=g_find_program_in_path("pactl");if(!exe||exe[0]!='/'){g_free(exe);return -1;}
 int fd[2];if(pipe2(fd,O_CLOEXEC)<0){g_free(exe);return -1;}
 posix_spawn_file_actions_t actions;
 if(posix_spawn_file_actions_init(&actions)){close(fd[0]);close(fd[1]);g_free(exe);return -1;}
 int err=posix_spawn_file_actions_adddup2(&actions,fd[1],STDOUT_FILENO);
 err|=posix_spawn_file_actions_addopen(&actions,STDIN_FILENO,"/dev/null",O_RDONLY,0);
 err|=posix_spawn_file_actions_addopen(&actions,STDERR_FILENO,"/dev/null",O_WRONLY,0);
 err|=posix_spawn_file_actions_addclose(&actions,fd[0]);err|=posix_spawn_file_actions_addclose(&actions,fd[1]);
 char*argv[]={exe,"--format=json","list","sources",NULL};pid_t pid;
 if(!err)err=posix_spawn(&pid,exe,&actions,NULL,argv,environ);
 posix_spawn_file_actions_destroy(&actions);close(fd[1]);g_free(exe);
 if(err){close(fd[0]);return -1;}
 char*buf=g_malloc(SOURCE_REPLY_CAP+1);size_t used=0;int status=0,done=0,eof=0,ok=1;
 if(fcntl(fd[0],F_SETFL,O_NONBLOCK)<0)ok=0;
 gint64 deadline=g_get_monotonic_time()+900000;
 while(ok&&g_get_monotonic_time()<deadline){
   ssize_t got=read(fd[0],buf+used,SOURCE_REPLY_CAP+1-used);
   if(got>0){used+=(size_t)got;if(used>SOURCE_REPLY_CAP){ok=0;break;}}
   else if(got==0)eof=1;
   else if(errno!=EAGAIN&&errno!=EINTR){ok=0;break;}
   if(!done&&waitpid(pid,&status,WNOHANG)==pid)done=1;
   if(done&&eof)break;
   struct pollfd p={fd[0],POLLIN|POLLHUP,0};if(!eof)poll(&p,1,20);else g_usleep(1000);
 }
 if(!done){kill(pid,SIGKILL);while(waitpid(pid,&status,0)<0&&errno==EINTR){}ok=0;}
 close(fd[0]);
 int result=ok&&done&&eof&&WIFEXITED(status)&&WEXITSTATUS(status)==0?recording_sources_parse(buf,used,out):-1;
 g_free(buf);return result;
}
