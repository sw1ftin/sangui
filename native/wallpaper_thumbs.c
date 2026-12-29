#define _GNU_SOURCE
#include "wallpaper_thumbs.h"
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <gio/gio.h>
#include <errno.h>
#include <sys/stat.h>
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
static unsigned be16(const uint8_t*p){return ((unsigned)p[0]<<8)|p[1];}
static uint32_t be32(const uint8_t*p){return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3];}
static unsigned le16(const uint8_t*p){return p[0]|((unsigned)p[1]<<8);}
static uint32_t le24(const uint8_t*p){return le16(p)|((uint32_t)p[2]<<16);}
static uint32_t le32(const uint8_t*p){return le24(p)|((uint32_t)p[3]<<24);}
static bool read_at(int fd,uint8_t*b,size_t n,off_t offset){
 while(n){ssize_t k=pread(fd,b,n,offset);if(k<0&&errno==EINTR)continue;if(k<=0)return false;b+=k;n-=(size_t)k;offset+=k;}return true;
}
static const char*image_header(const uint8_t*b,size_t n,size_t total,unsigned*w,unsigned*h){
 static const uint8_t png[]={137,80,78,71,13,10,26,10};
 if(n>=33&&!memcmp(b,png,8)&&be32(b+8)==13&&!memcmp(b+12,"IHDR",4)){*w=be32(b+16);*h=be32(b+20);return "png";}
 if(n>=26&&b[0]=='B'&&b[1]=='M'){
  uint32_t dib=le32(b+14);if(dib==12){*w=le16(b+18);*h=le16(b+20);return "bmp";}
  if(dib>=40&&n>=54&&dib<=total-14&&le32(b+18)<=INT32_MAX){*w=le32(b+18);*h=le32(b+22);if(*h>INT32_MAX)*h=0u-*h;return "bmp";}return NULL;
 }
 if(n>=30&&!memcmp(b,"RIFF",4)&&!memcmp(b+8,"WEBP",4)&&(uint64_t)le32(b+4)+8==total){
  uint32_t chunk=le32(b+16);if(chunk>total-20)return NULL;
  if(!memcmp(b+12,"VP8X",4)&&chunk==10&&!(b[20]&2)){*w=le24(b+24)+1;*h=le24(b+27)+1;return "webp";}
  if(!memcmp(b+12,"VP8L",4)&&chunk>=5&&b[20]==47&&!(b[24]&224)){*w=1+b[21]+((b[22]&63u)<<8);*h=1+(b[22]>>6)+(b[23]<<2)+((b[24]&15u)<<10);return "webp";}
  if(!memcmp(b+12,"VP8 ",4)&&chunk>=10&&!(b[20]&1)&&b[23]==157&&b[24]==1&&b[25]==42){*w=le16(b+26)&0x3fff;*h=le16(b+28)&0x3fff;return "webp";}return NULL;
 }
 if(n<4||b[0]!=255||b[1]!=216)return NULL;
 size_t i=2;while(i+3<n){if(b[i++]!=255)return NULL;while(i<n&&b[i]==255)i++;if(i>=n)return NULL;unsigned marker=b[i++];if(marker==217||marker==218||marker==0)return NULL;if(marker==1||(marker>=208&&marker<=215))continue;
  if(i+2>n)return NULL;unsigned len=be16(b+i);if(len<2||len>n-i)return NULL;
  if(marker>=192&&marker<=207&&marker!=196&&marker!=200&&marker!=204){if(len<11||!b[i+7]||len!=8U+3U*b[i+7])return NULL;*h=be16(b+i+3);*w=be16(b+i+5);return "jpeg";}i+=len;
 }
 return NULL;
}
struct thumbnail_size {unsigned width,height;int target_w,target_h;bool seen,valid;};
static void thumb_size(GdkPixbufLoader*l,int w,int h,gpointer data){
 struct thumbnail_size*s=data;s->seen=true;s->valid=w>0&&h>0&&(unsigned)w==s->width&&(unsigned)h==s->height;
 if(!s->valid){gdk_pixbuf_loader_set_size(l,1,1);return;}
 if((uint64_t)w*s->target_h>(uint64_t)h*s->target_w)gdk_pixbuf_loader_set_size(l,s->target_w,MAX(1,h*s->target_w/w));
 else gdk_pixbuf_loader_set_size(l,MAX(1,w*s->target_h/h),s->target_h);
}
static GdkPixbuf*decode_thumb(int fd,struct wallpaper_thumb_key key,GCancellable*cancel){
 struct stat st;if(fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_size<=0||st.st_size>64U*1024*1024)return NULL;
 size_t total=(size_t)st.st_size,n=MIN(total,256U*1024);uint8_t*b=g_try_malloc(n);if(!b)return NULL;
 if(!read_at(fd,b,n,0)){g_free(b);return NULL;}
 unsigned w=0,h=0;const char*kind=image_header(b,n,total,&w,&h);
 if(!kind||!w||!h||w>16384||h>16384||(uint64_t)w*h>16777216){g_free(b);return NULL;}
 uint8_t end[12];if((!strcmp(kind,"png")&&(total<12||!read_at(fd,end,12,(off_t)total-12)||memcmp(end,"\0\0\0\0IEND\xae\x42\x60\x82",12)))||
     (!strcmp(kind,"jpeg")&&(total<2||!read_at(fd,end,2,(off_t)total-2)||end[0]!=255||end[1]!=217))){g_free(b);return NULL;}
 GdkPixbufLoader*l=gdk_pixbuf_loader_new_with_type(kind,NULL);if(!l){g_free(b);return NULL;}
 struct thumbnail_size size={w,h,key.width,key.height,false,false};g_signal_connect(l,"size-prepared",G_CALLBACK(thumb_size),&size);
 bool ok=!g_cancellable_is_cancelled(cancel)&&gdk_pixbuf_loader_write(l,b,n,NULL);g_free(b);
 uint8_t chunk[16384];while(ok&&n<total){size_t k=MIN(total-n,sizeof chunk);ok=!g_cancellable_is_cancelled(cancel)&&read_at(fd,chunk,k,(off_t)n)&&gdk_pixbuf_loader_write(l,chunk,k,NULL);n+=k;}
 ok=gdk_pixbuf_loader_close(l,NULL)&&ok&&size.seen&&size.valid&&!g_cancellable_is_cancelled(cancel);
 GdkPixbuf*p=ok?gdk_pixbuf_loader_get_pixbuf(l):NULL;if(p&&gdk_pixbuf_get_width(p)<=key.width&&gdk_pixbuf_get_height(p)<=key.height)g_object_ref(p);else p=NULL;
 g_object_unref(l);return p;
}
static void decode_job(GTask*task,gpointer source,gpointer data,GCancellable*cancel){
 (void)source;struct thumb_job*j=data;cairo_surface_t*surface=NULL;
 if(!g_cancellable_is_cancelled(cancel)&&wallpaper_catalog_fd_stamp(j->fd)==j->key.stamp){
   GdkPixbuf*p=decode_thumb(j->fd,j->key,cancel);
   if(p){if(!g_cancellable_is_cancelled(cancel)&&wallpaper_catalog_fd_stamp(j->fd)==j->key.stamp)surface=pixbuf_surface(p);g_object_unref(p);}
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
