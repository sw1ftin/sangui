/* The socketpair compositor never opens a desktop clipboard. Exercise the
 * actual root lifecycle adapter, not only the standalone data-control code. */
#define main standalone_wire_test
#include "../clipboard/tests/mock_wayland.c"
#undef main
#include "../native/clipboard_bridge.h"
#include <stdio.h>
int main(void){
 struct clip_target pin={200,17},delete={300,17},different={200,18};
 assert(shell_clip_click_valid(true,true,6,6,6,pin,pin));
 assert(!shell_clip_click_valid(false,true,6,6,6,pin,pin));
 assert(!shell_clip_click_valid(true,true,6,7,7,pin,pin));
 assert(!shell_clip_click_valid(true,true,6,6,7,pin,pin));
 assert(!shell_clip_click_valid(true,true,6,6,6,pin,delete));
 assert(!shell_clip_click_valid(true,true,6,6,6,pin,different));
 struct shell_clipboard state={0};
 assert(!shell_clip_sync(&state,NULL,NULL,false));assert(!state.history.enabled&&!state.adapter);
 assert(shell_clip_sync(&state,NULL,NULL,true));assert(state.history.enabled&&!state.adapter);
 assert(shell_clip_sync(&state,NULL,NULL,false));assert(!state.history.enabled&&!state.adapter);
 int sock[2];assert(!socketpair(AF_UNIX,SOCK_STREAM,0,sock));pid_t pid=fork();assert(pid>=0);
 if(!pid){close(sock[0]);server(sock[1]);}
 close(sock[1]);struct wl_display *d=wl_display_connect_to_fd(sock[0]);assert(d);
 struct wl_registry *r=wl_display_get_registry(d);struct globals g={0};wl_registry_add_listener(r,&reg_listener,&g);
 assert(wl_display_roundtrip(d)>=0);assert(g.seat&&g.ext);
 state.global=g.ext;
 assert(!shell_clip_sync(&state,r,g.seat,false));assert(!state.adapter&&!state.history.count);
 assert(wl_display_roundtrip(d)>=0);assert(!state.history.count);
 assert(shell_clip_sync(&state,r,g.seat,true));assert(clip_wayland_available(state.adapter));
 assert(wl_display_roundtrip(d)>=0);assert(wl_display_roundtrip(d)>=0);
 for(int i=0;i<10&&!state.history.count;i++){shell_clip_tick(&state,now());usleep(1000);}
 assert(state.history.count==1&&state.history.items[0].size==12&&!memcmp(state.history.items[0].data,"fixture text",12));
 assert(clip_wayland_restore(state.adapter,state.history.items[0].id,now()));
 assert(wl_display_roundtrip(d)>=0);assert(wl_display_roundtrip(d)>=0);
 shell_clip_tick(&state,now());assert(state.history.count==1);
 assert(shell_clip_sync(&state,r,g.seat,false));assert(!state.adapter&&!state.history.enabled&&!state.history.count&&!state.history.bytes);
 wl_display_roundtrip(d);shell_clip_detach(&state);
 wl_seat_destroy(g.seat);wl_registry_destroy(r);wl_display_disconnect(d);
 int status;assert(waitpid(pid,&status,0)==pid&&WIFEXITED(status)&&WEXITSTATUS(status)==0);
 puts("PASS: root clipboard opt-in, pipe capture, explicit restore, sensitive offer filtering, disable and stale click rejection");
}
