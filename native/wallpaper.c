#define _GNU_SOURCE
#include "wallpaper.h"
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <glib/gstdio.h>
#include <string.h>
#include <sys/stat.h>
static char*sample_path,*thumbnail_path;
static struct stat sampled,thumbnail_stamp;
static uint32_t samples[1024];static int sample_count,thumb_w,thumb_h;
static cairo_surface_t*thumbnail;
static int valid_image(const char*path,struct stat*st){
 int w=0,h=0;if(!path||g_stat(path,st)||!S_ISREG(st->st_mode)||!gdk_pixbuf_get_file_info(path,&w,&h))return 0;
 return w>0&&h>0&&w<=16384&&h<=16384&&(uint64_t)w*h<=16777216;
}
static int same_file(const char*path,const char*old,const struct stat*a,const struct stat*b){
 return old&&!strcmp(path,old)&&a->st_dev==b->st_dev&&a->st_ino==b->st_ino&&a->st_size==b->st_size&&a->st_mtim.tv_sec==b->st_mtim.tv_sec&&a->st_mtim.tv_nsec==b->st_mtim.tv_nsec;
}
void wallpaper_clear(void){g_clear_pointer(&sample_path,g_free);g_clear_pointer(&thumbnail_path,g_free);sample_count=0;if(thumbnail)cairo_surface_destroy(thumbnail);thumbnail=NULL;}
int wallpaper_samples(const char*path,uint32_t*out,uint64_t cap){
 struct stat st;if(cap<1024||!valid_image(path,&st))return 0;
 if(!same_file(path,sample_path,&st,&sampled)){
   GdkPixbuf*p=gdk_pixbuf_new_from_file_at_scale(path,32,32,FALSE,NULL);if(!p)return 0;
   int w=gdk_pixbuf_get_width(p),h=gdk_pixbuf_get_height(p),stride=gdk_pixbuf_get_rowstride(p),n=gdk_pixbuf_get_n_channels(p);const uint8_t*data=gdk_pixbuf_get_pixels(p);sample_count=0;
   for(int y=0;y<h;y++)for(int x=0;x<w;x++){const uint8_t*c=data+y*stride+x*n;if(n==4&&c[3]<128)continue;samples[sample_count++]=((uint32_t)c[0]<<16)|((uint32_t)c[1]<<8)|c[2];}
   g_object_unref(p);g_free(sample_path);sample_path=g_strdup(path);sampled=st;
 }
 memcpy(out,samples,(size_t)sample_count*sizeof *out);return sample_count;
}
static cairo_surface_t*decode(const char*path,int w,int h){
 GdkPixbuf*p=gdk_pixbuf_new_from_file_at_scale(path,w,h,TRUE,NULL);if(!p)return NULL;
 int pw=gdk_pixbuf_get_width(p),ph=gdk_pixbuf_get_height(p),n=gdk_pixbuf_get_n_channels(p),stride=gdk_pixbuf_get_rowstride(p);const uint8_t*src=gdk_pixbuf_get_pixels(p);
 cairo_surface_t*s=cairo_image_surface_create(CAIRO_FORMAT_RGB24,pw,ph);
 if(cairo_surface_status(s)!=CAIRO_STATUS_SUCCESS){cairo_surface_destroy(s);g_object_unref(p);return NULL;}
 uint8_t*d=cairo_image_surface_get_data(s);int ds=cairo_image_surface_get_stride(s);
 for(int y=0;y<ph;y++)for(int x=0;x<pw;x++){const uint8_t*v=src+y*stride+x*n;((uint32_t*)(d+y*ds))[x]=0xff000000|((uint32_t)v[0]<<16)|((uint32_t)v[1]<<8)|v[2];}
 cairo_surface_mark_dirty(s);g_object_unref(p);return s;
}
#ifndef SANGUI_CONFIG_LOCK_ONLY
extern int32_t sangui_shm_gallery_fit(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t*,uint64_t);
#endif
int wallpaper_draw_fit(cairo_t*cr,const char*path,int x,int y,int w,int h,int cache,int fit){
 struct stat st;if(w<=0||h<=0||!valid_image(path,&st))return 0;
 int dw=w>4096?4096:w,dh=h>4096?4096:h;
 if(cache&&(!thumbnail||!same_file(path,thumbnail_path,&st,&thumbnail_stamp)||thumb_w!=dw||thumb_h!=dh)){
   if(thumbnail)cairo_surface_destroy(thumbnail);thumbnail=decode(path,dw,dh);g_free(thumbnail_path);thumbnail_path=g_strdup(path);thumbnail_stamp=st;thumb_w=dw;thumb_h=dh;
 }
 cairo_surface_t*s=cache?thumbnail:decode(path,dw,dh);if(!s)return 0;
 int iw=cairo_image_surface_get_width(s),ih=cairo_image_surface_get_height(s);double scale=(double)w/iw;if((double)h/ih>scale)scale=(double)h/ih;
 cairo_save(cr);cairo_rectangle(cr,x,y,w,h);cairo_clip(cr);
#ifndef SANGUI_CONFIG_LOCK_ONLY
 if(fit==1||fit==2){int32_t r[4]={0};if(sangui_shm_gallery_fit(fit,iw,ih,w,h,r,4)){cairo_translate(cr,x+r[0],y+r[1]);cairo_scale(cr,(double)r[2]/iw,(double)r[3]/ih);}}
 else
#else
 (void)fit; /* The locker always uses the existing cover renderer. */
#endif
 {cairo_translate(cr,x+(w-iw*scale)/2,y+(h-ih*scale)/2);cairo_scale(cr,scale,scale);}
 cairo_set_source_surface(cr,s,0,0);cairo_paint(cr);cairo_restore(cr);
 if(!cache)cairo_surface_destroy(s);return 1;
}

int wallpaper_draw(cairo_t*cr,const char*path,int x,int y,int w,int h,int cache){return wallpaper_draw_fit(cr,path,x,y,w,h,cache,0);}
