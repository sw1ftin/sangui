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
 recording_frame_observed(&s);assert(!s.recording_start_confirmed);
 s.recording_request_epoch=2;recording_frame_observed(&s);assert(s.recording_start_confirmed);
 puts("PASS: recorder requires actual mapped frame, exact output identity/geometry and live visible indicator");
}
