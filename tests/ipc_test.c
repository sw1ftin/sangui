#include "../native/ipc.c"
#include <assert.h>
static void check_niri_focus(void){
 const char*replies[]={"{\"Ok\":\"Handled\"}","{\"Err\":\"workspace not found\"}",
  "{\"Ok\":\"Workspaces\"}","{\"Ok\":null}","{\"Ok\":\"Handled\\u0000extra\"}","{\"Ok\":\"Handled\",\"Err\":\"failed\"}","[]","null","not json",""};
 for(size_t i=0;i<sizeof replies/sizeof *replies;i++){
  struct json_object*r=json_tokener_parse(replies[i]);assert(niri_action_handled(r)==(i==0));
  if(r)json_object_put(r);
 }
}
static void check_niri_output_state(void){
 kind=1;
 assert(niri_event("{\"WorkspacesChanged\":{\"workspaces\":["
  "{\"id\":10,\"idx\":1,\"output\":\"eDP-1\",\"is_active\":true,\"is_focused\":true},"
  "{\"id\":20,\"idx\":1,\"output\":\"DP-2\",\"is_active\":true,\"is_focused\":false},"
  "{\"id\":21,\"idx\":2,\"output\":\"DP-2\",\"is_active\":false,\"is_focused\":false}]}}"));
 assert(niri_event("{\"WindowsChanged\":{\"windows\":[{\"id\":7,\"title\":\"Left\",\"is_focused\":true}]}}"));
 assert(ipc_view_output("eDP-1")==1&&monitor_count==2);
 assert(monitors[selected_monitor()].active==10&&monitors[selected_monitor()].focused&&!strcmp(ipc_title(),"Left"));
 assert(ipc_count()==1&&ipc_active(0)&&workspaces[ws_view_index(0)].id==10);
 assert(ipc_view_output("DP-2")==1);
 assert(monitors[selected_monitor()].active==20&&!monitors[selected_monitor()].focused&&!*ipc_title());
 assert(ipc_count()==2&&ipc_active(0)&&!ipc_active(1));
 unsigned rev=ipc_view_revision();
 assert(niri_event("{\"WorkspaceActivated\":{\"id\":21,\"focused\":false}}")&&ipc_view_revision()!=rev);
 assert(monitors[selected_monitor()].active==21&&!monitors[selected_monitor()].focused&&!*ipc_title());
 assert(!ipc_active(0)&&ipc_active(1)&&workspaces[ws_view_index(1)].id==21);
 assert(ipc_view_output("eDP-1")==1&&monitors[selected_monitor()].active==10&&monitors[selected_monitor()].focused);
 assert(ipc_count()==1&&ipc_active(0));
 assert(ipc_view_output(NULL)==0);
 assert(ipc_count()==3&&!ipc_active(0)&&!ipc_active(1)&&ipc_active(2));
 assert(niri_event("{\"WorkspaceActivated\":{\"id\":21,\"focused\":true}}"));
 assert(ipc_count()==3&&!ipc_active(0)&&ipc_active(1)&&!ipc_active(2));
 assert(ipc_view_output("eDP-1")==1&&monitors[selected_monitor()].active==10&&!monitors[selected_monitor()].focused&&!*ipc_title());
 assert(ipc_active(0));
 assert(ipc_view_output("DP-2")==1&&monitors[selected_monitor()].active==21&&monitors[selected_monitor()].focused);
 assert(!ipc_active(0)&&ipc_active(1));
 assert(niri_event("{\"WorkspacesChanged\":{\"workspaces\":["
  "{\"id\":10,\"idx\":1,\"output\":\"eDP-1\",\"is_active\":false,\"is_focused\":false},"
  "{\"id\":21,\"idx\":2,\"output\":\"eDP-1\",\"is_active\":true,\"is_focused\":true}]}}"));
 assert(monitor_count==1&&ipc_view_output("DP-2")==0);
 assert(ipc_count()==2&&!ipc_active(0)&&ipc_active(1));
 assert(ipc_view_output("eDP-1")==1&&monitors[selected_monitor()].active==21);
 assert(ipc_count()==2&&!ipc_active(0)&&ipc_active(1));
 assert(niri_event("{\"WorkspacesChanged\":{\"workspaces\":[{\"id\":21,\"idx\":1,\"output\":null,\"is_active\":true,\"is_focused\":true}]}}"));
 assert(monitor_count==0&&ipc_view_output("eDP-1")==0);
 assert(ipc_count()==1&&ipc_active(0));
 ipc_close();
 kind=2;
 struct json_object*m=json_tokener_parse("[{\"id\":5,\"name\":\"DP-2\",\"activeWorkspace\":{\"id\":2},\"focused\":true}]");
 read_monitors(m);json_object_put(m);
 assert(ipc_view_output("DP-2")==1&&monitors[selected_monitor()].active==2);
 kind=1;assert(ipc_view_output("DP-2")==0);
 ipc_close();kind=0;
}
int main(void){
 check_niri_focus();
 niri_event("{\"WorkspacesChanged\":{\"workspaces\":[{\"id\":42,\"idx\":1,\"is_focused\":true},{\"id\":43,\"idx\":2,\"is_focused\":false}]}}");
 assert(ipc_count()==2 && ipc_active(0) && !strcmp(ipc_label(1),"2"));
 niri_event("{\"WorkspaceActivated\":{\"id\":43,\"focused\":true}}");
 assert(ipc_active(1) && !ipc_active(0));
 niri_event("{\"KeyboardLayoutsChanged\":{\"keyboard_layouts\":{\"names\":[\"English (US)\",\"Russian\"],\"current_idx\":0}}}");
 assert(!strcmp(ipc_layout(),"English (US)"));
 niri_event("{\"KeyboardLayoutSwitched\":{\"idx\":1}}");
 assert(!strcmp(ipc_layout(),"Russian"));
 niri_event("{\"WindowsChanged\":{\"windows\":[{\"id\":7,\"title\":\"Test Window\",\"is_focused\":true}]}}");
 assert(!strcmp(ipc_title(),"Test Window"));
 niri_event("{\"WindowClosed\":{\"id\":7}}");assert(!strcmp(ipc_title(),""));
 assert(!niri_event("{\"UnknownFutureEvent\":{}}")); assert(ipc_count()==2);
 ipc_close();assert(ipc_count()==0 && !strcmp(ipc_layout(),"—"));
 struct json_object*a=json_tokener_parse("[{\"id\":4},{\"id\":2}]");
 read_ws(a,4,false);assert(ipc_count()==2 && ipc_active(1) && !strcmp(ipc_label(0),"2"));json_object_put(a);
 a=json_tokener_parse("[{\"address\":\"0x2a\",\"mapped\":true,\"class\":\"telegram\",\"title\":\"Test\"},{\"address\":\"0x2b\",\"mapped\":true,\"hidden\":true},{\"address\":\"invalid\",\"mapped\":true}]");
 read_tasks(a,"0x2a");assert(ipc_task_count()==1 && ipc_task_active(0) && !strcmp(ipc_task_class(0),"telegram"));json_object_put(a);
 a=json_tokener_parse("{\"id\":4,\"tiledLayout\":\"scrolling\"}");read_wm_layout(a);assert(!strcmp(ipc_wm_layout(),"scrolling"));json_object_put(a);
 a=json_tokener_parse("{\"id\":5,\"tiledLayout\":\"dwindle\",\"layout\":\"scrolling\"}");read_wm_layout(a);assert(!strcmp(ipc_wm_layout(),"dwindle"));json_object_put(a);
 a=json_tokener_parse("{\"id\":6,\"tiledLayout\":\"unknown\"}");read_wm_layout(a);assert(!*ipc_wm_layout());json_object_put(a);
 a=json_tokener_parse("[{\"address\":\"0x2a\",\"mapped\":true},{\"address\":\"0x2b\",\"mapped\":true}]");read_tasks(a,"0x2a");assert(mark_urgent("2b")&&ipc_task_urgent(1));assert(!mark_urgent("2a")&&!mark_urgent("bad!"));
 read_tasks(a,"0x2a");assert(ipc_task_urgent(1));read_tasks(a,"0x2b");assert(!ipc_task_urgent(1));json_object_put(a);
 assert(hypr_refresh_flags("custom>>sangui-layout")==8);
 assert(hypr_refresh_flags("custom>>sangui-layout-invalid")==0);
 assert(hypr_refresh_flags("workspacev2>>4,4")==3);
 assert(hypr_refresh_flags("activelayout>>keyboard,English (US)")==4);
 assert(hypr_refresh_flags("configreloaded>>")==7);
 assert(layout_poll_due(3000,0,false)&&!layout_poll_due(2999,0,false)&&!layout_poll_due(6000,0,true));
 {
  /* Workspace IDs are stable; idx is the current position within each output. */
  assert(niri_event("{\"WorkspacesChanged\":{\"workspaces\":["
   "{\"id\":12,\"idx\":1,\"output\":\"eDP-1\",\"is_active\":true,\"is_focused\":true},"
   "{\"id\":20,\"idx\":1,\"output\":\"DP-2\",\"is_active\":true,\"is_focused\":false},"
   "{\"id\":8,\"idx\":2,\"output\":\"eDP-1\",\"is_active\":false,\"is_focused\":false}]}}"));
  assert(count==3&&workspaces[0].id==20&&workspaces[1].id==12&&workspaces[2].id==8);
  assert(!strcmp(workspaces[1].label,"1")&&!strcmp(workspaces[2].label,"2")&&workspaces[1].active);
  assert(niri_event("{\"WorkspacesChanged\":{\"workspaces\":["
   "{\"id\":12,\"idx\":2,\"output\":\"eDP-1\",\"is_active\":true,\"is_focused\":true},"
   "{\"id\":8,\"idx\":1,\"output\":\"eDP-1\",\"is_active\":false,\"is_focused\":false},"
   "{\"id\":20,\"idx\":1,\"output\":\"DP-2\",\"is_active\":true,\"is_focused\":false}]}}"));
  assert(workspaces[0].id==20&&workspaces[1].id==8&&workspaces[2].id==12);
  assert(!strcmp(workspaces[1].label,"1")&&!strcmp(workspaces[2].label,"2")&&workspaces[2].active);
  assert(niri_event("{\"WorkspacesChanged\":{\"workspaces\":[{\"id\":12,\"idx\":1,\"output\":null},{\"id\":8,\"idx\":2,\"output\":null}]}}"));
  assert(count==2&&workspaces[0].id==12&&workspaces[1].id==8);
  struct json_object*a=json_tokener_parse("[{\"id\":4,\"monitor\":\"DP-2\"},{\"id\":2,\"monitor\":\"eDP-1\"}]");
  read_ws(a,4,false);assert(count==2&&workspaces[0].id==2&&workspaces[1].id==4&&workspaces[1].active);json_object_put(a);
  ipc_close();
 }
 check_niri_output_state();
 ipc_overview_fixture();
 assert(ipc_overview_count()==5&&ipc_task_count()==6);
 assert(!strcmp(ipc_overview_focused_monitor(),"eDP-1"));
 assert(!strcmp(ipc_overview_monitor(3),"DP-2"));
 assert(ipc_overview_active(0)&&ipc_overview_active(3)&&!ipc_overview_active(1));
 assert(ipc_overview_task_visible(0)&&!ipc_overview_task_visible(2)&&ipc_overview_task_visible(3));
 unsigned rev=ipc_view_revision();
 assert(overview_move_valid("0x1",1,2,rev));
 assert(!overview_move_valid("0x1",2,3,rev)&&!overview_move_valid("0x1",1,1,rev));
 assert(!overview_move_valid("0x1",1,99,rev)&&!overview_move_valid("0x1",1,2,rev+1));
 assert(!overview_move_valid("0x7",1,2,rev)&&ipc_overview_move("0x1",1,2,rev)==-1);
 ipc_close();
 puts("PASS: Niri events and Hyprland workspace/task snapshot parser");
}
