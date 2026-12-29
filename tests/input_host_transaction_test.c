#include "../native/host.c"
#include <assert.h>
/* Mock task boundary: never imports the native endpoint task implementation. */
struct InputEditTask {uint64_t epoch;int result;InputEditSeen seen;};
static InputEditTask job;static int observations,applies,releases,exports;static bool ready,writing;static int target;
InputEditTask*input_edit_observe_start(int id,uint64_t epoch){
 observations++;ready=writing=false;job=(InputEditTask){.epoch=epoch,.result=EDIT_READY,.seen={.peer={.pid=7,.uid=1000,.started=27},.id=id,.units=-25}};return &job;
}
InputEditTask*input_edit_apply_start(const InputEditSeen *seen,int value,uint64_t epoch){
 applies++;ready=false;writing=true;job=(InputEditTask){.epoch=epoch,.result=EDIT_OBSERVED,.seen=*seen};target=value;return &job;
}
InputEditTask*input_edit_export_start(const InputEditSeen *seen,const char*root,uint64_t epoch){
 assert(seen->units==-25&&seen->id==0&&root&&strstr(root,"sangui"));exports++;ready=false;writing=true;job=(InputEditTask){.epoch=epoch,.result=EDIT_OBSERVED,.seen=*seen};return &job;
}
bool input_edit_task_poll(InputEditTask*t,uint64_t*epoch,int*result,InputEditSeen*seen){assert(t==&job);if(!ready)return false;*epoch=t->epoch;*result=t->result;*seen=t->seen;return true;}
bool input_edit_apply_pending(void){return writing&&!ready;}
void input_edit_task_release(InputEditTask*t){assert(t==&job);releases++;}
int main(void){
 char*root=g_dir_make_tmp("sangui-input-host-XXXXXX",NULL);assert(root);g_setenv("XDG_CONFIG_HOME",root,1);cfg_load();
 uint64_t h=sangui_shm_preview(900,680);assert(h);struct host*s=host(h);sangui_shm_mode(h,3);settings_navigate(s,SG_INPUT,0);
 assert(!embedded_input_result(s,200)&&observations==0); /* headless preview cannot connect */
 s->display=(struct wl_display*)(uintptr_t)1;
 assert(!embedded_input_result(s,200)&&observations==0);
 embedded_input_mark_painted(s);assert(embedded_input_result(s,200)&&observations==1);
 uint64_t old=s->input_edit_tokens[0];embedded_input_leave(s);assert(s->embedded_input[8]==0&&!s->input_edit_task&&releases==1);
 embedded_input_mark_painted(s);assert(embedded_input_result(s,200)&&observations==2&&s->input_edit_tokens[0]>old);
 assert(!input_step(s,2,0,-25,EDIT_READY,old,old,false)); /* canceled result rejected */
 ready=true;embedded_input_edit_tick(s);assert(s->embedded_input[8]==2&&s->embedded_input[10]==-25);
 assert(!embedded_input_result(s,305)&&exports==0);
 embedded_input_mark_painted(s);assert(embedded_input_result(s,305)&&exports==1&&s->embedded_input[12]==1&&settings_restart_blocked(s));
 assert(!embedded_input_result(s,305)&&!embedded_input_result(s,300)&&exports==1);
 ready=true;embedded_input_edit_tick(s);assert(s->embedded_input[12]==2&&s->embedded_input[8]==2&&!settings_restart_blocked(s));
 assert(!embedded_input_result(s,3020)&&applies==0);
 embedded_input_mark_painted(s);assert(embedded_input_result(s,3020)&&s->embedded_input[11]==20);
 embedded_input_mark_painted(s);assert(!embedded_input_result(s,305)&&exports==1);
 s->input_painted_valid=false;
 assert(!embedded_input_result(s,300)&&applies==0); /* new staged value not painted yet */
 s->input_slider_drag=true;embedded_input_drag_cancel(s);assert(!s->input_slider_drag&&s->settings_press_cancelled&&s->embedded_input[11]==20&&applies==0);
 embedded_input_mark_painted(s);assert(embedded_input_result(s,300)&&applies==1&&target==20&&job.seen.units==-25);
 assert(settings_restart_blocked(s));assert(!embedded_input_result(s,300)&&!embedded_input_result(s,302)&&applies==1);
 embedded_input_leave(s);assert(s->embedded_input[8]==3&&s->input_edit_task&&settings_restart_blocked(s)); /* explicit write may finish */
 ready=true;embedded_input_edit_tick(s);assert(s->embedded_input[8]==4&&!s->input_edit_task&&!settings_restart_blocked(s));
 assert(!embedded_input_result(s,302)&&applies==1);
 embedded_input_mark_painted(s);assert(embedded_input_result(s,302)&&applies==2&&target==-25&&job.seen.units==20&&job.seen.peer.started==27);
 ready=true;job.result=EDIT_STALE;embedded_input_edit_tick(s);
 embedded_input_mark_painted(s);assert(s->embedded_input[8]==8&&!embedded_input_result(s,302)&&!embedded_input_result(s,200)&&applies==2);
 s->display=NULL;sangui_shm_close(h);cfg_close();g_free(root);
 puts("PASS: Input actual host rejects unpainted actions, cancels stale epoch, serializes explicit Apply/Undo and requires Refresh on stale response (mock tasks only)");
}
