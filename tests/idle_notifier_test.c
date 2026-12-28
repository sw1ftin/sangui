#include "../native/idle_manager.c"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
int cfg_idle_setting(int i){return I.cfg[i];}
int ipc_idle_supported(void){return 1;}
int ipc_idle_dpms(int on){(void)on;assert(!"fixture attempted actual DPMS");return -1;}
int sangui_lock_launch_observed(void){assert(!"fixture attempted actual lock");return -1;}
bool sangui_lock_confirmed(void){return false;}
int sangui_lock_observer_fd(void){return -1;}
void sangui_shm_cc_snapshot(int*out,uint64_t len){memset(out,0,len*sizeof *out);}
int main(int argc,char**argv){
 assert(argc==2);I.display=wl_display_connect_to_fd(atoi(argv[1]));assert(I.display);
 I.registry=wl_display_get_registry(I.display);assert(I.registry);
 assert(wl_registry_add_listener(I.registry,&registry_listener,NULL)==0);
 assert(wl_display_roundtrip(I.display)>=0&&I.seat&&I.notifier&&!I.broken);
 int config[]={1,300,600,0,180,300,90};memcpy(I.cfg,config,sizeof config);
 I.source=0;rearm();assert(wl_display_roundtrip(I.display)>=0);
 assert(I.engine.idled==3&&!I.resumed&&I.timer[0]&&I.timer[1]&&!I.timer[2]);
 assert(wl_display_roundtrip(I.display)>=0&&I.resumed);
 I.source=1;rearm();assert(wl_display_roundtrip(I.display)>=0);
 assert(I.engine.idled==7&&I.timer[0]&&I.timer[1]&&I.timer[2]);
 I.caffeine=true;rearm();assert(wl_display_roundtrip(I.display)>=0);
 assert(!I.timer[0]&&!I.timer[1]&&!I.timer[2]&&!I.engine.idled);
 close_adapter();
 I.engine.screen_off=I.engine.restore_requested=true;I.engine.restore_due=now_ms()+1000;
 struct pollfd fds[2];int timeout=-1;assert(idle_manager_poll(fds,&timeout)==0&&timeout>0&&timeout<=1000);
 timeout=50;assert(idle_manager_poll(fds,&timeout)==0&&timeout==50);
 I.engine=(struct idle_engine){0};timeout=-1;assert(idle_manager_poll(fds,&timeout)==0&&timeout==-1);
 puts("idle notifier: real v1 binding, AC/battery timers, idled/resumed, caffeine cancellation passed");
}
