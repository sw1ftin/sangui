#include "../native/ipc.c"
#include "../native/taskbar.h"
#include "../native/config.h"
#include <assert.h>
#include <glib/gstdio.h>
static void monitors_json(const char*json){struct json_object*a=json_tokener_parse(json);read_monitors(a);json_object_put(a);}
static void workspaces_json(const char*json){struct json_object*a=json_tokener_parse(json);read_ws(a,1,false);json_object_put(a);}
static void clients(const char*json){struct json_object*a=json_tokener_parse(json);read_tasks(a,"0x1");json_object_put(a);}
int main(void){
 char*root=g_dir_make_tmp("sangui-output-view-XXXXXX",NULL);assert(root);
 g_setenv("XDG_CONFIG_HOME",root,1);g_setenv("XDG_DATA_HOME",root,1);g_setenv("XDG_DATA_DIRS",root,1);
 cfg_load();assert(!cfg_toggle_pin("sangui.settings.desktop")&&!cfg_toggle_pin("sangui.agent-hub.desktop"));
 kind=2;
 monitors_json("[{\"id\":0,\"name\":\"eDP-1\",\"activeWorkspace\":{\"id\":1},\"focused\":true},{\"id\":4,\"name\":\"DP-2\",\"activeWorkspace\":{\"id\":5}}]");
 workspaces_json("[{\"id\":1,\"monitor\":\"eDP-1\",\"monitorID\":0},{\"id\":2,\"monitorID\":0},{\"id\":5,\"monitor\":\"DP-2\",\"monitorID\":4},{\"id\":6,\"monitor\":\"DP-2\"}]");
 clients("[{\"address\":\"0x1\",\"mapped\":true,\"class\":\"sangui.settings\",\"monitor\":0,\"workspace\":{\"id\":1},\"title\":\"Left\"},{\"address\":\"0x2\",\"mapped\":true,\"class\":\"sangui.settings\",\"monitor\":4,\"workspace\":{\"id\":5},\"title\":\"Right\",\"urgent\":true},{\"address\":\"0x3\",\"mapped\":true,\"class\":\"sangui.settings\",\"workspace\":{\"id\":6},\"title\":\"Right inactive workspace\"},{\"address\":\"0x4\",\"mapped\":true,\"class\":\"left-only\",\"monitor\":0},{\"address\":\"0x5\",\"mapped\":true,\"class\":\"right-only\",\"monitor\":4},{\"address\":\"0x6\",\"mapped\":true,\"hidden\":true,\"monitor\":4},{\"address\":\"0x7\",\"mapped\":true,\"class\":\"unassigned\"}]");
 assert(ipc_task_count()==6);
 assert(ipc_view_output("eDP-1")==1&&ipc_count()==2&&ipc_active(0)&&!ipc_active(1));
 assert(!strcmp(ipc_label(1),"2"));
 int left=taskbar_find("app:sangui.settings.desktop"),pin=taskbar_find("app:sangui.agent-hub.desktop");
 assert(left>=0&&pin>=0&&taskbar_windows(left)==1&&taskbar_active(left)&&!taskbar_attention(left));
 assert(!strcmp(taskbar_title(left),"Left")&&!strcmp(taskbar_address(left,0),"0x1"));
 assert(taskbar_windows(pin)==0&&taskbar_pinned(pin)&&taskbar_find("window:0x5")<0&&taskbar_find("window:0x4")>=0&&taskbar_find("window:0x7")>=0);
 uint64_t shared=taskbar_token(left);
 assert(ipc_view_output("DP-2")==1&&ipc_count()==2&&!strcmp(ipc_label(0),"5")&&ipc_active(0)&&!ipc_active(1));
 int right=taskbar_find("app:sangui.settings.desktop");assert(right>=0&&taskbar_token(right)==shared&&taskbar_windows(right)==2&&!taskbar_active(right)&&taskbar_attention(right));
 assert(!strcmp(taskbar_address(right,0),"0x2")&&!strcmp(taskbar_address(right,1),"0x3")&&taskbar_find("window:0x4")<0&&taskbar_find("window:0x5")>=0);
 assert(!taskbar_move("app:sangui.agent-hub.desktop","app:sangui.settings.desktop"));
 assert(!strcmp(taskbar_id(0),"sangui.agent-hub.desktop"));
 assert(ipc_view_output("eDP-1")==1&&!strcmp(taskbar_id(0),"sangui.agent-hub.desktop")&&taskbar_token(taskbar_find("app:sangui.settings.desktop"))==shared);
 assert(ipc_view_output("unknown")==0&&ipc_count()==4&&taskbar_windows(taskbar_find("app:sangui.settings.desktop"))==3);
 clients("[{\"address\":\"0x1\",\"mapped\":true,\"class\":\"sangui.settings\"}]");
 assert(ipc_view_output("eDP-1")==1&&taskbar_active(taskbar_find("app:sangui.settings.desktop")));
 assert(ipc_view_output("DP-2")==1&&!taskbar_active(taskbar_find("app:sangui.settings.desktop")));
 monitors_json("[{\"id\":0,\"name\":\"eDP-1\",\"activeWorkspace\":{\"id\":2},\"focused\":true}]");
 assert(ipc_view_output("DP-2")==0&&ipc_count()==4);
 assert(ipc_view_output("eDP-1")==1&&ipc_count()>=2&&ipc_active(1));
 clients("[{\"address\":\"0x1\",\"mapped\":true,\"class\":\"sangui.settings\",\"monitor\":0},{\"address\":\"0x2\",\"mapped\":true,\"class\":\"sangui.settings\",\"monitor\":0}]");
 assert(taskbar_windows(taskbar_find("app:sangui.settings.desktop"))==2&&taskbar_token(taskbar_find("app:sangui.settings.desktop"))==shared);
 assert(hypr_refresh_flags("monitoraddedv2>>4,DP-2,External")==3&&hypr_refresh_flags("monitorremoved>>DP-2")==3);
 kind=1;assert(ipc_view_output("eDP-1")==0&&ipc_count()==4);
 taskbar_clear();ipc_close();cfg_close();
 char*config=g_build_filename(root,"sangui","config.ini",NULL),*dir=g_build_filename(root,"sangui",NULL);
 g_remove(config);g_rmdir(dir);g_rmdir(root);g_free(config);g_free(dir);g_free(root);
 puts("PASS: shared monitor snapshots, local workspaces and grouped member views, active/urgent, pins, reordered stable tokens and hotplug fallback");
}
