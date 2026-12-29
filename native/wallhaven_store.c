#define _GNU_SOURCE
#include "wallhaven_store.h"
#include "wallhaven_fetch.h"
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

#define STORE_MAX (512ULL*1024*1024)
#define FILE_MAX (32U*1024*1024)
#define COUNT_MAX 64U
static bool regular_owned(int fd,struct stat*st){return !fstat(fd,st)&&S_ISREG(st->st_mode)&&st->st_uid==geteuid();}
static int private_dir(int root,const char*name){
 if(mkdirat(root,name,0700)&&errno!=EEXIST)return -1;
 int fd=openat(root,name,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);struct stat st;
 if(fd<0)return -1;if(fstat(fd,&st)||st.st_uid!=geteuid()||(st.st_mode&0022)){close(fd);return -1;}return fd;
}
static bool room(int fd,size_t size){
 DIR*d=fdopendir(dup(fd));if(!d)return false;struct dirent*e;uint64_t total=0;unsigned count=0;bool ok=true;
 while((e=readdir(d))){if(!g_str_has_prefix(e->d_name,"wallhaven-"))continue;struct stat st;
   if(fstatat(fd,e->d_name,&st,AT_SYMLINK_NOFOLLOW)||!S_ISREG(st.st_mode)||st.st_size<0){ok=false;break;}
   if((uint64_t)st.st_size>STORE_MAX-total||++count>=COUNT_MAX){ok=false;break;}total+=(uint64_t)st.st_size;
 }closedir(d);return ok&&size<=STORE_MAX-total;
}
static bool write_all(int fd,const uint8_t*b,size_t n){while(n){ssize_t k=write(fd,b,n);if(k<0&&errno==EINTR)continue;if(k<=0)return false;b+=k;n-=(size_t)k;}return true;}
static bool matches_bytes(int fd,const uint8_t*b,size_t n){uint8_t buf[4096];while(n){ssize_t k=read(fd,buf,MIN(n,sizeof buf));if(k<0&&errno==EINTR)continue;if(k<=0||memcmp(buf,b,(size_t)k))return false;b+=k;n-=(size_t)k;}return true;}
static unsigned be16(const uint8_t*p){return ((unsigned)p[0]<<8)|p[1];}
static uint32_t be32(const uint8_t*p){return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3];}
static bool bounded_dimensions(unsigned w,unsigned h,unsigned side,uint64_t pixels){return w&&h&&w<=side&&h<=side&&(uint64_t)w*h<=pixels;}
static bool png_dimensions(const uint8_t*b,size_t n,unsigned*w,unsigned*h){
 static const uint8_t magic[]={137,80,78,71,13,10,26,10};
 if(n<45||memcmp(b,magic,8)||be32(b+8)!=13||memcmp(b+12,"IHDR",4))return false;
 *w=be32(b+16);*h=be32(b+20);
 size_t i=8;bool data=false;
 while(n-i>=12){uint32_t len=be32(b+i);if(len>n-i-12)return false;
  const uint8_t*type=b+i+4;if(i!=8&&!memcmp(type,"IHDR",4))return false;
  if(!memcmp(type,"IDAT",4))data=true;
  if(!memcmp(type,"IEND",4))return data&&len==0&&n-i==12&&be32(b+i+8)==0xae426082;
  i+=(size_t)len+12;
 }
 return false;
}
static bool jpeg_dimensions(const uint8_t*b,size_t n,unsigned*w,unsigned*h){
 if(n<6||b[0]!=255||b[1]!=216||b[n-2]!=255||b[n-1]!=217)return false;
 size_t i=2;while(i+3<n){if(b[i++]!=255)return false;while(i<n&&b[i]==255)i++;if(i>=n)return false;unsigned marker=b[i++];
  if(marker==217||marker==218||marker==0)return false;if(marker==1||(marker>=208&&marker<=215))continue;
  if(i+2>n)return false;unsigned len=be16(b+i);if(len<2||len>n-i)return false;
  if(marker>=192&&marker<=207&&marker!=196&&marker!=200&&marker!=204){
   if(len<11||!b[i+7]||len!=8U+3U*b[i+7])return false;*h=be16(b+i+3);*w=be16(b+i+5);return true;
  }
  i+=len;
 }
 return false;
}
struct decode_size {unsigned width,height;int max_w,max_h;bool valid,seen;};
static void decode_prepared(GdkPixbufLoader*l,int w,int h,gpointer data){
 struct decode_size*s=data;s->seen=true;s->valid=w>0&&h>0&&(unsigned)w==s->width&&(unsigned)h==s->height;
 if(!s->valid){gdk_pixbuf_loader_set_size(l,1,1);return;}
 if(w>s->max_w||h>s->max_h){
  if((uint64_t)w*s->max_h>(uint64_t)h*s->max_w)gdk_pixbuf_loader_set_size(l,s->max_w,MAX(1,h*s->max_w/w));
  else gdk_pixbuf_loader_set_size(l,MAX(1,w*s->max_h/h),s->max_h);
 }
}
static GdkPixbuf*decode_image(const uint8_t*b,size_t n,bool png,unsigned side,uint64_t pixels,int width,int height,int max_w,int max_h){
 unsigned w=0,h=0;if(!(png?png_dimensions(b,n,&w,&h):jpeg_dimensions(b,n,&w,&h))||!bounded_dimensions(w,h,side,pixels)||(width>0&&(w!=(unsigned)width||h!=(unsigned)height)))return NULL;
 const char*kind=png?"png":"jpeg";GdkPixbufLoader*l=gdk_pixbuf_loader_new_with_type(kind,NULL);if(!l)return NULL;
 struct decode_size size={w,h,max_w,max_h,false,false};g_signal_connect(l,"size-prepared",G_CALLBACK(decode_prepared),&size);
 bool ok=gdk_pixbuf_loader_write(l,b,n,NULL);ok=gdk_pixbuf_loader_close(l,NULL)&&ok&&size.seen&&size.valid;
 GdkPixbuf*p=ok?gdk_pixbuf_loader_get_pixbuf(l):NULL;if(p&&gdk_pixbuf_get_width(p)<=max_w&&gdk_pixbuf_get_height(p)<=max_h)g_object_ref(p);else p=NULL;
 g_object_unref(l);return p;
}
char *wallhaven_store_image(const char*root,const char*url,const uint8_t*b,size_t size,int width,int height){
 if(!root||!g_path_is_absolute(root)||wallhaven_url_kind(url)!=3||!b||!size||size>FILE_MAX||width<64||height<64||width>8192||height>8192||(uint64_t)width*height>16777216)return NULL;
 const char*name=strrchr(url,'/')+1;GdkPixbuf*checked=decode_image(b,size,g_str_has_suffix(name,".png"),8192,16777216,width,height,128,128);if(!checked)return NULL;g_object_unref(checked);
 char*result=NULL;int d=-1,lock=-1,tmp=-1;char*id=NULL;
 if(g_mkdir_with_parents(root,0700))return NULL;int base=open(root,O_RDONLY|O_DIRECTORY|O_CLOEXEC);if(base<0)return NULL;
 int app=private_dir(base,"sangui");close(base);if(app<0)return NULL;int walls=private_dir(app,"wallpapers");close(app);if(walls<0)return NULL;d=private_dir(walls,"wallhaven");close(walls);if(d<0)return NULL;
 lock=openat(d,".lock",O_RDWR|O_CREAT|O_NOFOLLOW|O_CLOEXEC,0600);struct stat st;if(lock<0||!regular_owned(lock,&st)||flock(lock,LOCK_EX|LOCK_NB))goto out;
 int existing=openat(d,name,O_RDONLY|O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK);if(existing>=0){bool ok=regular_owned(existing,&st)&&st.st_size==(off_t)size&&matches_bytes(existing,b,size);close(existing);if(ok)result=g_build_filename(root,"sangui","wallpapers","wallhaven",name,NULL);goto out;}
 if(errno!=ENOENT||!room(d,size))goto out;
 char *uuid=g_uuid_string_random();id=g_strdup_printf(".tmp-%s",uuid);g_free(uuid);tmp=openat(d,id,O_RDWR|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0600);
 if(tmp<0||!write_all(tmp,b,size)||fsync(tmp)||linkat(d,id,d,name,0))goto out;
 result=g_build_filename(root,"sangui","wallpapers","wallhaven",name,NULL);
 out:if(tmp>=0){close(tmp);unlinkat(d,id,0);}g_free(id);if(lock>=0)close(lock);close(d);return result;
}

uint8_t *wallhaven_thumbnail(const uint8_t*b,size_t size,size_t*out_size){
 if(out_size)*out_size=0;if(!b||!size||size>2U*1024*1024||!out_size)return NULL;
 GdkPixbuf*p=decode_image(b,size,false,2048,4194304,0,0,512,320);if(!p)return NULL;
 uint8_t*out=NULL;char*encoded=NULL;gsize n=0;if(gdk_pixbuf_save_to_buffer(p,&encoded,&n,"png",NULL,NULL)&&n<=1024U*1024){out=(uint8_t*)encoded;*out_size=n;}else g_free(encoded);g_object_unref(p);return out;
}
