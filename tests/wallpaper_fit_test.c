#include "../native/wallpaper.h"
#include <assert.h>
#include <glib/gstdio.h>
#include <stdint.h>
static uint32_t pixel(cairo_surface_t*s,int x,int y){cairo_surface_flush(s);return ((uint32_t*)(cairo_image_surface_get_data(s)+y*cairo_image_surface_get_stride(s)))[x]&0xffffff;}
int main(void){
 char*root=g_dir_make_tmp("sangui-wallpaper-fit-XXXXXX",NULL),*path=g_build_filename(root,"wide.png",NULL);
 cairo_surface_t*image=cairo_image_surface_create(CAIRO_FORMAT_RGB24,160,80);cairo_t*cr=cairo_create(image);cairo_set_source_rgb(cr,1,0,0);cairo_paint(cr);cairo_destroy(cr);assert(!cairo_surface_write_to_png(image,path));cairo_surface_destroy(image);
 for(int fit=0;fit<=2;fit++){
   cairo_surface_t*dst=cairo_image_surface_create(CAIRO_FORMAT_RGB24,100,100);cr=cairo_create(dst);cairo_set_source_rgb(cr,0,0,1);cairo_paint(cr);assert(wallpaper_draw_fit(cr,path,0,0,100,100,0,fit));
   assert(pixel(dst,50,50)==0xff0000);assert(pixel(dst,50,6)==(fit==1?0x0000ff:0xff0000));cairo_destroy(cr);cairo_surface_destroy(dst);
 }
 wallpaper_clear();g_remove(path);g_rmdir(root);g_free(root);g_free(path);g_print("PASS: actual Cairo wallpaper crop, contain margins, and stretch pixels\n");
}
