#define _POSIX_C_SOURCE 200809L
#include "../native/input_layout_cycle.h"
#include <assert.h>
#include <errno.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include <time.h>
static InputSnapshot initial(void){
 const char*wire="{\"mice\":[{\"name\":\"pointer\"}],\"keyboards\":[{\"name\":\"other-keyboard\",\"layout\":\"us,fr\",\"active_keymap\":\"French\",\"active_layout_index\":1,\"main\":false},{\"name\":\"main-keyboard\",\"layout\":\"us,ru\",\"active_keymap\":\"Russian\",\"active_layout_index\":1,\"main\":true}]}";
 InputSnapshot s;assert(!input_devices_parse(wire,strlen(wire),&s));return s;
}
typedef struct {InputSnapshot before,after;int reads,requests,ack,fail_after;} Mock;
static int read_snapshot(void*data,InputSnapshot*out){Mock*m=data;if(m->reads++==0){*out=m->before;return 0;}if(m->fail_after)return -1;*out=m->after;return 0;}
static int next_device(void*data,const char*name){Mock*m=data;assert(!strcmp(name,"main-keyboard")&&m->reads==1);m->requests++;return m->ack;}
static void scenarios(void){
 InputSnapshot s=initial();InputCycleTarget t;assert(!input_cycle_target(&s,&t)&&!strcmp(t.name,"main-keyboard")&&t.index==1&&t.count==2);
 s.devices[1].main=1;assert(input_cycle_target(&s,&t));s=initial();s.devices[2].active_index=-1;assert(input_cycle_target(&s,&t));
 s=initial();strcpy(s.devices[2].name,"all");assert(input_cycle_target(&s,&t));strcpy(s.devices[2].name,"bad name");assert(input_cycle_target(&s,&t));
 s=initial();s.truncated=true;assert(input_cycle_target(&s,&t));s=initial();s.omitted=1;assert(input_cycle_target(&s,&t));
 Mock m={.before=initial(),.after=initial()};m.after.devices[2].active_index=0;strcpy(m.after.devices[2].active,"English (US)");
 InputCycleBackend b={.context=&m,.read=read_snapshot,.next=next_device};
 assert(input_cycle_session("main-keyboard",&t,&b)==1&&m.requests==1&&m.reads==2&&t.index==0&&!strcmp(t.active,"English (US)"));
 m.reads=m.requests=0;assert(input_cycle_session("other-keyboard",&t,&b)==-1&&m.requests==0&&m.reads==1);
 m.reads=m.requests=0;m.ack=-1;assert(input_cycle_session("main-keyboard",&t,&b)==0&&m.requests==1&&m.reads==2&&t.index==0);
 m.reads=m.requests=0;m.ack=0;m.fail_after=1;assert(input_cycle_session("main-keyboard",&t,&b)==0&&m.requests==1&&m.reads==2&&!*t.active);
 m.reads=m.requests=0;m.fail_after=0;m.after=m.before;assert(input_cycle_session("main-keyboard",&t,&b)==0&&m.requests==1&&t.index==1);
}
static void transport(const char*reply,bool expected){
 int f[2];assert(!socketpair(AF_UNIX,SOCK_STREAM,0,f));pid_t child=fork();assert(child>=0);
 if(!child){close(f[0]);char b[128]={0};ssize_t n=read(f[1],b,sizeof b-1);const char*cmd="/switchxkblayout main-keyboard next";
   assert(n==(ssize_t)strlen(cmd)&&!memcmp(b,cmd,(size_t)n)&&read(f[1],b,1)==0);
   assert(write(f[1],reply,strlen(reply))==(ssize_t)strlen(reply));close(f[1]);_exit(0);}
 close(f[1]);assert((input_layout_next_fd(f[0],"main-keyboard",500)==0)==expected);close(f[0]);int status;assert(waitpid(child,&status,0)==child&&WIFEXITED(status)&&!WEXITSTATUS(status));
}
static void wire_session(void){
 char runtime[]="/tmp/sangui-language-wire-XXXXXX";assert(mkdtemp(runtime));
 char hypr[108],instance[108],path[108];
 snprintf(hypr,sizeof hypr,"%s/hypr",runtime);snprintf(instance,sizeof instance,"%s/hypr/fixture",runtime);snprintf(path,sizeof path,"%s/hypr/fixture/.socket.sock",runtime);
 assert(!mkdir(hypr,0700)&&!mkdir(instance,0700));
 int listener=socket(AF_UNIX,SOCK_STREAM,0);
 if(listener<0&&(errno==EPERM||errno==EACCES)&&!getenv("CI")){rmdir(instance);rmdir(hypr);rmdir(runtime);puts("SKIP: named UNIX listeners unavailable locally");return;}
 assert(listener>=0);struct sockaddr_un a={.sun_family=AF_UNIX};strcpy(a.sun_path,path);
 int bound=bind(listener,(struct sockaddr*)&a,sizeof a);
 if(bound<0&&(errno==EPERM||errno==EACCES)&&!getenv("CI")){close(listener);rmdir(instance);rmdir(hypr);rmdir(runtime);puts("SKIP: named UNIX listeners unavailable locally");return;}
 assert(!bound&&!listen(listener,4));
 pid_t child=fork();assert(child>=0);
 if(!child){
   alarm(4);
   const char*q[]={"j/devices","/switchxkblayout main-keyboard next","j/devices"};
   const char*before="{\"mice\":[],\"keyboards\":[{\"name\":\"other-keyboard\",\"layout\":\"us,fr\",\"active_keymap\":\"French\",\"active_layout_index\":1,\"main\":false},{\"name\":\"main-keyboard\",\"layout\":\"us,ru\",\"active_keymap\":\"Russian\",\"active_layout_index\":1,\"main\":true}]}";
   const char*after="{\"mice\":[],\"keyboards\":[{\"name\":\"other-keyboard\",\"layout\":\"us,fr\",\"active_keymap\":\"French\",\"active_layout_index\":1,\"main\":false},{\"name\":\"main-keyboard\",\"layout\":\"us,ru\",\"active_keymap\":\"English (US)\",\"active_layout_index\":0,\"main\":true}]}";
   const char*r[]={before,"ok",after};
   for(int i=0;i<3;i++){
     int fd=accept(listener,NULL,NULL);assert(fd>=0);char data[128]={0};size_t used=0;ssize_t n;
     while(used<sizeof data-1&&(n=read(fd,data+used,sizeof data-1-used))>0)used+=(size_t)n;
     assert(!strcmp(data,q[i]));assert(write(fd,r[i],strlen(r[i]))==(ssize_t)strlen(r[i]));close(fd);
   }
   close(listener);_exit(0);
 }
 close(listener);setenv("XDG_RUNTIME_DIR",runtime,1);setenv("HYPRLAND_INSTANCE_SIGNATURE","fixture",1);unsetenv("NIRI_SOCKET");
 InputCycleTarget observed;assert(input_layout_cycle("main-keyboard",&observed)==1&&observed.index==0&&!strcmp(observed.active,"English (US)"));
 int status;assert(waitpid(child,&status,0)==child&&WIFEXITED(status)&&!WEXITSTATUS(status));
 unlink(path);rmdir(instance);rmdir(hypr);rmdir(runtime);
}
int main(void){
 wire_session();scenarios();transport("ok",true);transport("ok\n",true);transport("okay, maybe",false);transport("error",false);
 int f[2];assert(!socketpair(AF_UNIX,SOCK_STREAM,0,f));
 assert(input_layout_next_fd(f[0],"all",100)<0&&input_layout_next_fd(f[0],"current",100)<0&&input_layout_next_fd(f[0],"bad name",100)<0);
 char c;assert(recv(f[1],&c,1,MSG_DONTWAIT)<0);close(f[0]);close(f[1]);
 puts("input layout cycle: exact main device, observed next index, one command/no retries, fixed typed socket bytes passed (mock-only)");
}
