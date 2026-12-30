#include "../native/ipc.c"
#include <assert.h>
#include <poll.h>
static void check_overview_fullscreen_event(void){
 ipc_overview_fixture();
 int events[2];assert(socketpair(AF_UNIX,SOCK_STREAM,0,events)==0);eventfd=events[0];
 assert(fcntl(eventfd,F_SETFL,fcntl(eventfd,F_GETFL)|O_NONBLOCK)==0);
 /* No live Hyprland endpoint: refresh deliberately fails. The event alone
    must invalidate every previous capture and drag epoch. */
 hyprpath[0]=0;
 unsigned old=ipc_view_revision();assert(ipc_overview_supported()&&ipc_overview_task_visible(0));
 assert(write(events[1],"fullscreen>>1\n",14)==14);
 assert(ipc_events()&&ipc_view_revision()!=old);
 assert(!ipc_overview_capture_valid(0,old));
 close(events[1]);ipc_close();
}
static void check_overview_capture(void){
 struct json_object*c=json_tokener_parse("[{\"address\":\"0x1\",\"mapped\":true,\"monitor\":1,\"workspace\":{\"id\":7}},{\"address\":\"0x2\",\"mapped\":true,\"hidden\":true,\"monitor\":1,\"workspace\":{\"id\":7}}]");
 struct json_object*m=json_tokener_parse("[{\"id\":1,\"activeWorkspace\":{\"id\":7},\"specialWorkspace\":{\"id\":0}},{\"id\":2,\"activeWorkspace\":{\"id\":8},\"specialWorkspace\":{\"id\":0}}]");
 assert(overview_fresh_visible(c,m,"0x1",7));
 assert(!overview_fresh_visible(c,m,"0x2",7));
 assert(!overview_fresh_visible(c,m,"0x1",8));
 assert(!overview_fresh_visible(c,NULL,"0x1",7));
 assert(!overview_fresh_visible(NULL,m,"0x1",7));
 struct json_object*peer=json_object_array_get_idx(c,1);
 json_object_object_add(peer,"hidden",json_object_new_boolean(false));
 json_object_object_add(peer,"fullscreen",json_object_new_int(2));
 assert(!overview_fresh_visible(c,m,"0x1",7));
 json_object_object_add(peer,"fullscreen",json_object_new_int(0));
 assert(overview_fresh_visible(c,m,"0x1",7));
 json_object_object_add(field(json_object_array_get_idx(m,0),"specialWorkspace"),"id",json_object_new_int(-99));
 assert(!overview_fresh_visible(c,m,"0x1",7));
 json_object_put(c);json_object_put(m);
}
#include <sys/wait.h>
static void check_overview_move_wire(bool legacy){
 ipc_overview_fixture();
 char dir[]="/tmp/sangui-ipc-XXXXXX";assert(mkdtemp(dir));
 snprintf(hyprpath,sizeof hyprpath,"%s/ipc",dir);
 int listenfd=socket(AF_UNIX,SOCK_STREAM,0);
 if(listenfd<0&&(errno==EPERM||errno==EACCES)&&!getenv("CI")){
   fprintf(stderr,"SKIP: UNIX listening sockets disabled by local sandbox\n");rmdir(dir);ipc_close();return;
 }
 assert(listenfd>=0);
 struct sockaddr_un a={.sun_family=AF_UNIX};strcpy(a.sun_path,hyprpath);
 assert(bind(listenfd,(struct sockaddr*)&a,sizeof a)==0&&listen(listenfd,4)==0);
 int events[2];assert(socketpair(AF_UNIX,SOCK_STREAM,0,events)==0);eventfd=events[0];
 assert(fcntl(eventfd,F_SETFL,fcntl(eventfd,F_GETFL)|O_NONBLOCK)==0);
 pid_t pid=fork();assert(pid>=0);
 if(pid==0){
   alarm(5);close(events[0]);close(events[1]);
   const char*q[]={"j/clients","j/workspaces","/dispatch hl.dsp.window.move({ window = \"address:0x1\", workspace = \"2\", follow = false })","/dispatch movetoworkspacesilent 2,address:0x1"};
   const char*r[]={"[{\"address\":\"0x1\",\"mapped\":true,\"workspace\":{\"id\":1}}]","[{\"id\":1},{\"id\":2}]",legacy?"unknown dispatcher":"ok","ok"};
   for(int j=0;j<(legacy?4:3);j++){
     int fd=accept(listenfd,NULL,NULL);assert(fd>=0);
     char data[256]={0};size_t n=0;ssize_t sz=0;
     while(n<sizeof data-1&&(sz=read(fd,data+n,sizeof data-1-n))>0)n+=(size_t)sz;
     assert(!strcmp(data,q[j]));
     assert(write(fd,r[j],strlen(r[j]))==(ssize_t)strlen(r[j]));
     close(fd);
   }
   close(listenfd);_exit(0);
 }
 close(listenfd);
 unsigned revision=ipc_view_revision();
 assert(ipc_overview_move("0x1",1,2,revision+1)==-1); // No IPC for stale drag.
 assert(ipc_overview_move("0x1",1,2,revision)==0);
 close(events[1]);
 int status;assert(waitpid(pid,&status,0)==pid&&WIFEXITED(status)&&WEXITSTATUS(status)==0);
 ipc_close();unlink(hyprpath);rmdir(dir);
}
static void check_niri_tasks(void){
 ipc_close();kind=1;
 assert(niri_event("{\"WorkspacesChanged\":{\"workspaces\":[{\"id\":10,\"idx\":1,\"output\":\"eDP-1\",\"is_active\":true,\"is_focused\":true},{\"id\":20,\"idx\":1,\"output\":\"DP-2\",\"is_active\":true}]}}"));
 assert(niri_event("{\"WindowsChanged\":{\"windows\":[{\"id\":7,\"title\":\"Editor\",\"app_id\":\"org.example.Editor\",\"workspace_id\":10,\"is_focused\":true},{\"id\":8,\"title\":\"Terminal\",\"app_id\":\"org.example.Terminal\",\"workspace_id\":20}]}}"));
 assert(ipc_task_snapshot_valid()&&ipc_task_count()==2);
 int a=ipc_task_index("niri:7"),b=ipc_task_index("niri:8");assert(a>=0&&b>=0&&a!=b);
 assert(!strcmp(ipc_task_class(a),"org.example.Editor")&&ipc_task_active(a));
 assert(ipc_view_output("DP-2")&&ipc_task_on_output(b)&&!ipc_task_on_output(a));
 unsigned rev=ipc_task_revision();
 assert(niri_event("{\"WindowFocusChanged\":{\"id\":8}}")&&ipc_task_revision()!=rev&&ipc_task_active(ipc_task_index("niri:8")));
 assert(niri_event("{\"WindowClosed\":{\"id\":7}}")&&ipc_task_index("niri:7")<0);
 assert(ipc_task_index("niri:08")<0&&ipc_task_index("0x8")<0&&ipc_task_index("niri:8;focus")<0);
 assert(niri_event("{\"WindowFocusChanged\":{\"id\":8}}junk")&&niri_stream_invalid&&!ipc_task_snapshot_valid()&&!ipc_task_count());
 ipc_close();assert(!ipc_task_snapshot_valid()&&!ipc_task_count());kind=0;
}
static void check_niri_task_wire(void){
 ipc_close();kind=1;
 assert(niri_event("{\"WindowsChanged\":{\"windows\":[{\"id\":7,\"app_id\":\"fixture\",\"workspace_id\":10}]}}"));
 assert(!ipc_task_snapshot_valid());
 assert(niri_event("{\"WorkspacesChanged\":{\"workspaces\":[{\"id\":10,\"idx\":1,\"output\":\"DP-1\",\"is_active\":true}]}}"));assert(ipc_task_snapshot_valid());
 assert(niri_event("{\"KeyboardLayoutsChanged\":{\"keyboard_layouts\":{\"names\":[\"English\",\"Russian\"],\"current_idx\":0}}}"));
 char dir[]="/tmp/sangui-niri-XXXXXX";assert(mkdtemp(dir));snprintf(niri,sizeof niri,"%s/ipc",dir);
 int listenfd=socket(AF_UNIX,SOCK_STREAM,0);
 if(listenfd<0&&(errno==EPERM||errno==EACCES)&&!getenv("CI")){fprintf(stderr,"SKIP: UNIX listening sockets disabled by local sandbox\n");rmdir(dir);ipc_close();kind=0;return;}
 assert(listenfd>=0);
 struct sockaddr_un a={.sun_family=AF_UNIX};strcpy(a.sun_path,niri);
 assert(bind(listenfd,(struct sockaddr*)&a,sizeof a)==0&&listen(listenfd,4)==0);
 eventfd=dial_niri(niri,true);assert(eventfd>=0&&fcntl(eventfd,F_SETFL,fcntl(eventfd,F_GETFL)|O_NONBLOCK)==0);
 int eventsfd=accept(listenfd,NULL,NULL);assert(eventsfd>=0&&niri_quiescent());
 /* A partial queued event must prevent all actions, even before its membership is known. */
 const char*part="{\"FutureEvent\":";assert(write(eventsfd,part,strlen(part))==(ssize_t)strlen(part));
 assert(!niri_quiescent()&&ipc_task_focus_address("niri:7")<0&&used>0);
 assert(ipc_focus(0)<0&&!ipc_keyboard_layout_cycle());
 assert(write(eventsfd,"{} }\n",5)==5);ipc_events();assert(niri_quiescent());
 pid_t pid=fork();assert(pid>=0);
 if(!pid){
  alarm(5);const char*expected[]={"{\"Action\":{\"FocusWindow\":{\"id\":7}}}\n","{\"Action\":{\"CloseWindow\":{\"id\":7}}}\n","{\"Action\":{\"SwitchLayout\":{\"layout\":\"Next\"}}}\n"};
  for(int i=0;i<3;i++){int fd=accept(listenfd,NULL,NULL);assert(fd>=0);char q[180]={0};size_t n=0;ssize_t k;while(n<sizeof q-1&&(k=read(fd,q+n,sizeof q-1-n))>0){n+=(size_t)k;if(memchr(q,'\n',n))break;}assert(!strcmp(q,expected[i]));const char*r=i==1?"{\"Err\":\"closed\"}\n":"{\"Ok\":\"Handled\"}\n";assert(write(fd,r,strlen(r))==(ssize_t)strlen(r));close(fd);}
  _exit(0);
 }
 assert(ipc_task_focus_address("niri:7")==0);assert(ipc_task_close_address("niri:7")==-1);
 assert(ipc_keyboard_layout_cycle_can()&&ipc_keyboard_layout_cycle());
 assert(ipc_task_focus_address("niri:8")<0&&ipc_task_close_address("0x7")<0);
 int status;assert(waitpid(pid,&status,0)==pid&&WIFEXITED(status)&&WEXITSTATUS(status)==0);
 /* An endpoint replacement cannot reuse the still-connected event stream's IDs. */
 assert(unlink(niri)==0);int replacement=socket(AF_UNIX,SOCK_STREAM,0);assert(replacement>=0&&bind(replacement,(struct sockaddr*)&a,sizeof a)==0&&listen(replacement,1)==0);
 assert(dial_niri(niri,false)<0&&ipc_task_focus_address("niri:7")<0);struct pollfd pending={.fd=replacement,.events=POLLIN};assert(poll(&pending,1,0)==0);
 close(replacement);close(listenfd);close(eventsfd);assert(ipc_task_focus_address("niri:7")<0);ipc_close();unlink(niri);rmdir(dir);kind=0;
}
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
static void wait_ipc_retry(void){
 int wait=ipc_timeout(-1);assert(wait>=0&&wait<=1000&&ipc_timeout(0)==0);
 while(wait>0){assert(poll(NULL,0,wait)>=0);wait=ipc_timeout(-1);}
}
static int mock_niri_client(int listener,const char*snapshot){
 int c=accept(listener,NULL,NULL);assert(c>=0);
 const char request[]="\"EventStream\"\n";char buf[sizeof request-1];
 assert(recv(c,buf,sizeof buf,MSG_WAITALL)==sizeof buf&&!memcmp(buf,request,sizeof buf));
 assert(send(c,snapshot,strlen(snapshot),MSG_NOSIGNAL)==(ssize_t)strlen(snapshot));
 return c;
}
static void check_ipc_reconnect(void){
 char dir[]="/tmp/sangui-ipc-XXXXXX";assert(mkdtemp(dir));
 struct sockaddr_un addr={.sun_family=AF_UNIX};snprintf(addr.sun_path,sizeof addr.sun_path,"%s/sock",dir);
 unsetenv("HYPRLAND_INSTANCE_SIGNATURE");setenv("NIRI_SOCKET",addr.sun_path,1);
 assert(ipc_open()==-1&&ipc_events()==0); /* Compositor socket is not ready yet. */
 int listener=socket(AF_UNIX,SOCK_STREAM,0);assert(listener>=0);
 assert(bind(listener,(struct sockaddr*)&addr,sizeof addr)==0&&listen(listener,1)==0);
 wait_ipc_retry();assert(ipc_events()&&ipc_fd()>=0&&ipc_timeout(-1)==-1);
 int c=mock_niri_client(listener,"{\"Ok\":\"Handled\"}\n"
  "{\"WorkspacesChanged\":{\"workspaces\":[{\"id\":10,\"idx\":1,\"is_focused\":true}]}}\n"
  "{\"WindowsChanged\":{\"windows\":[{\"id\":7,\"title\":\"Before\",\"is_focused\":true}]}}\n");
 assert(ipc_events()&&count==1&&workspaces[0].id==10&&!strcmp(ipc_title(),"Before"));
 const char partial[]="{\"WindowOpenedOrChanged\":";
 assert(send(c,partial,sizeof partial-1,MSG_NOSIGNAL)==sizeof partial-1);
 assert(!ipc_events()&&used>0);
 close(c);assert(ipc_events()&&ipc_fd()==-1&&count==0&&!*ipc_title()&&used==0);
 wait_ipc_retry();assert(ipc_events()&&ipc_fd()>=0&&ipc_timeout(-1)==-1);
 c=mock_niri_client(listener,"{\"Ok\":\"Handled\"}\n"
  "{\"WorkspacesChanged\":{\"workspaces\":[{\"id\":20,\"idx\":2,\"is_focused\":true}]}}\n"
  "{\"WindowsChanged\":{\"windows\":[{\"id\":8,\"title\":\"After\",\"is_focused\":true}]}}\n");
 assert(ipc_events()&&count==1&&workspaces[0].id==20&&!strcmp(ipc_title(),"After"));
 close(c);assert(ipc_events()&&ipc_timeout(-1)>=0);
 ipc_close();assert(ipc_timeout(-1)==-1&&ipc_events()==0);
 close(listener);unlink(addr.sun_path);rmdir(dir);
 unsetenv("NIRI_SOCKET");assert(ipc_open()==-1&&ipc_timeout(-1)==-1);
}
static void check_keyboard_cycle_cache(void){
 const char*wire="{\"mice\":[],\"keyboards\":[{\"name\":\"main-keyboard\",\"layout\":\"us,ru\",\"active_keymap\":\"Russian\",\"active_layout_index\":1,\"main\":true}]}";
 InputSnapshot snapshot;assert(!input_devices_parse(wire,strlen(wire),&snapshot));
 int events[2];assert(!socketpair(AF_UNIX,SOCK_STREAM,0,events));eventfd=events[0];kind=2;strcpy(hyprpath,"/tmp/fixture-not-a-compositor");
 keyboard_snapshot(&snapshot);assert(!strcmp(ipc_layout(),"Russian")&&ipc_keyboard_layout_cycle_can());
 char long_label[192];memset(long_label,'A',sizeof long_label);long_label[191]=0;
 assert(!keyboard_layout_label(long_label,sizeof long_label)&&!strcmp(ipc_layout(),"Russian"));
 long_label[127]=0;assert(keyboard_layout_label(long_label,sizeof long_label)&&strlen(ipc_layout())==127);
 keyboard_snapshot(&snapshot);assert(!strcmp(ipc_layout(),"Russian"));
 kind=1;assert(!ipc_keyboard_layout_cycle_can()&&!ipc_keyboard_layout_cycle());kind=2;
 snapshot.devices[0].active_index=-1;keyboard_snapshot(&snapshot);assert(!ipc_keyboard_layout_cycle_can()&&!ipc_keyboard_layout_cycle());
 close(events[1]);ipc_close();
}
static void check_cursor(void){
 double x=0,y=0;
 struct json_object*cursor=json_tokener_parse("{\"x\":-1920.5,\"y\":120}");
 assert(cursor_coordinates(cursor,&x,&y)&&x==-1920.5&&y==120);json_object_put(cursor);
 const char*invalid_cursor[]={"{}","{\"x\":\"3\",\"y\":2}","{\"x\":1e100,\"y\":0}","{\"x\":1,\"y\":null}"};
 for(int i=0;i<4;i++){cursor=json_tokener_parse(invalid_cursor[i]);assert(!cursor_coordinates(cursor,&x,&y));json_object_put(cursor);}
 assert(!ipc_cursor_position(&x,&y));
}
static void check_mango_snapshot(void){
 ipc_close();kind=3;eventfd=epoll_create1(EPOLL_CLOEXEC);assert(eventfd>=0);
 int stream[2][2];for(int i=0;i<2;i++){assert(socketpair(AF_UNIX,SOCK_STREAM,0,stream[i])==0);mango_feeds[i].fd=stream[i][0];struct epoll_event e={.events=EPOLLIN|EPOLLRDHUP,.data.u32=(unsigned)i};assert(epoll_ctl(eventfd,EPOLL_CTL_ADD,stream[i][0],&e)==0);}
 const char*m="{\"monitors\":[{\"name\":\"DP-1\",\"active\":true,\"active_tags\":[1,2],\"tags\":[{\"index\":1,\"is_active\":true},{\"index\":2,\"is_active\":true}],\"keyboardlayout\":\"US\",\"layout_symbol\":\"tile\"},{\"name\":\"DP-2\",\"active\":false,\"active_tags\":[2],\"tags\":[{\"index\":1,\"is_active\":false},{\"index\":2,\"is_active\":true}]}]}\n";
 const char*c="{\"clients\":[{\"id\":42,\"foreign_toplevel_id\":\"fixture-42\",\"monitor\":\"DP-1\",\"tags\":[1,2],\"title\":\"Editor\",\"appid\":\"editor\",\"is_visible\":true,\"is_focused\":true,\"is_urgent\":false},{\"id\":43,\"foreign_toplevel_id\":\"fixture-43\",\"monitor\":\"DP-2\",\"tags\":[2],\"title\":\"Terminal\",\"appid\":\"term\",\"is_visible\":true,\"is_focused\":false,\"is_urgent\":true}]}\n";
 assert(write(stream[0][1],m,strlen(m))==(ssize_t)strlen(m));assert(ipc_events()&&!ipc_task_snapshot_valid());
 size_t cut=strlen(c)/2;assert(write(stream[1][1],c,cut)==(ssize_t)cut);assert(!ipc_events()&&!ipc_task_snapshot_valid());
 assert(write(stream[1][1],c+cut,strlen(c)-cut)==(ssize_t)(strlen(c)-cut));assert(ipc_events()&&ipc_task_snapshot_valid());
 assert(ipc_view_output("DP-1")&&ipc_count()==2&&ipc_active(0)&&ipc_active(1));assert(ipc_workspace_read_only()&&ipc_focus(1)==-1);assert(ipc_task_index("mango:42")==0&&ipc_task_index("0x42")==-1&&ipc_task_on_output(0)&&!ipc_task_on_output(1));assert(!strcmp(ipc_title(),"Editor")&&!strcmp(ipc_layout(),"US"));
 assert(ipc_view_output("DP-2")&&ipc_count()==2&&!ipc_active(0)&&ipc_active(1));assert(ipc_task_urgent(1)&&!ipc_task_on_output(0)&&ipc_task_on_output(1));assert(!ipc_overview_supported()&&!ipc_idle_supported());
 unsigned rev=ipc_task_revision();const char*bad="{\"clients\":[] } garbage\n";assert(write(stream[1][1],bad,strlen(bad))==(ssize_t)strlen(bad));assert(ipc_events()&&!ipc_task_snapshot_valid()&&ipc_task_revision()!=rev&&ipc_task_count()==0);
 close(stream[0][1]);close(stream[1][1]);ipc_close();
}
static int mango_read_command(int fd,char*out,size_t cap){size_t n=0;while(n+1<cap){ssize_t z=read(fd,out+n,1);if(z!=1)return 0;if(out[n++]=='\n'){out[n]=0;return 1;}}return 0;}
static void check_mango_wire(void){
 ipc_close();char dir[]="/tmp/sangui-mango-XXXXXX";assert(mkdtemp(dir));char path[108];snprintf(path,sizeof path,"%s/ipc",dir);
 int listener=socket(AF_UNIX,SOCK_STREAM,0);if(listener<0&&(errno==EPERM||errno==EACCES)&&!getenv("CI")){rmdir(dir);fprintf(stderr,"SKIP: private UNIX listener denied\n");return;}assert(listener>=0);
 struct sockaddr_un a={.sun_family=AF_UNIX};snprintf(a.sun_path,sizeof a.sun_path,"%s",path);
 if(bind(listener,(struct sockaddr*)&a,sizeof a)<0){assert(!getenv("CI")&&(errno==EPERM||errno==EACCES));close(listener);rmdir(dir);fprintf(stderr,"SKIP: private UNIX bind denied\n");return;}assert(listen(listener,8)==0);
 const char*mon="{\"name\":\"DP-1\",\"active\":true,\"active_tags\":[1],\"tags\":[{\"index\":1,\"is_active\":true},{\"index\":2,\"is_active\":false}],\"keyboardlayout\":\"us\",\"layout_symbol\":\"tile\"}";
 const char*client="{\"id\":42,\"foreign_toplevel_id\":\"fixture-42\",\"monitor\":\"DP-1\",\"tags\":[1],\"title\":\"Editor\",\"appid\":\"editor\",\"is_visible\":true,\"is_focused\":true,\"is_urgent\":false}";
 int finished[2];assert(pipe(finished)==0);pid_t child=fork();assert(child>=0);if(!child){close(finished[1]);alarm(8);char q[180],reply[1024];int feeds[2]={-1,-1};const char*expect[]={"get version\n","watch all-monitors\n","watch all-clients\n","get client 42\n","get client 42\n","dispatch focusid client,42\n","get client 42\n","dispatch killclient client,42\n","get cursorpos\n"};
  for(int j=0;j<9;j++){int fd=accept(listener,NULL,NULL);assert(fd>=0&&mango_read_command(fd,q,sizeof q)&&!strcmp(q,expect[j]));
   if(j==0)snprintf(reply,sizeof reply,"{\"version\":\"0.19.23\"}\n");else if(j==1)snprintf(reply,sizeof reply,"{\"monitors\":[%s]}\n",mon);else if(j==2)snprintf(reply,sizeof reply,"{\"clients\":[%s]}\n",client);else if(j==3){snprintf(reply,sizeof reply,"%s\n",client);char*f=strstr(reply,"fixture-42");assert(f);memcpy(f,"replaced42",10);}else if(j==4||j==6)snprintf(reply,sizeof reply,"%s\n",client);else if(j==8)snprintf(reply,sizeof reply,"{\"x\":524.5,\"y\":34}\n");else snprintf(reply,sizeof reply,"{\"success\":true}\n");
   assert(write(fd,reply,strlen(reply))==(ssize_t)strlen(reply));if(j==1||j==2)feeds[j-1]=fd;else close(fd);
  }char done;assert(read(finished[0],&done,1)==1);close(finished[0]);close(feeds[0]);close(feeds[1]);close(listener);_exit(0);
 }
 close(finished[0]);close(listener);unsetenv("NIRI_SOCKET");unsetenv("HYPRLAND_INSTANCE_SIGNATURE");setenv("MANGO_INSTANCE_SIGNATURE",path,1);assert(ipc_open()>=0);
 for(int i=0;i<10&&!ipc_task_snapshot_valid();i++){struct pollfd p={.fd=ipc_fd(),.events=POLLIN};assert(poll(&p,1,1000)>0);ipc_events();}
 assert(ipc_task_snapshot_valid()&&ipc_view_output("DP-1")&&ipc_count()==2);assert(ipc_task_focus_address("mango:999")==-1);assert(ipc_task_focus_address("mango:42")==-1);assert(ipc_task_focus_address("mango:42")==0);assert(ipc_task_close_address("mango:42")==0);assert(ipc_workspace_read_only()&&ipc_focus(1)==-1);double x,y;assert(ipc_cursor_position(&x,&y)&&x==524.5&&y==34);
 assert(mango_peer>0&&unlink(path)==0);int replacement=socket(AF_UNIX,SOCK_STREAM,0);assert(replacement>=0&&bind(replacement,(struct sockaddr*)&a,sizeof a)==0&&listen(replacement,1)==0);
 assert(mango_dial()<0&&ipc_task_focus_address("mango:42")<0);struct pollfd pending={.fd=replacement,.events=POLLIN};assert(poll(&pending,1,0)==0);
 close(replacement);assert(write(finished[1],"x",1)==1);close(finished[1]);
 int status;assert(waitpid(child,&status,0)==child&&WIFEXITED(status)&&WEXITSTATUS(status)==0);assert(ipc_events()&&!ipc_task_snapshot_valid());assert(ipc_task_focus_address("mango:42")==-1);ipc_close();unsetenv("MANGO_INSTANCE_SIGNATURE");unlink(path);rmdir(dir);
}
int main(int argc,char**argv){check_mango_snapshot();check_mango_wire();
 check_keyboard_cycle_cache();
 if(argc==2&&!strcmp(argv[1],"--keyboard-cycle"))return 0;
 check_cursor();if(argc==2&&!strcmp(argv[1],"cursor-only"))return 0;
 {
  int pair[2];assert(socketpair(AF_UNIX,SOCK_STREAM,0,pair)==0);
  kind=2;strcpy(hyprpath,"/tmp/fixture-not-a-compositor");eventfd=pair[0];
  assert(ipc_idle_supported());
  assert(send(pair[1],"event",5,0)==5);assert(ipc_idle_supported());
  assert(shutdown(pair[1],SHUT_WR)==0);assert(!ipc_idle_supported());
  close(pair[1]);assert(!ipc_idle_supported());ipc_close();
  assert(!ipc_idle_supported());kind=0;
 }
 check_niri_focus();
 check_niri_tasks();
 check_niri_task_wire();
 check_overview_capture();
 check_overview_fullscreen_event();
 check_overview_move_wire(false);
 check_overview_move_wire(true);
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
 check_ipc_reconnect();
 puts("PASS: Niri events and Hyprland workspace/task snapshot parser");
}
