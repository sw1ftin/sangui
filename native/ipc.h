#ifndef SANGUI_IPC_H
#define SANGUI_IPC_H
/* Shared IPC connection, canonical task list and UI-thread output context.
 * Pass NULL/empty/unknown for the original global compatibility view.
 * Select before panel/popup draw, sizing and event handling. */
int ipc_view_output(const char *connector);
unsigned ipc_view_revision(void);
int ipc_task_on_output(int canonical_index);
int ipc_task_active_on_output(int canonical_index);
int ipc_open(void);
int ipc_events(void);
int ipc_layout_tick(void);
int ipc_layout_refresh(void);
int ipc_fd(void);
/* Cap the host wait only while a compositor reconnect is pending. */
int ipc_timeout(int timeout);
void ipc_close(void);
int ipc_count(void);
int ipc_active(int i);
const char *ipc_label(int i);
const char *ipc_layout(void);
int ipc_keyboard_layout_cycle_can(void);
int ipc_keyboard_layout_cycle(void);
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
int ipc_task_snapshot_valid(void);
void ipc_preview(void);
void ipc_preview_group(void);
void ipc_preview_count(int count);
void ipc_preview_drag(void);
int ipc_focus(int i);
int ipc_workspace_read_only(void);
int ipc_idle_dpms(int on);
int ipc_idle_supported(void);
/* Canonical Hyprland overview (not the filtered panel output). */
int ipc_overview_supported(void);
int ipc_overview_count(void);
long long ipc_overview_id(int i);
const char *ipc_overview_monitor(int i);
int ipc_overview_active(int i);
long long ipc_overview_task_workspace(int i);
int ipc_overview_task_visible(int i);
int ipc_overview_capture_valid(int i,unsigned revision);
const char *ipc_overview_focused_monitor(void);
int ipc_cursor_position(double *x,double *y);
int ipc_overview_move(const char *address,long long source,long long target,unsigned revision);
void ipc_overview_fixture(void);
#endif
