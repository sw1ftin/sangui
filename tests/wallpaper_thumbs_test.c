#define _GNU_SOURCE
#include "../native/wallpaper_gallery.h"
#include "../native/wallpaper_thumbs.h"
#include <assert.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <glib/gstdio.h>
#include <string.h>
static void png(const char*root,const char*name,int w,int h,uint32_t rgba){
 char*p=g_build_filename(root,name,NULL);GdkPixbuf*pix=gdk_pixbuf_new(GDK_COLORSPACE_RGB,TRUE,8,w,h);assert(pix);
 gdk_pixbuf_fill(pix,rgba);assert(gdk_pixbuf_save(pix,p,"png",NULL,NULL));g_object_unref(pix);g_free(p);
}
static void finish(struct wallpaper_thumb_cache*c){
 gint64 deadline=g_get_monotonic_time()+4000000;
 while(wallpaper_thumb_active(c)&&g_get_monotonic_time()<deadline){while(g_main_context_iteration(NULL,FALSE)){}g_usleep(1000);}
 assert(!wallpaper_thumb_active(c));
}
static struct wallpaper_thumb_key key(const struct wallpaper_item_meta*m,int w,int h){
 return (struct wallpaper_thumb_key){m->id,m->stamp,w,h};
}
int main(void){
 char*root=g_dir_make_tmp("sangui-wallpaper-thumbs-XXXXXX",NULL);assert(root);
 png(root,"a.png",64,32,0xc04020ff);png(root,"b.png",64,64,0x2080c0ff);png(root,"huge.png",17000,1,0x123456ff);
 char*p=g_build_filename(root,"invalid.png",NULL);assert(g_file_set_contents(p,"not an image",12,NULL));g_free(p);
 struct wallpaper_catalog*c=NULL;assert(wallpaper_catalog_scan(root,&c)==0&&wallpaper_catalog_count(c)==4);
 const struct wallpaper_item_meta*a=wallpaper_catalog_item(c,0),*b=wallpaper_catalog_item(c,1),*huge=wallpaper_catalog_item(c,2),*bad=wallpaper_catalog_item(c,3);
 assert(!strcmp(a->name,"a.png")&&!strcmp(huge->name,"huge.png"));
 struct wallpaper_thumb_cache*t=wallpaper_thumb_cache_new(1);assert(t);
 struct wallpaper_thumb_key ak=key(a,80,40),bk=key(b,80,80),hk=key(huge,80,40),badk=key(bad,80,40);
 assert(wallpaper_thumb_state(t,ak)==0);
 assert(wallpaper_thumb_request(t,c,1,ak)==1&&wallpaper_thumb_state(t,ak)==2);
 assert(wallpaper_thumb_request(t,c,1,ak)==0&&wallpaper_thumb_request(t,c,1,bk)==1);
 assert(wallpaper_thumb_active(t)==2&&wallpaper_thumb_request(t,c,1,hk)==0);
 finish(t);assert(wallpaper_thumb_state(t,ak)==1&&wallpaper_thumb_state(t,bk)==1);
 cairo_surface_t*surface=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,80,40);cairo_t*cr=cairo_create(surface);
 assert(wallpaper_thumb_draw(t,ak,cr,0,0,80,40)==1);cairo_destroy(cr);cairo_surface_flush(surface);
 uint32_t*pixel=(uint32_t*)cairo_image_surface_get_data(surface);assert(pixel[20*80+40]==0xffc04020);cairo_surface_destroy(surface);
 assert(wallpaper_thumb_request(t,c,1,hk)==1&&wallpaper_thumb_request(t,c,1,badk)==1);finish(t);
 assert(wallpaper_thumb_state(t,hk)==-1&&wallpaper_thumb_state(t,badk)==-1&&wallpaper_thumb_request(t,c,1,badk)==0);
 struct wallpaper_thumb_key stale=key(a,81,40);
 assert(wallpaper_thumb_request(t,c,1,stale)==1);wallpaper_thumb_generation(t,2);finish(t);
 assert(wallpaper_thumb_state(t,stale)==0&&wallpaper_thumb_request(t,c,1,stale)==-1);
 assert(wallpaper_thumb_request(t,c,2,stale)==1);finish(t);assert(wallpaper_thumb_state(t,stale)==1);
 for(int i=0;i<70;i++){struct wallpaper_thumb_key q=key(a,100+i,100);assert(wallpaper_thumb_request(t,c,2,q)==1);finish(t);}
 assert(wallpaper_thumb_entries(t)<=64&&wallpaper_thumb_bytes(t)<=32*1024*1024&&wallpaper_thumb_state(t,ak)==0);
 assert(wallpaper_thumb_request(t,c,2,key(b,333,200))==1);
 wallpaper_thumb_cache_free(t); // pending worker is canceled; owner may close immediately
 for(int i=0;i<100;i++){while(g_main_context_iteration(NULL,FALSE)){}g_usleep(1000);}
 wallpaper_catalog_free(c);
 for(const char**n=(const char*[]){"a.png","b.png","huge.png","invalid.png",NULL};*n;n++){p=g_build_filename(root,*n,NULL);g_remove(p);g_free(p);}
 g_rmdir(root);g_free(root);
 g_print("PASS: actual asynchronous bounded image decode, exact pixels, max two jobs, failed cache, stale generation cancellation, LRU and safe close\n");
}
