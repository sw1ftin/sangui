#define _GNU_SOURCE
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <gio/gio.h>
#include <glib/gstdio.h>
#include <cairo/cairo.h>
#include "../native/config.h"
#include "../native/icons.h"
#include "../native/profile_media.inc"

static int profile_avatar_apply(const char*path){
 if(cfg_set_profile_avatar(path)==0)return 0;struct profile_media_job*j=profile_media_start(path);if(!j)return -1;
 for(int i=0;i<5000&&!profile_media_ready(j);i++)g_usleep(1000);
 int rc=profile_media_commit(j);profile_media_drop(j);for(int i=0;i<5000&&g_atomic_int_get(&profile_media_workers);i++)g_usleep(1000);return rc;
}
static uint32_t draw_pixel(unsigned frame){
 cairo_surface_t*s=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,96,96);cairo_t*c=cairo_create(s);
 assert(profile_avatar_draw_frame(c,0,0,96,frame)==2);cairo_destroy(c);cairo_surface_flush(s);uint32_t pixel=((uint32_t*)cairo_image_surface_get_data(s))[48*96+48];cairo_surface_destroy(s);return pixel;
}
int main(void){
 char*root=g_dir_make_tmp("sangui-profile-media-XXXXXX",NULL);assert(root&&g_setenv("XDG_CONFIG_HOME",root,TRUE));cfg_load();
 char*atlas=g_build_filename(root,"atlas.png",NULL),*source=g_build_filename(root,"clip.gif",NULL);
 cairo_surface_t*s=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,576,384);cairo_t*c=cairo_create(s);
 cairo_set_source_rgb(c,1,0,0);cairo_paint(c);cairo_set_source_rgb(c,0,1,0);cairo_rectangle(c,96,0,96,96);cairo_fill(c);cairo_destroy(c);assert(cairo_surface_write_to_png(s,atlas)==CAIRO_STATUS_SUCCESS);cairo_surface_destroy(s);
 assert(cfg_set_profile_animation(atlas,source)==0&&cfg_profile_avatar_animation());assert((draw_pixel(0)&0xffffff)==0xff0000&&(draw_pixel(1)&0xffffff)==0x00ff00);
 char*p=cfg_profile_avatar_source();assert(!strcmp(p,source));g_free(p);
 assert(cfg_set_profile_avatar("")==0&&!cfg_profile_avatar_animation()&&g_file_test(atlas,G_FILE_TEST_EXISTS));profile_avatar_clear();
 char*ffmpeg=g_find_program_in_path("ffmpeg");if(ffmpeg){
   const char*args[]={ffmpeg,"-hide_banner","-loglevel","error","-nostdin","-f","lavfi","-i","testsrc=size=96x96:rate=12","-t","1","-c:v","gif","-y",source,NULL};
   int status=0;assert(g_spawn_sync(NULL,(char**)args,NULL,0,NULL,NULL,NULL,NULL,&status,NULL)&&g_spawn_check_wait_status(status,NULL));
   assert(profile_avatar_apply(source)==0&&cfg_profile_avatar_animation());char*import=cfg_profile_avatar();assert(*import&&g_file_test(import,G_FILE_TEST_IS_REGULAR));
   unsigned char*invalid=(unsigned char*)"GIF89a";char*bad=g_build_filename(root,"bad.gif",NULL);assert(g_file_set_contents(bad,(char*)invalid,6,NULL));assert(profile_avatar_apply(bad)==-1);
   char*link=g_build_filename(root,"link.gif",NULL);assert(!symlink(source,link)&&profile_avatar_apply(link)==-1);p=cfg_profile_avatar();assert(!strcmp(p,import));g_free(p);
   assert(cfg_set_profile_avatar("")==0&&!cfg_profile_avatar_animation()&&!g_file_test(import,G_FILE_TEST_EXISTS));assert(g_file_test(source,G_FILE_TEST_EXISTS));
   char*video=g_build_filename(root,"clip.mp4",NULL);const char*video_args[]={ffmpeg,"-hide_banner","-loglevel","error","-nostdin","-f","lavfi","-i","testsrc=size=96x96:rate=12","-t","1","-c:v","mpeg4","-pix_fmt","yuv420p","-y",video,NULL};
   assert(g_spawn_sync(NULL,(char**)video_args,NULL,0,NULL,NULL,NULL,NULL,&status,NULL)&&g_spawn_check_wait_status(status,NULL));assert(profile_avatar_apply(video)==0);p=cfg_profile_avatar();assert(*p&&g_file_test(p,G_FILE_TEST_IS_REGULAR));assert(cfg_set_profile_avatar("")==0&&!g_file_test(p,G_FILE_TEST_EXISTS));g_free(p);
   struct profile_media_job*cancelled=profile_media_start(video);assert(cancelled);profile_media_drop(cancelled);for(int i=0;i<5000&&g_atomic_int_get(&profile_media_workers);i++)g_usleep(1000);assert(!g_atomic_int_get(&profile_media_workers));
   char*cache_dir=g_build_filename(root,"sangui","avatars",NULL);GDir*cache=g_dir_open(cache_dir,0,NULL);assert(cache&&!g_dir_read_name(cache));g_dir_close(cache);
   // A symlinked storage parent must never be used for writes or cleanup.
   char*outside=g_build_filename(root,"outside",NULL);assert(g_mkdir(outside,0700)==0);char*sentinel=g_build_filename(outside,"avatar-motion-123456.png",NULL);
   char*bytes=NULL;gsize len=0;assert(g_file_get_contents(atlas,&bytes,&len,NULL)&&g_file_set_contents(sentinel,bytes,len,NULL));g_free(bytes);assert(g_chmod(sentinel,0600)==0);
   assert(cfg_set_profile_animation(atlas,source)==0&&g_rmdir(cache_dir)==0&&symlink(outside,cache_dir)==0);
   assert(profile_avatar_apply(video)==-1);p=cfg_profile_avatar();assert(!strcmp(p,atlas));g_free(p);
   char*fake=g_build_filename(cache_dir,"avatar-motion-123456.png",NULL);assert(cfg_set_profile_animation(fake,source)==0&&cfg_set_profile_avatar("")==0&&g_file_test(sentinel,G_FILE_TEST_IS_REGULAR));g_free(fake);
   assert(g_remove(cache_dir)==0&&g_mkdir(cache_dir,0700)==0);
   // Replace the directory after conversion but before config commit. The job
   // must reject the stale inode and clean only its original private dirfd.
   struct profile_media_job*swapped=profile_media_start(video);assert(swapped);
   for(int i=0;i<5000&&!profile_media_ready(swapped);i++)g_usleep(1000);assert(profile_media_ready(swapped)&&swapped->atlas);
   char*moved=g_build_filename(root,"moved",NULL);assert(g_rename(cache_dir,moved)==0&&symlink(outside,cache_dir)==0);assert(profile_media_commit(swapped)==-1);profile_media_drop(swapped);
   for(int i=0;i<5000&&g_atomic_int_get(&profile_media_workers);i++)g_usleep(1000);cache=g_dir_open(moved,0,NULL);assert(cache&&!g_dir_read_name(cache));g_dir_close(cache);
   assert(g_file_test(sentinel,G_FILE_TEST_IS_REGULAR));assert(g_remove(cache_dir)==0&&g_rmdir(moved)==0&&g_remove(sentinel)==0&&g_rmdir(outside)==0);g_free(moved);g_free(sentinel);g_free(outside);g_free(cache_dir);g_remove(video);g_free(video);
   g_remove(link);g_remove(bad);g_free(link);g_free(bad);g_free(import);
 }else g_print("SKIP optional FFmpeg import (not installed); atlas rendering tested\n");
 cfg_close();profile_avatar_clear();g_remove(atlas);g_remove(source);char*dir=g_build_filename(root,"sangui",NULL),*config=g_build_filename(dir,"config.ini",NULL),*cache=g_build_filename(dir,"avatars",NULL);g_remove(config);g_rmdir(cache);g_rmdir(dir);g_rmdir(root);
 g_free(cache);g_free(config);g_free(dir);g_free(ffmpeg);g_free(atlas);g_free(source);g_free(root);
 g_print("PASS: local animated avatar atlas, bounded explicit import, malformed/symlink rejection and static fallback\n");
}
