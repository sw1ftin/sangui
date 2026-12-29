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
#include <sys/mman.h>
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
static bool image_matches(int fd,const char*name,int width,int height){
 char path[64];g_snprintf(path,sizeof path,"/proc/self/fd/%d",fd);int w=0,h=0;GdkPixbufFormat*f=gdk_pixbuf_get_file_info(path,&w,&h);
 if(!f||w!=width||h!=height)return false;char*kind=gdk_pixbuf_format_get_name(f);bool ok=kind&&!strcmp(kind,g_str_has_suffix(name,".png")?"png":"jpeg");g_free(kind);
 if(!ok)return false;GdkPixbuf*p=gdk_pixbuf_new_from_file_at_scale(path,128,128,TRUE,NULL);if(!p)return false;g_object_unref(p);return true;
}
char *wallhaven_store_image(const char*root,const char*url,const uint8_t*b,size_t size,int width,int height){
 if(!root||!g_path_is_absolute(root)||wallhaven_url_kind(url)!=3||!b||!size||size>FILE_MAX||width<64||height<64||width>8192||height>8192||(uint64_t)width*height>16777216)return NULL;
 const char*name=strrchr(url,'/')+1;char*result=NULL;int d=-1,lock=-1,tmp=-1;char*id=NULL;
 if(g_mkdir_with_parents(root,0700))return NULL;int base=open(root,O_RDONLY|O_DIRECTORY|O_CLOEXEC);if(base<0)return NULL;
 int app=private_dir(base,"sangui");close(base);if(app<0)return NULL;int walls=private_dir(app,"wallpapers");close(app);if(walls<0)return NULL;d=private_dir(walls,"wallhaven");close(walls);if(d<0)return NULL;
 lock=openat(d,".lock",O_RDWR|O_CREAT|O_NOFOLLOW|O_CLOEXEC,0600);struct stat st;if(lock<0||!regular_owned(lock,&st)||flock(lock,LOCK_EX|LOCK_NB))goto out;
 int existing=openat(d,name,O_RDONLY|O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK);if(existing>=0){bool ok=regular_owned(existing,&st)&&st.st_size==(off_t)size&&matches_bytes(existing,b,size)&&image_matches(existing,name,width,height);close(existing);if(ok)result=g_build_filename(root,"sangui","wallpapers","wallhaven",name,NULL);goto out;}
 if(errno!=ENOENT||!room(d,size))goto out;
 char *uuid=g_uuid_string_random();id=g_strdup_printf(".tmp-%s",uuid);g_free(uuid);tmp=openat(d,id,O_RDWR|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0600);
 if(tmp<0||!write_all(tmp,b,size)||!image_matches(tmp,name,width,height)||fsync(tmp)||linkat(d,id,d,name,0))goto out;
 result=g_build_filename(root,"sangui","wallpapers","wallhaven",name,NULL);
 out:if(tmp>=0){close(tmp);unlinkat(d,id,0);}g_free(id);if(lock>=0)close(lock);close(d);return result;
}

uint8_t *wallhaven_thumbnail(const uint8_t*b,size_t size,size_t*out_size){
 if(out_size)*out_size=0;if(!b||!size||size>2U*1024*1024||!out_size)return NULL;
 int fd=memfd_create("sangui-wallhaven-thumbnail",MFD_CLOEXEC);if(fd<0)return NULL;
 char path[64];g_snprintf(path,sizeof path,"/proc/self/fd/%d",fd);int w=0,h=0;uint8_t*out=NULL;
 if(!write_all(fd,b,size))goto out;GdkPixbufFormat*f=gdk_pixbuf_get_file_info(path,&w,&h);
 if(!f||w<1||h<1||w>2048||h>2048||(uint64_t)w*h>4194304)return close(fd),NULL;
 char*kind=gdk_pixbuf_format_get_name(f);bool jpg=kind&&!strcmp(kind,"jpeg");g_free(kind);if(!jpg)goto out;
 GdkPixbuf*p=gdk_pixbuf_new_from_file_at_scale(path,512,320,TRUE,NULL);if(!p)goto out;
 char*encoded=NULL;gsize n=0;if(gdk_pixbuf_save_to_buffer(p,&encoded,&n,"png",NULL,NULL)&&n<=1024U*1024){out=(uint8_t*)encoded;*out_size=n;}else g_free(encoded);g_object_unref(p);
 out:close(fd);return out;
}
