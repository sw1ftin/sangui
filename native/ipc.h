#ifndef SANGUI_IPC_H
#define SANGUI_IPC_H
/* Single panel connection; compositor updates are processed on the UI thread. */
int ipc_open(void);
int ipc_events(void);
int ipc_layout_tick(void);
int ipc_layout_refresh(void);
int ipc_fd(void);
void ipc_close(void);
int ipc_count(void);
int ipc_active(int i);
const char *ipc_label(int i);
const char *ipc_layout(void);
const char *ipc_title(void);
const char *ipc_wm_layout(void);
int ipc_task_count(void);
const char *ipc_task_title(int i);
const char *ipc_task_class(int i);
int ipc_task_active(int i);
int ipc_task_urgent(int i);
void ipc_preview_attention(void);
int ipc_task_focus(int i);
int ipc_task_focus_address(const char*address);
int ipc_task_close_address(const char*address);
int ipc_task_index(const char*address);
const char *ipc_task_address(int i);
const char *ipc_task_initial_class(int i);
unsigned ipc_task_revision(void);
void ipc_preview(void);
void ipc_preview_group(void);
void ipc_preview_count(int count);
void ipc_preview_drag(void);
int ipc_focus(int i);
#endif
