#define _GNU_SOURCE
#include "media_art.h"
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#define ART_LIMIT (8u*1024u*1024u)
#define ART_SIDE 192
static bool dimensions(unsigned w,unsigned h){return w&&h&&w<=4096&&h<=4096&&(uint64_t)w*h<=16777216;}
static unsigned be16(const unsigned char*p){return ((unsigned)p[0]<<8)|p[1];}
static unsigned be32(const unsigned char*p){return ((unsigned)p[0]<<24)|((unsigned)p[1]<<16)|((unsigned)p[2]<<8)|p[3];}
/* Reject bombs before handing input to an image loader; do not activate SVG,
 * GIF, WebP or a dynamically selected loader for untrusted metadata. */
static const char*art_format(const unsigned char*p,size_t n){
 static const unsigned char png[]={137,80,78,71,13,10,26,10};
 if(n>=24&&!memcmp(p,png,8)&&be32(p+8)==13&&!memcmp(p+12,"IHDR",4))return dimensions(be32(p+16),be32(p+20))?"png":NULL;
 if(n<4||p[0]!=255||p[1]!=216)return NULL;
 size_t i=2;while(i+3<n){if(p[i++]!=255)return NULL;while(i<n&&p[i]==255)i++;if(i>=n)return NULL;unsigned m=p[i++];if(m==217||m==218||m==0)return NULL;if(m==1||(m>=208&&m<=215))continue;if(i+2>n)return NULL;unsigned z=be16(p+i);if(z<2||z>n-i)return NULL;
  if(m>=192&&m<=207&&m!=196&&m!=200&&m!=204){return z>=8&&dimensions(be16(p+i+5),be16(p+i+3))?"jpeg":NULL;}i+=z;}
 return NULL;
}
static char*local_path(const char*uri){
 if(!uri||!g_str_has_prefix(uri,"file://")||strlen(uri)>4095)return NULL;
 gchar *host=NULL,*path=g_filename_from_uri(uri,&host,NULL);bool ok=path&&g_path_is_absolute(path)&&(!host||!*host||!g_ascii_strcasecmp(host,"localhost"));g_free(host);if(!ok)g_clear_pointer(&path,g_free);return path;
}
static void art_size(GdkPixbufLoader*l,int w,int h,gpointer data){
 bool*valid=data;if(!dimensions((unsigned)w,(unsigned)h)){*valid=false;gdk_pixbuf_loader_set_size(l,1,1);return;}
 int max=MAX(w,h);if(max>ART_SIDE)gdk_pixbuf_loader_set_size(l,MAX(1,w*ART_SIDE/max),MAX(1,h*ART_SIDE/max));
}
cairo_surface_t*media_art_load_local(const char*uri){
 char*path=local_path(uri);if(!path)return NULL;int fd=open(path,O_RDONLY|O_CLOEXEC|O_NOFOLLOW|O_NONBLOCK);g_free(path);if(fd<0)return NULL;
 struct stat st;if(fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_size<=0||st.st_size>ART_LIMIT){close(fd);return NULL;}
 size_t size=(size_t)st.st_size,offset=0;unsigned char*bytes=g_malloc(size);while(offset<size){ssize_t n=read(fd,bytes+offset,size-offset);if(n<0&&errno==EINTR)continue;if(n<=0)break;offset+=(size_t)n;}close(fd);
 const char*format=offset==size?art_format(bytes,size):NULL;if(!format){g_free(bytes);return NULL;}
 GdkPixbufLoader*l=gdk_pixbuf_loader_new_with_type(format,NULL);if(!l){g_free(bytes);return NULL;}
 bool valid=true;g_signal_connect(l,"size-prepared",G_CALLBACK(art_size),&valid);bool ok=gdk_pixbuf_loader_write(l,bytes,size,NULL);g_free(bytes);ok=gdk_pixbuf_loader_close(l,NULL)&&ok&&valid;
 GdkPixbuf*p=ok?gdk_pixbuf_loader_get_pixbuf(l):NULL;cairo_surface_t*out=NULL;
 if(p){int w=gdk_pixbuf_get_width(p),h=gdk_pixbuf_get_height(p),stride=gdk_pixbuf_get_rowstride(p),n=gdk_pixbuf_get_n_channels(p);int side=MIN(w,h),sx=(w-side)/2,sy=(h-side)/2;
  if(side>0&&w<=ART_SIDE&&h<=ART_SIDE&&(n==3||n==4)){out=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,side,side);if(cairo_surface_status(out)==CAIRO_STATUS_SUCCESS){const guchar*src=gdk_pixbuf_read_pixels(p);unsigned char*dst=cairo_image_surface_get_data(out);int pitch=cairo_image_surface_get_stride(out);for(int y=0;y<side;y++)for(int x=0;x<side;x++){const guchar*q=src+(sy+y)*stride+(sx+x)*n;uint32_t a=n==4?q[3]:255,r=(q[0]*a+127)/255,g=(q[1]*a+127)/255,b=(q[2]*a+127)/255;((uint32_t*)(dst+y*pitch))[x]=(a<<24)|(r<<16)|(g<<8)|b;}cairo_surface_mark_dirty(out);}else{cairo_surface_destroy(out);out=NULL;}}
 }
 g_object_unref(l);return out;
}
struct deferred_art{char*uri;uint64_t generation;};
static char*selected;static uint32_t identity,revision;static uint64_t generation;static bool pending;static cairo_surface_t*cover;
static void drop_surface(gpointer p){if(p)cairo_surface_destroy(p);}
static void free_request(gpointer data){struct deferred_art*r=data;g_free(r->uri);g_free(r);}
static void start(void);
static void decode(GTask*task,gpointer source,gpointer data,GCancellable*cancel){(void)source;(void)cancel;struct deferred_art*r=data;g_task_return_pointer(task,media_art_load_local(r->uri),drop_surface);}
static void complete(GObject*source,GAsyncResult*result,gpointer data){(void)source;(void)data;GTask*task=G_TASK(result);struct deferred_art*r=g_task_get_task_data(task);cairo_surface_t*out=g_task_propagate_pointer(task,NULL);pending=false;
 if(r->generation==generation){if(cover)cairo_surface_destroy(cover);cover=out;out=NULL;revision++;}
 if(out)cairo_surface_destroy(out);if(r->generation!=generation)start();
}
static void start(void){if(pending||!selected||!*selected)return;struct deferred_art*r=g_new0(struct deferred_art,1);r->uri=g_strdup(selected);r->generation=generation;GTask*t=g_task_new(NULL,NULL,complete,NULL);g_task_set_task_data(t,r,free_request);pending=true;g_task_run_in_thread(t,decode);g_object_unref(t);}
void media_art_select(const char*uri,uint32_t key){char*path=local_path(uri);const char*next=path?uri:"";if(!g_strcmp0(selected,next)&&identity==key){g_free(path);return;}g_free(path);g_free(selected);selected=g_strdup(next);identity=key;generation++;if(cover)cairo_surface_destroy(cover);cover=NULL;revision++;start();}
bool media_art_pending(void){return pending;}
uint32_t media_art_revision(void){return revision;}
bool media_art_draw(cairo_t*cr,int x,int y,int size){if(!cover||!cr||size<1||size>256)return false;int side=cairo_image_surface_get_width(cover);if(side<=0)return false;cairo_save(cr);double r=MIN(7.,size/6.);cairo_new_sub_path(cr);cairo_arc(cr,x+size-r,y+r,r,-1.57079632679,0);cairo_arc(cr,x+size-r,y+size-r,r,0,1.57079632679);cairo_arc(cr,x+r,y+size-r,r,1.57079632679,3.14159265359);cairo_arc(cr,x+r,y+r,r,3.14159265359,4.71238898038);cairo_close_path(cr);cairo_clip(cr);cairo_translate(cr,x,y);cairo_scale(cr,(double)size/side,(double)size/side);cairo_set_source_surface(cr,cover,0,0);cairo_pattern_set_filter(cairo_get_source(cr),CAIRO_FILTER_BILINEAR);cairo_paint(cr);cairo_restore(cr);return true;}
