#define _POSIX_C_SOURCE 200809L
#include "../native/input_snapshot.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include <time.h>
static void parse(void){
 const char*wire="{\"mice\":[{\"name\":\"pointer-fixture\",\"defaultSpeed\":0.0,\"scrollFactor\":-1,\"enabled\":null}],\"keyboards\":[{\"name\":\"keyboard-fixture\",\"layout\":\"us,ru\",\"variant\":\"\",\"options\":\"grp:win_space_toggle\",\"active_keymap\":\"Russian\",\"active_layout_index\":1,\"main\":true},{\"name\":\"second\",\"layout\":\"us\",\"active_keymap\":\"No layout\",\"active_layout_index\":none}]}";
 InputSnapshot s;assert(!input_devices_parse(wire,strlen(wire),&s));assert(s.count==3);
 assert(s.devices[0].kind==INPUT_POINTER&&s.devices[0].enabled==-1&&s.devices[0].speed_known&&s.devices[0].scroll_known&&s.devices[0].scroll==-1);
 assert(s.devices[1].kind==INPUT_KEYBOARD&&s.devices[1].active_index==1&&!strcmp(s.devices[1].active,"Russian")&&s.devices[1].main==1);
 assert(s.devices[2].active_index==-1);
 const char*bad="{\"mice\":[],\"keyboards\":[]} junk";assert(input_devices_parse(bad,strlen(bad),&s));
 const char*unrelated="{\"mice\":[],\"keyboards\":[],\"other\":none}";assert(input_devices_parse(unrelated,strlen(unrelated),&s));
 const char*invalid="{\"mice\":[],\"keyboards\":[{\"name\":\"k\",\"layout\":\"us\",\"active_layout_index\":4}]}";assert(!input_devices_parse(invalid,strlen(invalid),&s)&&s.devices[0].active_index==-1);
 const char*evil="{\"mice\":[{\"name\":\"bad\\u0000name\"}],\"keyboards\":[]}";assert(!input_devices_parse(evil,strlen(evil),&s)&&s.count==0&&s.omitted==1);
}
static void options(void){
 InputValue v;const char*modern="{\"option\":\"input.touchpad.tap_to_click\",\"bool\":false,\"set\":true}";
 assert(!input_option_parse(INPUT_TAP,modern,strlen(modern),&v)&&v.type==INPUT_BOOL&&v.integer==0&&v.explicit_set==1);
 const char*legacy="{\"option\":\"input:touchpad:tap_to_click\",\"int\":1,\"set\":false}";
 assert(!input_option_parse(INPUT_TAP,legacy,strlen(legacy),&v)&&v.type==INPUT_BOOL&&v.integer==1&&v.explicit_set==0);
 assert(input_option_parse(INPUT_DWT,legacy,strlen(legacy),&v)&&v.type==INPUT_UNKNOWN);
 const char*conflict="{\"option\":\"input.touchpad.tap_to_click\",\"bool\":false,\"int\":1}";assert(input_option_parse(INPUT_TAP,conflict,strlen(conflict),&v)&&v.type==INPUT_UNKNOWN);
 const char*wrong="{\"option\":\"input:sensitivity\",\"float\":2}";assert(input_option_parse(INPUT_SENSITIVITY,wrong,strlen(wrong),&v));
 const char*empty="{\"option\":\"input.accel_profile\",\"str\":\"\",\"set\":false}";assert(!input_option_parse(INPUT_ACCEL,empty,strlen(empty),&v)&&v.type==INPUT_STRING&&!v.text[0]);
}
static void transport(int option,bool legacy,const char*expected){
 int f[2];assert(!socketpair(AF_UNIX,SOCK_STREAM,0,f));pid_t child=fork();assert(child>=0);
 if(!child){close(f[0]);char b[128]={0};ssize_t n=read(f[1],b,sizeof b-1);assert(n==(ssize_t)strlen(expected)&&!memcmp(b,expected,(size_t)n));assert(read(f[1],b,1)==0);assert(write(f[1],"{}",2)==2);close(f[1]);_exit(0);}
 close(f[1]);char b[16];assert(input_query_fd(f[0],option,legacy,b,sizeof b,500)==2&&!strcmp(b,"{}"));close(f[0]);int status;assert(waitpid(child,&status,0)==child&&WIFEXITED(status)&&!WEXITSTATUS(status));
}
static void timeout_reply(void){
 int f[2];assert(!socketpair(AF_UNIX,SOCK_STREAM,0,f));pid_t child=fork();assert(child>=0);
 if(!child){close(f[0]);char b[128];assert(read(f[1],b,sizeof b)>0);assert(write(f[1],"{",1)==1);struct timespec t={.tv_nsec=200000000};nanosleep(&t,NULL);close(f[1]);_exit(0);}
 close(f[1]);char b[16];assert(input_query_fd(f[0],-1,false,b,sizeof b,50)<0);close(f[0]);int status;assert(waitpid(child,&status,0)==child&&WIFEXITED(status)&&!WEXITSTATUS(status));
}
int main(void){parse();options();timeout_reply();transport(-1,false,"j/devices");transport(INPUT_TAP,false,"j/getoption input.touchpad.tap_to_click");transport(INPUT_TAP,true,"j/getoption input:touchpad:tap_to_click");puts("input snapshot: bounded actual device/option metadata, unknown values and literal read-only queries passed");}
