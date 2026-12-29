#include "../native/input_edit_task.h"
#include <assert.h>
#include <glib.h>
#include <stdio.h>
#include <string.h>
static gint observed,applied,exported;
int input_export_write(const char *root,int id,int units){assert(!strcmp(root,"/synthetic/sangui")&&id==0&&units==-25);g_atomic_int_inc(&exported);return 0;}
int input_edit_local_observe(int id,InputEditSeen*out,int timeout){
 assert(id==0&&timeout==1800);*out=(InputEditSeen){.peer={.pid=7,.uid=1000,.started=27},.id=0,.units=-25};
 g_atomic_int_inc(&observed);return EDIT_READY;
}
int input_edit_local_apply(const InputEditSeen *seen,int value,int timeout){
 assert(seen->peer.pid==7&&seen->peer.uid==1000&&seen->peer.started==27&&seen->id==0&&seen->units==-25&&value==20&&timeout==1800);
 g_atomic_int_inc(&applied);return EDIT_OBSERVED;
}
static void wait_task(InputEditTask*t,uint64_t epoch,int status,InputEditSeen*seen){
 assert(t);int result=0;uint64_t token=0;
 for(int i=0;i<2000;i++){if(input_edit_task_poll(t,&token,&result,seen)){assert(token==epoch&&result==status);input_edit_task_release(t);return;}g_usleep(1000);}
 assert(!"detached task timed out");
}
int main(void){
 InputEditSeen seen;
 wait_task(input_edit_observe_start(0,12),12,EDIT_READY,&seen);assert(seen.units==-25&&g_atomic_int_get(&observed)==1);
 wait_task(input_edit_export_start(&seen,"/synthetic/sangui",14),14,EDIT_OBSERVED,&seen);assert(g_atomic_int_get(&exported)==1);
 seen.units=20;wait_task(input_edit_export_start(&seen,"/synthetic/sangui",15),15,EDIT_STALE,&seen);assert(g_atomic_int_get(&exported)==1);
 seen.units=-25;InputEditTask*t=input_edit_apply_start(&seen,20,12);seen.units=100;wait_task(t,12,EDIT_OBSERVED,&seen);
 assert(seen.units==-25&&g_atomic_int_get(&applied)==1);
 t=input_edit_observe_start(0,13);assert(t);input_edit_task_release(t);
 for(int i=0;i<2000&&g_atomic_int_get(&observed)!=4;i++)g_usleep(1000);
 assert(g_atomic_int_get(&observed)==4);
 puts("PASS: detached Input task snapshots exact session and epoch, no use-after-release (mock only)");
}
