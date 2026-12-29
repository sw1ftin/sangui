#define _GNU_SOURCE
#include "wallhaven_store.h"
#include <assert.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <gio/gio.h>
#include <unistd.h>
#include <string.h>
static unsigned autodetect;
GdkPixbufFormat *__real_gdk_pixbuf_get_file_info(const gchar *,gint *,gint *);
GdkPixbufFormat *__wrap_gdk_pixbuf_get_file_info(const gchar *p,gint *w,gint *h){autodetect++;return __real_gdk_pixbuf_get_file_info(p,w,h);}
GdkPixbuf *__real_gdk_pixbuf_new_from_file_at_scale(const char *,int,int,gboolean,GError **);
GdkPixbuf *__wrap_gdk_pixbuf_new_from_file_at_scale(const char*p,int w,int h,gboolean aspect,GError**e){autodetect++;return __real_gdk_pixbuf_new_from_file_at_scale(p,w,h,aspect,e);}
int main(void){
 char*root=g_dir_make_tmp("sangui-wallhaven-XXXXXX",NULL);assert(root);
 GdkPixbuf*p=gdk_pixbuf_new(GDK_COLORSPACE_RGB,FALSE,8,64,64);gdk_pixbuf_fill(p,0xff8844ff);
 char*b=NULL;gsize size=0;assert(gdk_pixbuf_save_to_buffer(p,&b,&size,"png",NULL,NULL));char*j=NULL;gsize js=0;assert(gdk_pixbuf_save_to_buffer(p,&j,&js,"jpeg",NULL,NULL));g_object_unref(p);
 size_t ts=0;uint8_t*t=wallhaven_thumbnail((uint8_t*)j,js,&ts);assert(t&&ts>8&&!memcmp(t,"\x89PNG\r\n\x1a\n",8));g_free(t);assert(!wallhaven_thumbnail((uint8_t*)b,size,&ts)&&ts==0);
 static const uint8_t svg[]="<svg xmlns='http://www.w3.org/2000/svg' width='64' height='64'/>";
 static const uint8_t huge_png[]={137,80,78,71,13,10,26,10,0,0,0,13,'I','H','D','R',127,255,255,255,127,255,255,255,8,2,0,0,0,0,0,0,0};
 static const uint8_t huge_jpeg[]={255,216,255,192,0,11,8,127,255,127,255,1,1,17,0};
 assert(!wallhaven_thumbnail(svg,sizeof svg-1,&ts)&&ts==0);
 assert(!wallhaven_thumbnail(huge_jpeg,sizeof huge_jpeg,&ts)&&ts==0);
 assert(!wallhaven_thumbnail((uint8_t*)j,12,&ts)&&ts==0);
 assert(!wallhaven_thumbnail((uint8_t*)j,js/2,&ts)&&ts==0);
 const char*u="https://w.wallhaven.cc/full/ab/wallhaven-ab1234.png";
 assert(!wallhaven_store_image(root,u,svg,sizeof svg-1,64,64));
 assert(!wallhaven_store_image(root,u,huge_png,sizeof huge_png,64,64));
 assert(!wallhaven_store_image(root,u,(uint8_t*)b,24,64,64));
 assert(!wallhaven_store_image(root,u,(uint8_t*)b,size-12,64,64));
 assert(!wallhaven_store_image(root,u,(uint8_t*)b,size,80,64));assert(!wallhaven_store_image(root,u,(uint8_t*)"invalid",7,64,64));
 char*path=wallhaven_store_image(root,u,(uint8_t*)b,size,64,64);assert(path&&g_file_test(path,G_FILE_TEST_IS_REGULAR));
 char*again=wallhaven_store_image(root,u,(uint8_t*)b,size,64,64);assert(again&&!strcmp(again,path));g_free(again);
 assert(!wallhaven_store_image(root,"https://w.wallhaven.cc/full/ab/wallhaven-ab1234.jpg",(uint8_t*)b,size,64,64));
 char*dir=g_path_get_dirname(path),*other=g_build_filename(dir,"wallhaven-ab1235.png",NULL);
 assert(!symlink(path,other));assert(!wallhaven_store_image(root,"https://w.wallhaven.cc/full/ab/wallhaven-ab1235.png",(uint8_t*)b,size,64,64));
 unlink(other);unlink(path);char*lock=g_build_filename(dir,".lock",NULL);unlink(lock);rmdir(dir);char*parent=g_path_get_dirname(dir);rmdir(parent);char*app=g_path_get_dirname(parent);rmdir(app);rmdir(root);
 g_free(app);g_free(parent);g_free(lock);g_free(dir);g_free(other);g_free(path);g_free(root);g_free(b);g_free(j);assert(autodetect==0);return 0;
}
