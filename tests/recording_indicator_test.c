#include "../native/host.c"
#include <assert.h>
int main(void){
 struct host s={.mode=171,.display=(struct wl_display*)(uintptr_t)1,.configured=true,.width=500,.height=160,.recording_surface_entered=1,
  .recording_target_token=42,.recording_bounds={-1920,0,1920,1080},.recording_scale=1,.recording_mode_w=1920,.recording_mode_h=1080};
 strcpy(s.recording_target,"DP-2");
 s.outputs[0]=(struct output){.wl=(struct wl_output*)(uintptr_t)1,.owner=&s,.connector_token=42,.entered=true,.scale=1,
  .logical_x=-1920,.logical_y=0,.logical_w=1920,.logical_h=1080,.logical_position_known=true,.mode_w=1920,.mode_h=1080};
 strcpy(s.outputs[0].connector,"DP-2");
 uint64_t h=(uintptr_t)&s;
 assert(!sangui_shm_recording_ready(h)); /* No actual mapped frame yet. */
 s.recording_frame_at=1;assert(sangui_shm_recording_ready(h));
 s.recording_surface_entered=0;assert(!sangui_shm_recording_ready(h));
 s.recording_surface_entered=1;s.outputs[0].logical_w=1280;assert(!sangui_shm_recording_ready(h));
 s.outputs[0].logical_w=1920;s.outputs[0].connector_token++;assert(!sangui_shm_recording_ready(h));
 s.outputs[0].connector_token=42;s.outputs[0].entered=false;assert(!sangui_shm_recording_ready(h));
 s.outputs[0].entered=true;s.pending=CLOSED;assert(!sangui_shm_recording_ready(h));
 s.pending=0;assert(sangui_shm_recording_ready(h));
 /* A frame requested before explicit Start cannot authorize recording. */
 s.recording_armed=true;s.recording_arm_epoch=2;s.recording_request_epoch=1;
 recording_frame_observed_at(&s,1000);assert(!s.recording_start_confirmed);
 s.recording_request_epoch=2;recording_frame_observed_at(&s,1100);assert(s.recording_start_confirmed);
 /* Static Finalizing frame: no pixel damage for >2.2 s, but the
    present path must request a bounded callback each heartbeat. */
 s.recording_armed=false;s.recording_heartbeat=true;s.recording_started_at=1100;s.recording_frame_requested_at=1100;
 assert(!recording_frame_due(&s,1101)&&recording_frame_due(&s,1600));
 for(uint64_t now=1600;now<=4100;now+=500){
   assert(recording_frame_due(&s,now)&&recording_frame_fresh(&s,now));
   s.recording_frame_requested_at=now;
   s.frame_callback=(struct wl_callback*)(uintptr_t)1;assert(!recording_frame_due(&s,now));
   s.frame_callback=NULL;recording_frame_observed_at(&s,now);
 }
 assert(recording_frame_fresh(&s,6300)&&!recording_frame_fresh(&s,6301));
 s.recording_heartbeat=false;assert(!recording_frame_due(&s,9000)&&recording_frame_fresh(&s,9000));
 assert(recording_selector_key(XKB_KEY_Up,false)==5&&recording_selector_key(XKB_KEY_Down,false)==6);
 assert(recording_selector_key(XKB_KEY_Return,false)==8&&recording_selector_key(XKB_KEY_Escape,false)==7);
 assert(recording_selector_key(XKB_KEY_Tab,true)==10&&recording_selector_key(XKB_KEY_Tab,false)==9);
 assert(!recording_selector_key(XKB_KEY_F1,false));
 puts("PASS: recorder requires actual mapped frame, exact output identity/geometry and live visible indicator");
}
