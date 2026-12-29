#include "input_edit_task.h"
#include "input_edit_endpoint.h"
#include "input_export.h"
#include <string.h>
#include <glib.h>
static gint pending_writes;
bool input_edit_apply_pending(void){return g_atomic_int_get(&pending_writes)>0;}
struct InputEditTask {gint refs,done;bool apply;char *export_root;uint64_t epoch;int id,target,result;InputEditSeen seen;};
void input_edit_task_release(InputEditTask*t){if(t&&g_atomic_int_dec_and_test(&t->refs)){g_free(t->export_root);g_free(t);}}
static gpointer run(gpointer data){
 InputEditTask*t=data;
 if(t->export_root){
  InputEditSeen fresh={0};t->result=input_edit_local_observe(t->seen.id,&fresh,1800);
  if(t->result==EDIT_READY){
   InputEditPeer a=t->seen.peer,b=fresh.peer;
   if(a.pid<=0||!a.started||a.pid!=b.pid||a.uid!=b.uid||a.started!=b.started||t->seen.id!=fresh.id||t->seen.units!=fresh.units)t->result=EDIT_STALE;
   else t->result=input_export_write(t->export_root,fresh.id,fresh.units)==0?EDIT_OBSERVED:EDIT_UNKNOWN;
  }
 }else t->result=t->apply?input_edit_local_apply(&t->seen,t->target,1800):input_edit_local_observe(t->id,&t->seen,1800);
 if(t->apply||t->export_root)g_atomic_int_add(&pending_writes,-1);g_atomic_int_set(&t->done,1);input_edit_task_release(t);return NULL;
}
static InputEditTask* start(InputEditTask*t){
 if(!t)return NULL;if(t->apply||t->export_root)g_atomic_int_inc(&pending_writes);t->refs=2;GError*error=NULL;GThread*thread=g_thread_try_new("sangui-input-edit",run,t,&error);
 if(!thread){if(t->apply||t->export_root)g_atomic_int_add(&pending_writes,-1);g_clear_error(&error);g_free(t->export_root);g_free(t);return NULL;}g_thread_unref(thread);return t;
}
InputEditTask* input_edit_observe_start(int id,uint64_t epoch){
 if(!epoch)return NULL;InputEditTask*t=g_try_new0(InputEditTask,1);if(!t)return NULL;t->id=id;t->epoch=epoch;return start(t);
}
InputEditTask* input_edit_apply_start(const InputEditSeen*seen,int value,uint64_t epoch){
 if(!seen||!epoch)return NULL;InputEditTask*t=g_try_new0(InputEditTask,1);if(!t)return NULL;t->apply=true;t->seen=*seen;t->target=value;t->epoch=epoch;return start(t);
}
InputEditTask* input_edit_export_start(const InputEditSeen*seen,const char*root,uint64_t epoch){
 if(!seen||!root||!epoch)return NULL;InputEditTask*t=g_try_new0(InputEditTask,1);if(!t)return NULL;t->export_root=g_strdup(root);t->seen=*seen;t->epoch=epoch;return start(t);
}
bool input_edit_task_poll(InputEditTask*t,uint64_t*epoch,int*result,InputEditSeen*seen){
 if(!t||!epoch||!result||!seen||!g_atomic_int_get(&t->done))return false;
 *epoch=t->epoch;*result=t->result;*seen=t->seen;return true;
}
