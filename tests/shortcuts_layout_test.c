#include "../native/host.c"
#include <assert.h>
int main(void){
 struct host s={.mode=150};
 uint64_t h=(uintptr_t)&s;
 assert(sangui_shm_shortcuts_limit(h)==600); /* unknown output: safe compatibility ceiling */
 s.outputs[0]=(struct output){.wl=(struct wl_output*)(uintptr_t)1,.logical_h=1080,.entered=true};
 s.outputs[1]=(struct output){.wl=(struct wl_output*)(uintptr_t)2,.logical_h=480};
 assert(sangui_shm_shortcuts_limit(h)==804); /* actual visible output only */
 s.outputs[0].entered=false;assert(sangui_shm_shortcuts_limit(h)==416); /* conservative pre-enter bound */
 s.outputs[1].entered=true;assert(sangui_shm_shortcuts_limit(h)==416);
 s.mode=85;assert(sangui_shm_shortcuts_limit(h)==0);
 puts("PASS: shortcut content height uses exact entered output and conservative pre-enter fallback");
}
