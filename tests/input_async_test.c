#include "../native/input_bridge.c"
#include <assert.h>
int main(void){
    g_unsetenv("HYPRLAND_INSTANCE_SIGNATURE");g_unsetenv("NIRI_SOCKET");
    uint64_t task=sangui_shm_input_load_start();assert(task);int state=0;
    for(int i=0;i<2000&&!state;i++){state=sangui_shm_input_load_poll(task);if(!state)g_usleep(1000);}
    assert(state==-1&&sangui_shm_input_count()==0);
    task=sangui_shm_input_load_start();assert(task);sangui_shm_input_load_cancel(task);g_usleep(20000);
    puts("PASS: detached bounded read task returns unavailable and safely cancels with no compositor endpoint");return 0;
}
