#ifndef SANGUI_INPUT_EDIT_TASK_H
#define SANGUI_INPUT_EDIT_TASK_H
#include "input_edit_wire.h"
typedef struct InputEditTask InputEditTask;
InputEditTask* input_edit_observe_start(int id,uint64_t epoch);
InputEditTask* input_edit_apply_start(const InputEditSeen *seen,int value,uint64_t epoch);
InputEditTask* input_edit_export_start(const InputEditSeen *seen,const char *root,uint64_t epoch);
bool input_edit_task_poll(InputEditTask *task,uint64_t *epoch,int *result,InputEditSeen *seen);
void input_edit_task_release(InputEditTask *task);
bool input_edit_apply_pending(void);
#endif
