/* Native Settings/input and connector adapter regression, no compositor access. */
#include "../native/host.c"
#include <assert.h>
#include <glib/gstdio.h>

static void click(struct host*s,int x,int y){s->click_button=0x110;s->click_x=x;s->click_y=y;}
int main(void){
 char d[]="/tmp/sangui-video-ui-XXXXXX";assert(mkdtemp(d));g_setenv("XDG_CONFIG_HOME",d,TRUE);
 cfg_load();uint64_t ui=sangui_shm_preview(900,680);assert(ui);struct host*s=host(ui);sangui_shm_mode(ui,3);s->settings_tab=7;
 struct host bar={0};bar.outputs[0]=(struct output){.owner=&bar,.wl=(struct wl_output*)1,.name=11,.entered=true};
 bar.outputs[1]=(struct output){.owner=&bar,.wl=(struct wl_output*)1,.name=22};
 output_connector(&bar.outputs[0],"DP-1");xdg_output_name(&bar.outputs[1],NULL,"HDMI-A-1");
 uint64_t h=(uint64_t)(uintptr_t)&bar;
 assert(sangui_shm_video_sync(h,ui)==1&&cfg_video_output_count()==2);
 uint32_t first=sangui_shm_video_output_id(h,0);assert(first&&sangui_shm_video_output_id(h,1)!=first);
 click(s,settings_origin(s)+510,125);assert(sangui_shm_settings_event(ui,CLICK)==1&&sangui_shm_setting_tab(ui)==17);
 assert(sangui_shm_begin(ui)==1);sangui_shm_settings(ui);sangui_shm_setting_begin(ui);
 sangui_shm_setting_draw(ui,SET_VIDEO_OUTPUT,SETTING_SELECT,0,544,150,260,32);
 sangui_shm_setting_draw(ui,SET_VIDEO_MODE,SETTING_TOGGLE,1,544,194,260,32);
 sangui_shm_setting_draw(ui,SET_VIDEO_FILE,SETTING_TEXT,2,544,238,260,32);
 sangui_shm_setting_draw(ui,SET_VIDEO_POSTER,SETTING_TEXT,3,544,282,260,32);
 sangui_shm_setting_draw(ui,SET_VIDEO_HWDEC,SETTING_TOGGLE,4,544,326,260,32);
 sangui_shm_setting_draw(ui,SET_VIDEO_RETRY,SETTING_ACTION,5,544,370,260,32);
 assert(sangui_shm_present(ui)==0);
 click(s,700,252);assert(sangui_shm_settings_event(ui,CLICK)==0&&s->setting_edit==SET_VIDEO_FILE);
 strcpy(s->edit_value,"https://invalid.example/a.mp4");s->keycode=1;assert(sangui_shm_settings_event(ui,KEY)==0&&s->setting_edit==SET_VIDEO_FILE);
 char path[256];snprintf(path,sizeof path,"%s/a ' b; &.mp4",d);assert(g_file_set_contents(path,"fixture",7,NULL));
 strcpy(s->edit_value,path);s->keycode=1;assert(sangui_shm_settings_event(ui,KEY)==1&&!s->setting_edit);
 s->setting_visual=false;assert(!cfg_video_enabled("DP-1")&&!cfg_wallpaper_managed());
 click(s,700,210);assert(sangui_shm_settings_event(ui,CLICK)==1&&cfg_video_enabled("DP-1"));
 assert(!cfg_video_enabled("HDMI-A-1")&&!cfg_wallpaper_managed());
 uint64_t selection=sangui_shm_video_selection(h,0);assert((selection&1)&&!(selection&2));
 click(s,700,340);assert(sangui_shm_settings_event(ui,CLICK)==1&&cfg_video_hwdec("DP-1"));
 assert(sangui_shm_video_selection(h,0)&2);
 unsigned char buf[256];int n=sangui_shm_video_path(h,0,buf,sizeof buf);assert(n==(int)strlen(path)&&!memcmp(buf,path,(size_t)n));
 assert(sangui_shm_video_phase(h,0,2)==1&&cfg_video_phase("DP-1")==2);
 click(s,700,386);assert(sangui_shm_settings_event(ui,CLICK)==1);
 assert(sangui_shm_video_selection(h,0)>selection);
 click(s,700,166);assert(sangui_shm_settings_event(ui,CLICK)==0&&s->setting_dropdown==SET_VIDEO_OUTPUT);
 assert(sangui_shm_begin(ui)==1);sangui_shm_setting_popup(ui,544,186,260,64);assert(sangui_shm_present(ui)==0);
 click(s,700,226);assert(sangui_shm_settings_event(ui,CLICK)==1&&!strcmp(cfg_video_selected(),"HDMI-A-1"));
 click(s,700,252);assert(sangui_shm_settings_event(ui,CLICK)==0&&s->setting_edit==SET_VIDEO_FILE);
 // Output change cancels in-progress path entry instead of applying it to another connector.
 bar.outputs[1].wl=NULL;assert(sangui_shm_video_sync(h,ui)==1&&!s->setting_edit&&!strcmp(cfg_video_selected(),"DP-1"));
 assert(!sangui_shm_video_output_id(h,1));bar.outputs[0].connector[0]=0;output_connector(&bar.outputs[0],"DP-1");assert(sangui_shm_video_output_id(h,0)!=first);
 char*poster=g_build_filename(d,"poster.png",NULL);cairo_surface_t*im=cairo_image_surface_create(CAIRO_FORMAT_RGB24,32,32);cairo_t*cr=cairo_create(im);cairo_set_source_rgb(cr,0,0.8,0.2);cairo_paint(cr);cairo_destroy(cr);assert(cairo_surface_write_to_png(im,poster)==CAIRO_STATUS_SUCCESS);cairo_surface_destroy(im);
 assert(!cfg_video_set_path("DP-1",1,poster));assert(!cfg_video_palette_path());cfg_toggle_wallpaper();cfg_set_color_source(1);
 uint32_t pixels[1024];assert(sangui_shm_palette_pixels(pixels,1024)==1024);assert((pixels[0]&0x00ff00)>0x00bb00&&(pixels[0]&0xff0000)==0);
 cfg_toggle_wallpaper();assert(!cfg_video_palette_path());sangui_shm_close(ui);cfg_close();wallpaper_clear();
 g_remove(path);g_remove(poster);g_free(poster);char*ini=g_build_filename(d,"sangui","config.ini",NULL);g_remove(ini);g_free(ini);char*sub=g_build_filename(d,"sangui",NULL);g_rmdir(sub);g_free(sub);g_rmdir(d);
 puts("video native UI: select, persist, explicit activation, exact output, retry, hotplug cancel and poster palette passed");return 0;
}
