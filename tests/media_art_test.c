#define _GNU_SOURCE
#include "../native/media_art.h"
#include <assert.h>
#include <glib/gstdio.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
static void settle(void){gint64 end=g_get_monotonic_time()+3*G_TIME_SPAN_SECOND;while(media_art_pending()&&g_get_monotonic_time()<end){while(g_main_context_iteration(NULL,FALSE)){}g_usleep(1000);}assert(!media_art_pending());}
int main(void){
 char*root=g_dir_make_tmp("sangui-art-XXXXXX",NULL);assert(root);
 char*path=g_build_filename(root,"cover with spaces.png",NULL),*link=g_build_filename(root,"link.png",NULL),*fifo=g_build_filename(root,"fifo.png",NULL),*large=g_build_filename(root,"large.png",NULL),*bomb=g_build_filename(root,"bomb.png",NULL),*jpeg=g_build_filename(root,"cover.jpg",NULL);
 cairo_surface_t*src=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,400,320);cairo_t*ctx=cairo_create(src);cairo_set_source_rgb(ctx,.2,.3,.8);cairo_paint(ctx);cairo_destroy(ctx);assert(cairo_surface_write_to_png(src,path)==CAIRO_STATUS_SUCCESS);cairo_surface_destroy(src);
 char*uri=g_filename_to_uri(path,NULL,NULL);assert(uri);
 cairo_surface_t*art=media_art_load_local(uri);assert(art&&cairo_image_surface_get_width(art)==153&&cairo_image_surface_get_height(art)==153);cairo_surface_destroy(art);
 GdkPixbuf*jpg=gdk_pixbuf_new(GDK_COLORSPACE_RGB,FALSE,8,400,300);assert(jpg);gdk_pixbuf_fill(jpg,0x3377ccff);assert(gdk_pixbuf_save(jpg,jpeg,"jpeg",NULL,NULL));g_object_unref(jpg);char*jpeg_uri=g_filename_to_uri(jpeg,NULL,NULL);art=media_art_load_local(jpeg_uri);assert(art&&cairo_image_surface_get_width(art)==144);cairo_surface_destroy(art);
 assert(!media_art_load_local("https://example.invalid/art.png")&&!media_art_load_local("file://remote.invalid/tmp/art.png")&&!media_art_load_local("data:image/png;base64,abc"));
 assert(!symlink(path,link));char*link_uri=g_filename_to_uri(link,NULL,NULL);assert(!media_art_load_local(link_uri));
 assert(!mkfifo(fifo,0600));char*fifo_uri=g_filename_to_uri(fifo,NULL,NULL);assert(!media_art_load_local(fifo_uri));
 int fd=open(large,O_WRONLY|O_CREAT|O_EXCL,0600);assert(fd>=0&&!ftruncate(fd,9*1024*1024));close(fd);char*large_uri=g_filename_to_uri(large,NULL,NULL);assert(!media_art_load_local(large_uri));
 unsigned char header[]={137,80,78,71,13,10,26,10,0,0,0,13,'I','H','D','R',127,255,255,255,127,255,255,255};assert(g_file_set_contents(bomb,(char*)header,sizeof header,NULL));char*bomb_uri=g_filename_to_uri(bomb,NULL,NULL);assert(!media_art_load_local(bomb_uri));
 cairo_surface_t*dst=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,32,32);ctx=cairo_create(dst);
 media_art_select(uri,1);assert(media_art_pending());media_art_select("https://example.invalid/art",2);settle();assert(!media_art_draw(ctx,0,0,32));
 media_art_select(uri,3);settle();assert(media_art_draw(ctx,0,0,32));uint32_t rev=media_art_revision();media_art_select(uri,3);assert(!media_art_pending()&&media_art_revision()==rev);
 media_art_select("",0);assert(!media_art_draw(ctx,0,0,32));cairo_destroy(ctx);cairo_surface_destroy(dst);
 g_remove(path);g_remove(link);g_remove(fifo);g_remove(large);g_remove(bomb);g_remove(jpeg);g_rmdir(root);
 g_free(root);g_free(path);g_free(link);g_free(fifo);g_free(large);g_free(bomb);g_free(uri);g_free(link_uri);g_free(fifo_uri);g_free(large_uri);g_free(bomb_uri);g_free(jpeg);g_free(jpeg_uri);
 g_print("PASS: bounded local cover decode, remote/symlink/FIFO/oversize/header rejection, stale async selection and cached drawing\n");
}
