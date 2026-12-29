#include "../native/config.h"
#include <assert.h>
#include <cairo.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <glib/gstdio.h>
#include <string.h>
static void image(const char*p){cairo_surface_t*s=cairo_image_surface_create(CAIRO_FORMAT_RGB24,16,10);assert(cairo_surface_write_to_png(s,p)==CAIRO_STATUS_SUCCESS);cairo_surface_destroy(s);}
static void expect(const char*n,const char*p,int fit){char*actual=cfg_wallpaper_output_path(n);assert(actual&&!strcmp(actual,p));g_free(actual);assert(cfg_wallpaper_output_fit(n)==fit);}
int main(void){
 char*root=g_dir_make_tmp("sangui-wallpaper-outputs-XXXXXX",NULL);assert(root);g_setenv("XDG_CONFIG_HOME",root,1);
 char*a=g_build_filename(root,"a.png",NULL),*b=g_build_filename(root,"b.png",NULL),*v=g_build_filename(root,"clip.webm",NULL);image(a);image(b);assert(g_file_set_contents(v,"local fixture",13,NULL));
 cfg_load();const char*names[]={"DP-1","HDMI-A-1"};assert(cfg_video_outputs(names,2));
 assert(!cfg_wallpaper_gallery_apply("",1,a,0));expect("DP-1",a,0);expect("HDMI-A-1",a,0);
 assert(!cfg_wallpaper_gallery_apply("DP-1",1,b,1));expect("DP-1",b,1);expect("HDMI-A-1",a,0);
 assert(cfg_wallpaper_gallery_apply("Unknown",1,b,2)<0&&cfg_wallpaper_gallery_apply("DP-1",1,v,0)<0&&cfg_wallpaper_gallery_apply("DP-1",1,a,3)<0);
 assert(!cfg_wallpaper_gallery_apply("DP-1",2,v,2));assert(cfg_video_enabled("DP-1")&&!cfg_video_enabled("HDMI-A-1"));expect("DP-1",b,2);
 assert(!cfg_wallpaper_gallery_apply("HDMI-A-1",1,b,0));assert(cfg_video_enabled("DP-1"));
 assert(!cfg_wallpaper_gallery_palette("DP-1"));char*preferred=cfg_wallpaper_palette_output();assert(!strcmp(preferred,"DP-1"));g_free(preferred);
 cfg_load();expect("DP-1",b,2);expect("HDMI-A-1",b,0);assert(cfg_video_enabled("DP-1"));
 const char*one[]={"HDMI-A-1"};cfg_video_outputs(one,1);assert(!cfg_wallpaper_gallery_apply("",1,a,1));expect("DP-1",b,2);expect("HDMI-A-1",a,1);
 cfg_video_outputs(names,2);assert(cfg_video_enabled("DP-1"));assert(!cfg_wallpaper_gallery_apply("DP-1",1,a,2));assert(!cfg_video_enabled("DP-1"));expect("DP-1",a,2);
 char*bmp=g_build_filename(root,"image.bmp",NULL);GdkPixbuf*pix=gdk_pixbuf_new(GDK_COLORSPACE_RGB,FALSE,8,64,32);assert(pix);gdk_pixbuf_fill(pix,0x33aa55ff);assert(gdk_pixbuf_save(pix,bmp,"bmp",NULL,NULL));g_object_unref(pix);
 assert(!cfg_wallpaper_gallery_apply("DP-1",1,bmp,1));expect("DP-1",bmp,1);cfg_load();expect("DP-1",bmp,1);g_remove(bmp);g_free(bmp);
 cfg_close();char*cfg=g_build_filename(root,"sangui","config.ini",NULL),*dir=g_path_get_dirname(cfg);g_remove(cfg);g_rmdir(dir);g_remove(a);g_remove(b);g_remove(v);g_rmdir(root);g_free(a);g_free(b);g_free(v);g_free(cfg);g_free(dir);g_free(root);
 g_print("PASS: per-output static/live selection, fit, explicit palette output, independent persistence and disconnected preference retention\n");
}
