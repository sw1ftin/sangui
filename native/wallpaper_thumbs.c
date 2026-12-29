#define _GNU_SOURCE
#include "wallpaper_thumbs.h"
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <gio/gio.h>
#include <gio/gunixinputstream.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>

#define THUMB_MAX_ENTRIES 64U
#define THUMB_MAX_BYTES (32U*1024*1024)
#define THUMB_MAX_ACTIVE 2U

struct thumb_entry {struct wallpaper_thumb_key key;cairo_surface_t*surface;size_t bytes;uint64_t used;};
struct wallpaper_thumb_cache {
 unsigned refs;
 bool closed;
 uint64_t generation,serial,revision;
 size_t bytes;
 GPtrArray*entries,*jobs;
};
struct thumb_job {
 struct wallpaper_thumb_cache*cache;
 struct wallpaper_thumb_key key;
 uint64_t generation;
 int fd;
 GCancellable*cancel;
};

static bool key_equal(struct wallpaper_thumb_key a,struct wallpaper_thumb_key b){
 return a.id==b.id&&a.stamp==b.stamp&&a.width==b.width&&a.height==b.height;
}
static bool key_valid(struct wallpaper_thumb_key k){
 return k.id&&k.stamp&&k.width>=1&&k.width<=512&&k.height>=1&&k.height<=320;
}
static void entry_free(gpointer data){
 struct thumb_entry*e=data;if(e->surface)cairo_surface_destroy(e->surface);g_free(e);
}
static void job_free(gpointer data){
 struct thumb_job*j=data;if(j->fd>=0)close(j->fd);g_object_unref(j->cancel);g_free(j);
}
static void cache_unref(struct wallpaper_thumb_cache*c){
 if(--c->refs)return;
 g_ptr_array_unref(c->entries);g_ptr_array_unref(c->jobs);g_free(c);
}
struct wallpaper_thumb_cache*wallpaper_thumb_cache_new(uint64_t generation){
 if(!generation)return NULL;
 struct wallpaper_thumb_cache*c=g_new0(struct wallpaper_thumb_cache,1);
 c->refs=1;c->generation=generation;
 c->entries=g_ptr_array_new_with_free_func(entry_free);c->jobs=g_ptr_array_new();return c;
}
static void cancel_jobs(struct wallpaper_thumb_cache*c){
 for(guint i=0;i<c->jobs->len;i++){struct thumb_job*j=g_ptr_array_index(c->jobs,i);g_cancellable_cancel(j->cancel);}
}
void wallpaper_thumb_cache_free(struct wallpaper_thumb_cache*c){
 if(!c||c->closed)return;
 c->closed=true;cancel_jobs(c);g_ptr_array_set_size(c->entries,0);c->bytes=0;cache_unref(c);
}
void wallpaper_thumb_generation(struct wallpaper_thumb_cache*c,uint64_t generation){
 if(!c||c->closed||!generation||generation==c->generation)return;
 c->generation=generation;cancel_jobs(c);c->revision++;
}
static struct thumb_entry*find_entry(struct wallpaper_thumb_cache*c,struct wallpaper_thumb_key key){
 for(guint i=0;i<c->entries->len;i++){
   struct thumb_entry*e=g_ptr_array_index(c->entries,i);if(key_equal(e->key,key))return e;
 }
 return NULL;
}
int wallpaper_thumb_state(struct wallpaper_thumb_cache*c,struct wallpaper_thumb_key key){
 if(!c||c->closed||!key_valid(key))return 0;
 struct thumb_entry*e=find_entry(c,key);
 if(e){e->used=++c->serial;return e->surface?1:-1;}
 for(guint i=0;i<c->jobs->len;i++){
   struct thumb_job*j=g_ptr_array_index(c->jobs,i);
   if(j->generation==c->generation&&key_equal(j->key,key))return 2;
 }
 return 0;
}
static void trim(struct wallpaper_thumb_cache*c){
 while(c->entries->len>THUMB_MAX_ENTRIES||c->bytes>THUMB_MAX_BYTES){
   guint oldest=0;uint64_t serial=UINT64_MAX;
   for(guint i=0;i<c->entries->len;i++){struct thumb_entry*e=g_ptr_array_index(c->entries,i);if(e->used<serial){serial=e->used;oldest=i;}}
   struct thumb_entry*e=g_ptr_array_index(c->entries,oldest);c->bytes-=e->bytes;g_ptr_array_remove_index(c->entries,oldest);
 }
}
static cairo_surface_t*pixbuf_surface(GdkPixbuf*p){
 int w=gdk_pixbuf_get_width(p),h=gdk_pixbuf_get_height(p),stride=gdk_pixbuf_get_rowstride(p),n=gdk_pixbuf_get_n_channels(p);
 if(w<=0||h<=0||w>512||h>320||(n!=3&&n!=4))return NULL;
 cairo_surface_t*s=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,w,h);
 if(cairo_surface_status(s)!=CAIRO_STATUS_SUCCESS){cairo_surface_destroy(s);return NULL;}
 const uint8_t*src=gdk_pixbuf_get_pixels(p);uint8_t*dst=cairo_image_surface_get_data(s);int ds=cairo_image_surface_get_stride(s);
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
   const uint8_t*v=src+y*stride+x*n;uint32_t a=n==4?v[3]:255;
   ((uint32_t*)(dst+y*ds))[x]=(a<<24)|(((v[0]*a+127)/255)<<16)|(((v[1]*a+127)/255)<<8)|((v[2]*a+127)/255);
 }
 cairo_surface_mark_dirty(s);return s;
}
static bool image_header(int fd){
 char name[64];g_snprintf(name,sizeof name,"/proc/self/fd/%d",fd);
 int w=0,h=0;GdkPixbufFormat*f=gdk_pixbuf_get_file_info(name,&w,&h);
 if(!f||w<=0||h<=0||w>16384||h>16384||(uint64_t)w*h>16777216)return false;
 char*kind=gdk_pixbuf_format_get_name(f);
 bool allowed=kind&&(!strcmp(kind,"png")||!strcmp(kind,"jpeg")||!strcmp(kind,"webp")||!strcmp(kind,"bmp"));
 g_free(kind);return allowed;
}
static void decode_job(GTask*task,gpointer source,gpointer data,GCancellable*cancel){
 (void)source;struct thumb_job*j=data;cairo_surface_t*surface=NULL;
 if(!g_cancellable_is_cancelled(cancel)&&wallpaper_catalog_fd_stamp(j->fd)==j->key.stamp&&image_header(j->fd)&&lseek(j->fd,0,SEEK_SET)>=0){
   GInputStream*stream=g_unix_input_stream_new(j->fd,FALSE);
   GdkPixbuf*p=gdk_pixbuf_new_from_stream_at_scale(stream,j->key.width,j->key.height,TRUE,cancel,NULL);
   g_object_unref(stream);
   if(p){
     if(!g_cancellable_is_cancelled(cancel)&&wallpaper_catalog_fd_stamp(j->fd)==j->key.stamp)surface=pixbuf_surface(p);
     g_object_unref(p);
   }
 }
 g_task_return_pointer(task,surface,(GDestroyNotify)cairo_surface_destroy);
}
static void complete_job(GObject*source,GAsyncResult*result,gpointer data){
 (void)source;(void)data;GTask*task=G_TASK(result);struct thumb_job*j=g_task_get_task_data(task);
 struct wallpaper_thumb_cache*c=j->cache;
 cairo_surface_t*surface=g_task_propagate_pointer(task,NULL);
 g_ptr_array_remove_fast(c->jobs,j);
 if(!c->closed&&c->generation==j->generation&&!g_cancellable_is_cancelled(j->cancel)){
   struct thumb_entry*e=g_new0(struct thumb_entry,1);e->key=j->key;e->surface=surface;e->used=++c->serial;
   if(surface)e->bytes=(size_t)cairo_image_surface_get_stride(surface)*cairo_image_surface_get_height(surface);
   c->bytes+=e->bytes;g_ptr_array_add(c->entries,e);surface=NULL;trim(c);
 }
 if(surface)cairo_surface_destroy(surface);
 c->revision++;cache_unref(c);
}
int wallpaper_thumb_request(struct wallpaper_thumb_cache*c,const struct wallpaper_catalog*catalog,uint64_t generation,struct wallpaper_thumb_key key){
 if(!c||c->closed||!catalog||generation!=c->generation||!key_valid(key))return -1;
 if(wallpaper_thumb_state(c,key)!=0||c->jobs->len>=THUMB_MAX_ACTIVE)return 0;
 bool image=false;
 for(size_t i=0;i<wallpaper_catalog_count(catalog);i++){
   const struct wallpaper_item_meta*m=wallpaper_catalog_item(catalog,i);
   if(m->id==key.id&&m->stamp==key.stamp&&m->kind==1){image=true;break;}
 }
 if(!image)return -1;
 int fd=wallpaper_catalog_open(catalog,key.id,key.stamp);if(fd<0)return -1;
 struct thumb_job*j=g_new0(struct thumb_job,1);
 j->cache=c;j->key=key;j->generation=generation;j->fd=fd;j->cancel=g_cancellable_new();
 c->refs++;g_ptr_array_add(c->jobs,j);
 GTask*task=g_task_new(NULL,j->cancel,complete_job,NULL);g_task_set_check_cancellable(task,FALSE);
 g_task_set_task_data(task,j,job_free);g_task_run_in_thread(task,decode_job);g_object_unref(task);
 return 1;
}
int wallpaper_thumb_draw(struct wallpaper_thumb_cache*c,struct wallpaper_thumb_key key,cairo_t*cr,int x,int y,int w,int h){
 if(!c||c->closed||!cr||w<=0||h<=0||wallpaper_thumb_state(c,key)!=1)return 0;
 struct thumb_entry*e=find_entry(c,key);if(!e||!e->surface)return 0;
 int iw=cairo_image_surface_get_width(e->surface),ih=cairo_image_surface_get_height(e->surface);
 double scale=(double)w/iw;if((double)h/ih>scale)scale=(double)h/ih;
 cairo_save(cr);cairo_rectangle(cr,x,y,w,h);cairo_clip(cr);cairo_translate(cr,x+(w-iw*scale)/2,y+(h-ih*scale)/2);cairo_scale(cr,scale,scale);
 cairo_set_source_surface(cr,e->surface,0,0);cairo_paint(cr);cairo_restore(cr);return 1;
}
size_t wallpaper_thumb_active(const struct wallpaper_thumb_cache*c){return c?c->jobs->len:0;}
size_t wallpaper_thumb_entries(const struct wallpaper_thumb_cache*c){return c?c->entries->len:0;}
size_t wallpaper_thumb_bytes(const struct wallpaper_thumb_cache*c){return c?c->bytes:0;}
uint64_t wallpaper_thumb_revision(const struct wallpaper_thumb_cache*c){return c?c->revision:0;}
