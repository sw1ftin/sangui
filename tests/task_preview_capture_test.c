#include "../native/host.c"
#include <assert.h>
static int streams[5],next_stream;
struct wl_display*__wrap_wl_display_connect(const char*name){
 (void)name;assert(next_stream<5);return wl_display_connect_to_fd(streams[next_stream++]);
}
static void wait_ready(void){
 uint64_t end=millis()+2000;while(!window_preview_ready()){assert(millis()<end);g_usleep(1000);}
}
static uint32_t center_pixel(cairo_surface_t*image){
 assert(image);cairo_surface_flush(image);int w=cairo_image_surface_get_width(image),h=cairo_image_surface_get_height(image),stride=cairo_image_surface_get_stride(image);
 assert(w>0&&h>0);return ((uint32_t*)(cairo_image_surface_get_data(image)+stride*(h/2)))[w/2]&0xffffff;
}
int main(int argc,char**argv){
 assert(argc==6);for(int i=0;i<5;i++)streams[i]=atoi(argv[i+1]);
 struct host s={.display=(struct wl_display*)1,.shm=(struct wl_shm*)1};
 g_setenv("HYPRLAND_INSTANCE_SIGNATURE","fixture",1);g_unsetenv("NIRI_SOCKET");
 assert(!preview_capable(&s));
 global(&s,NULL,1,"zwlr_foreign_toplevel_manager_v1",1);global(&s,NULL,2,"hyprland_toplevel_mapping_manager_v1",1);global(&s,NULL,3,"hyprland_toplevel_export_manager_v1",1);assert(!preview_capable(&s));
 global(&s,NULL,4,"hyprland_toplevel_export_manager_v1",2);assert(preview_capable(&s));
 global_remove(&s,NULL,4);assert(!preview_capable(&s));global(&s,NULL,5,"hyprland_toplevel_export_manager_v1",2);assert(preview_capable(&s));
 group_preview.count=8;group_preview.token=1;group_preview.supported=false;
 group_capture_step(0,2,true);assert(!window_preview_busy()&&next_stream==0);group_preview.supported=true;
 for(int i=0;i<8;i++)snprintf(group_preview.addresses[i],sizeof group_preview.addresses[i],"0x%x",i+1);
 // First page has completed a real frame, but page changes before consuming it.
 group_capture_step(0,2,true);assert(!window_preview_busy()&&next_stream==0);
 group_capture_presented(0,2);group_capture_step(0,2,true);wait_ready();
 group_capture_step(4,2,false);assert(!window_preview_busy()&&!sangui_shm_group_image(0)&&!sangui_shm_group_image(4));
 group_capture_step(4,2,true);assert(!window_preview_busy()&&next_stream==1);
 group_capture_presented(0,2);group_capture_step(4,2,true);assert(!window_preview_busy()&&next_stream==1);
 group_capture_presented(4,2);group_capture_step(4,2,true);wait_ready();
 group_capture_step(4,2,true);assert(center_pixel((cairo_surface_t*)(uintptr_t)sangui_shm_group_image(4))==0x3355aa);wait_ready();
 group_capture_step(4,2,true);assert(center_pixel((cairo_surface_t*)(uintptr_t)sangui_shm_group_image(5))==0xaa3355&&!window_preview_busy());
 assert(!sangui_shm_group_image(0)&&!sangui_shm_group_image(1)&&!sangui_shm_group_image(6));
 // A one-card scroll retains the still-visible image and drops only the one
 // now offscreen. New demand remains disarmed pending actual presentation.
 uint64_t retained=sangui_shm_group_image(5);group_capture_step(5,2,true);
 assert(!sangui_shm_group_image(4)&&sangui_shm_group_image(5)==retained&&!window_preview_busy()&&next_stream==3);
 // A later page receives a failed frame; its real identity remains selectable,
 // but it has no image and no endless retry.
 group_capture_step(6,2,true);assert(!window_preview_busy()&&next_stream==3);
 group_capture_presented(6,2);group_capture_step(6,2,true);wait_ready();group_capture_step(6,2,true);wait_ready();group_capture_step(6,2,true);
 assert(center_pixel((cairo_surface_t*)(uintptr_t)sangui_shm_group_image(6))==0x22bb44);
 assert(group_preview.supported&&!window_preview_busy()&&!sangui_shm_group_image(7)&&sangui_shm_group_capture_status(7)==2);
 group_capture_step(6,2,true);assert(!window_preview_busy()&&next_stream==5);
 sangui_shm_group_stop();
 s.hover_serial=91;strcpy(s.hover_task,"fixture");hover_result_token=91;hover_image=cairo_image_surface_create(CAIRO_FORMAT_RGB24,16,16);
 assert(sangui_shm_hover_height()==216&&!sangui_shm_hover_refresh((uint64_t)(uintptr_t)&s,91));
 global_remove(&s,NULL,5);assert(sangui_shm_hover_refresh((uint64_t)(uintptr_t)&s,91));
 assert(!hover_image&&sangui_shm_hover_height()==72&&!sangui_shm_hover_refresh((uint64_t)(uintptr_t)&s,91));
 sangui_shm_hover_cancel();window_preview_shutdown();
 puts("PASS: advertised capture capability, actual native page 2 thumbnails, stale result suppressed and failed image not fabricated or retried");
}
