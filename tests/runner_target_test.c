#include "../native/host.c"
#include <assert.h>
static int streams[5],next_stream;
static double fixture_cursor_x,fixture_cursor_y;
int __wrap_ipc_cursor_position(double*x,double*y){*x=fixture_cursor_x;*y=fixture_cursor_y;return 1;}
struct wl_display*__wrap_wl_display_connect(const char*name){
 (void)name;assert(next_stream<5);return wl_display_connect_to_fd(streams[next_stream++]);
}
static void open_on(uint64_t probe,int slot,int height){
 uint32_t key=sangui_shm_panel_output_key(probe,slot);assert(key);
 int32_t size[2];assert(sangui_shm_runner_target_geometry(probe,slot,size,2)&&size[1]==height);
 uint64_t h=sangui_shm_runner_target_open(probe,slot,key,362,580);assert(h);struct host*s=host(h);
 assert(surface_connector(s)&&!strcmp(surface_connector(s),slot==1?"DP-2":"eDP-1"));
 int32_t geometry[4];assert(sangui_shm_runner_geometry(h,geometry,4)&&geometry[2]==height);
 assert(sangui_shm_runner_finish(h,1,(height-60)/2,0,-1));
 assert(wl_display_roundtrip(s->display)>=0&&s->configured&&s->width==580&&s->height==362);
 assert(s->scale==(slot==1?2:1));assert(sangui_shm_begin(h)==1);sangui_shm_fill(h,cfg_color(C_BG));sangui_shm_runner_entry(h,0);assert(!sangui_shm_present(h));
 assert(wl_display_roundtrip(s->display)>=0);sangui_shm_close(h);
}
int main(int argc,char**argv){
 assert(argc==6);for(int i=0;i<5;i++)streams[i]=atoi(argv[i+1]);cfg_load();
 uint64_t probe=sangui_shm_panel_probe();assert(probe);struct host*s=host(probe);sangui_shm_panel_primary_mark(probe,0);
 assert(s->outputs[0].logical_position_known&&s->outputs[1].logical_position_known);
 assert(s->outputs[0].logical_x==-1920&&s->outputs[1].logical_w==1280);
 assert(!panel_surfaces[0]&&!panel_surfaces[1]); // no panel on target is required
 uint32_t stale=sangui_shm_panel_output_key(probe,1);
 fixture_cursor_x=100;fixture_cursor_y=100;assert(sangui_shm_runner_target(probe)==1);
 open_on(probe,1,720);
 fixture_cursor_x=-1;assert(sangui_shm_runner_target(probe)==0);
 open_on(probe,0,1080);
 // A destination can disappear or be replaced while its own connection roundtrips.
 assert(!sangui_shm_runner_target_open(probe,1,stale,362,580));
 assert(!sangui_shm_runner_target_open(probe,1,stale,362,580));
 assert(wl_display_roundtrip(s->display)>=0&&!sangui_shm_panel_output_key(probe,1));
 assert(!sangui_shm_runner_target_open(probe,1,stale,362,580));
 fixture_cursor_x=100;assert(sangui_shm_runner_target(probe)==0);
 sangui_shm_close(probe);cfg_close();
 puts("PASS: cursor crosses mixed-scale negative-origin outputs; exact runner destination/center, no target-panel requirement, hotplug stale and replaced connector rejected");
}
