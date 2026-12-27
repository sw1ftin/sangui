#define _GNU_SOURCE
#include "thumbnail.h"
#include "history.h"
#include <glib.h>
#include <stdlib.h>
#include <string.h>
#include <sys/eventfd.h>
#include <unistd.h>

struct thumb_job {
 uint64_t owner,id;unsigned char *bytes;size_t size;
 gint cancelled,finished;GThread *thread;cairo_surface_t *result;
};
static struct thumb_job *current;
static int wake_fd=-1;

void clip_thumb_wipe_surface(cairo_surface_t *s){
 if(!s)return;
 if(cairo_surface_status(s)==CAIRO_STATUS_SUCCESS&&cairo_surface_get_type(s)==CAIRO_SURFACE_TYPE_IMAGE){
   cairo_surface_flush(s);unsigned char *b=cairo_image_surface_get_data(s);
   if(b)clip_wipe(b,(size_t)cairo_image_surface_get_stride(s)*cairo_image_surface_get_height(s));
   cairo_surface_mark_dirty(s);
 }cairo_surface_destroy(s);
}
static uint32_t be32(const unsigned char *b){return (uint32_t)b[0]<<24|(uint32_t)b[1]<<16|(uint32_t)b[2]<<8|b[3];}
static bool dimensions(const unsigned char *data,size_t size,uint32_t *w,uint32_t *h){
 if(!data||size<24||size>CLIP_MAX_ITEM||memcmp(data,"\x89PNG\r\n\x1a\n",8)||memcmp(data+12,"IHDR",4))return false;
 *w=be32(data+16);*h=be32(data+20);return *w&&*h&&*w<=2048&&*h<=2048;
}
static bool cancelled(const gint *flag){return flag&&g_atomic_int_get(flag);}
struct png_reader {const unsigned char *b;size_t n;const gint *cancel;};
static cairo_status_t png_read(void *d,unsigned char *out,unsigned int len){
 struct png_reader *r=d;if(cancelled(r->cancel)||len>r->n)return CAIRO_STATUS_READ_ERROR;
 memcpy(out,r->b,len);r->b+=len;r->n-=len;return CAIRO_STATUS_SUCCESS;
}
static cairo_surface_t *decode(const unsigned char *bytes,size_t size,const gint *cancel){
 uint32_t w,h;if(cancelled(cancel)||!dimensions(bytes,size,&w,&h))return NULL;
 struct png_reader r={bytes,size,cancel};cairo_surface_t *s=cairo_image_surface_create_from_png_stream(png_read,&r);
 cairo_surface_t *thumb=NULL;
 if(!cancelled(cancel)&&cairo_surface_status(s)==CAIRO_STATUS_SUCCESS){
   thumb=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,CLIP_THUMB_SIDE,CLIP_THUMB_SIDE);cairo_t *c=cairo_create(thumb);
   double scale=(double)CLIP_THUMB_SIDE/(w>h?w:h);
   cairo_translate(c,(CLIP_THUMB_SIDE-w*scale)/2,(CLIP_THUMB_SIDE-h*scale)/2);cairo_scale(c,scale,scale);
   cairo_set_source_surface(c,s,0,0);cairo_paint(c);cairo_destroy(c);
   if(cancelled(cancel)||cairo_surface_status(thumb)!=CAIRO_STATUS_SUCCESS){clip_thumb_wipe_surface(thumb);thumb=NULL;}
 }
 clip_thumb_wipe_surface(s);return thumb;
}
cairo_surface_t *clip_thumb_fixture(const unsigned char *data,size_t size){return decode(data,size,NULL);}
static gpointer worker(gpointer data){
 struct thumb_job *j=data;j->result=decode(j->bytes,j->size,&j->cancelled);
 clip_wipe(j->bytes,j->size);free(j->bytes);j->bytes=NULL;
 if(cancelled(&j->cancelled)){clip_thumb_wipe_surface(j->result);j->result=NULL;}
 g_atomic_int_set(&j->finished,1);
 if(wake_fd>=0){uint64_t one=1;(void)write(wake_fd,&one,sizeof one);}
 return NULL;
}
static void drain(void){if(wake_fd>=0){uint64_t n;while(read(wake_fd,&n,sizeof n)==sizeof n){}}}
static void release_job(struct thumb_job *j){
 if(!j)return;
 if(j->thread)g_thread_join(j->thread);
 if(j->bytes){clip_wipe(j->bytes,j->size);free(j->bytes);}
 clip_thumb_wipe_surface(j->result);free(j);drain();
}
int clip_thumb_request(uint64_t owner,uint64_t id,const unsigned char *data,size_t size){
 if(current)return 0;
 uint32_t w,h;if(!owner||!id||!dimensions(data,size,&w,&h))return -1;
 if(wake_fd<0)wake_fd=eventfd(0,EFD_CLOEXEC|EFD_NONBLOCK);
 if(wake_fd<0)return -1;
 struct thumb_job *j=calloc(1,sizeof *j);if(!j)return -1;
 j->owner=owner;j->id=id;j->size=size;j->bytes=malloc(size);
 if(!j->bytes){free(j);return -1;}memcpy(j->bytes,data,size);
 GError *err=NULL;j->thread=g_thread_try_new("sangui-clip-thumb",worker,j,&err);
 if(!j->thread){g_clear_error(&err);release_job(j);return -1;}current=j;return 1;
}
int clip_thumb_fd(void){return current?wake_fd:-1;}
uint64_t clip_thumb_pending(uint64_t owner){return current&&current->owner==owner?current->id:0;}
void clip_thumb_cancel(uint64_t owner){if(current&&current->owner==owner)g_atomic_int_set(&current->cancelled,1);}
bool clip_thumb_reap_cancelled(void){
 if(!current||!cancelled(&current->cancelled)||!g_atomic_int_get(&current->finished))return false;
 struct thumb_job *j=current;current=NULL;release_job(j);return true;
}
bool clip_thumb_take(uint64_t owner,uint64_t *id,cairo_surface_t **surface){
 if(!current||current->owner!=owner||!g_atomic_int_get(&current->finished))return false;
 struct thumb_job *j=current;current=NULL;if(cancelled(&j->cancelled)){release_job(j);return false;}*id=j->id;
 *surface=j->result;
 if(*surface)j->result=NULL;
 release_job(j);return true;
}
void clip_thumb_shutdown(void){
 if(current){g_atomic_int_set(&current->cancelled,1);struct thumb_job *j=current;current=NULL;release_job(j);}
 if(wake_fd>=0)close(wake_fd);wake_fd=-1;
}
