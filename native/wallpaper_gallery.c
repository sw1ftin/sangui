#define _GNU_SOURCE
#include "wallpaper_gallery.h"
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <glib.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define GALLERY_RESULT_MAX 1024U
#define GALLERY_SCAN_MAX 8192U
#define GALLERY_IMAGE_BYTES (64ULL*1024*1024)
#define GALLERY_VIDEO_BYTES (4ULL*1024*1024*1024)
extern int32_t sangui_shm_gallery_kind(const uint8_t*,uint64_t);

struct wallpaper_catalog {
    char *root;
    int dirfd,truncated;
    GPtrArray *items;
};
static uint64_t hash_bytes(uint64_t h,const void*data,size_t n){
 const unsigned char*p=data;
 while(n--){h^=*p++;h*=1099511628211ULL;}
 return h?h:1;
}
static uint64_t file_stamp(const struct stat*s){
 uint64_t v[]={s->st_dev,s->st_ino,(uint64_t)s->st_size,(uint64_t)s->st_mtim.tv_sec,(uint64_t)s->st_mtim.tv_nsec,(uint64_t)s->st_ctim.tv_sec,(uint64_t)s->st_ctim.tv_nsec};
 return hash_bytes(14695981039346656037ULL,v,sizeof v);
}
uint64_t wallpaper_catalog_fd_stamp(int fd){struct stat st;return fd>=0&&!fstat(fd,&st)&&S_ISREG(st.st_mode)?file_stamp(&st):0;}
static void item_free(gpointer data){
 struct wallpaper_item_meta*i=data;g_free(i->name);g_free(i->path);g_free(i);
}
void wallpaper_catalog_free(struct wallpaper_catalog*c){
 if(!c)return;
 if(c->dirfd>=0)close(c->dirfd);
 g_clear_pointer(&c->items,g_ptr_array_unref);g_free(c->root);g_free(c);
}
static gint item_compare(gconstpointer a,gconstpointer b){
 const struct wallpaper_item_meta*x=*(const struct wallpaper_item_meta*const*)a,*y=*(const struct wallpaper_item_meta*const*)b;
 char*ka=g_utf8_collate_key_for_filename(x->name,-1),*kb=g_utf8_collate_key_for_filename(y->name,-1);
 int result=strcmp(ka,kb);g_free(ka);g_free(kb);
 return result?result:strcmp(x->name,y->name);
}
static int catalog_scan_raw(const char*root,GCancellable*cancel,struct wallpaper_catalog**out){
 if(!out)return -1;
 *out=NULL;
 if(!root||root[0]!='/'||strlen(root)>4095||!g_utf8_validate(root,-1,NULL))return -1;
 char*resolved=realpath(root,NULL);if(!resolved)return -1;
 if(strlen(resolved)>4095||!g_utf8_validate(resolved,-1,NULL)){free(resolved);return -1;}
 int base=open(resolved,O_RDONLY|O_DIRECTORY|O_CLOEXEC|O_NOFOLLOW);
 if(base<0){free(resolved);return -1;}
 int scanfd=dup(base);DIR*dir=scanfd>=0?fdopendir(scanfd):NULL;
 if(!dir){if(scanfd>=0)close(scanfd);close(base);free(resolved);return -1;}
 struct wallpaper_catalog*c=g_new0(struct wallpaper_catalog,1);
 c->root=g_strdup(resolved);free(resolved);c->dirfd=base;c->items=g_ptr_array_new_with_free_func(item_free);
 unsigned scanned=0;
 for(;;){
   if(cancel&&g_cancellable_is_cancelled(cancel)){closedir(dir);wallpaper_catalog_free(c);return -1;}
   errno=0;struct dirent*entry=readdir(dir);
   if(!entry){if(errno){closedir(dir);wallpaper_catalog_free(c);return -1;}break;}
   if(++scanned>GALLERY_SCAN_MAX){c->truncated=1;break;}
   const char*name=entry->d_name;
   if(name[0]=='.'||!g_utf8_validate(name,-1,NULL))continue;
   char*path=g_build_filename(c->root,name,NULL);
   struct stat st;
   if(strlen(path)>4095||fstatat(base,name,&st,AT_SYMLINK_NOFOLLOW)||!S_ISREG(st.st_mode)||st.st_size<=0||
      (uint64_t)st.st_size>GALLERY_VIDEO_BYTES){
      g_free(path);continue;
   }
   struct wallpaper_item_meta*i=g_new0(struct wallpaper_item_meta,1);
   i->name=g_strdup(name);i->path=path;i->size=(uint64_t)st.st_size;
   i->id=hash_bytes(14695981039346656037ULL,path,strlen(path));i->stamp=file_stamp(&st);
   g_ptr_array_add(c->items,i);
 }
 closedir(dir);
 *out=c;return 0;
}
/* Classification calls the Blood ABI only on the initiating/main thread. */
static void catalog_finish(struct wallpaper_catalog*c){
 for(guint i=c->items->len;i>0;i--){
   struct wallpaper_item_meta*m=g_ptr_array_index(c->items,i-1);
   m->kind=sangui_shm_gallery_kind((const uint8_t*)m->path,strlen(m->path));
   if(!m->kind||(m->kind==1&&m->size>GALLERY_IMAGE_BYTES))g_ptr_array_remove_index_fast(c->items,i-1);
 }
 g_ptr_array_sort(c->items,item_compare);
 GHashTable*seen=g_hash_table_new(g_int64_hash,g_int64_equal);
 for(guint i=0;i<c->items->len;){
   struct wallpaper_item_meta*item=g_ptr_array_index(c->items,i);
   if(g_hash_table_contains(seen,&item->id)){g_ptr_array_remove_index(c->items,i);continue;}
   g_hash_table_add(seen,&item->id);i++;
 }
 g_hash_table_unref(seen);
 if(c->items->len>GALLERY_RESULT_MAX){c->truncated=1;g_ptr_array_set_size(c->items,GALLERY_RESULT_MAX);}
}
int wallpaper_catalog_scan(const char*root,struct wallpaper_catalog**out){
 int rc=catalog_scan_raw(root,NULL,out);if(!rc)catalog_finish(*out);return rc;
}
static void catalog_scan_worker(GTask*t,gpointer source,gpointer data,GCancellable*cancel){
 (void)source;struct wallpaper_catalog*c=NULL;
 if(catalog_scan_raw(data,cancel,&c)!=0){
   if(!g_task_return_error_if_cancelled(t))g_task_return_new_error(t,G_IO_ERROR,G_IO_ERROR_FAILED,"Cannot scan wallpaper folder");
   return;
 }
 g_task_return_pointer(t,c,(GDestroyNotify)wallpaper_catalog_free);
}
void wallpaper_catalog_scan_async(const char*root,GCancellable*cancel,GAsyncReadyCallback cb,gpointer data){
 GTask*t=g_task_new(NULL,cancel,cb,data);
 g_task_set_task_data(t,g_strdup(root),g_free);
 g_task_run_in_thread(t,catalog_scan_worker);g_object_unref(t);
}
struct wallpaper_catalog*wallpaper_catalog_scan_finish(GAsyncResult*r){
 struct wallpaper_catalog*c=g_task_propagate_pointer(G_TASK(r),NULL);if(c)catalog_finish(c);return c;
}
size_t wallpaper_catalog_count(const struct wallpaper_catalog*c){return c?c->items->len:0;}
int wallpaper_catalog_truncated(const struct wallpaper_catalog*c){return c?c->truncated:0;}
const struct wallpaper_item_meta*wallpaper_catalog_item(const struct wallpaper_catalog*c,size_t i){
 return c&&i<c->items->len?g_ptr_array_index(c->items,(guint)i):NULL;
}
int wallpaper_catalog_open(const struct wallpaper_catalog*c,uint64_t id,uint64_t stamp){
 if(!c||!id||!stamp)return -1;
 for(guint i=0;i<c->items->len;i++){
   const struct wallpaper_item_meta*m=g_ptr_array_index(c->items,i);
   if(m->id!=id||m->stamp!=stamp)continue;
   int fd=openat(c->dirfd,m->name,O_RDONLY|O_CLOEXEC|O_NOFOLLOW|O_NONBLOCK);
   struct stat st;
   if(fd>=0&&(fstat(fd,&st)||!S_ISREG(st.st_mode)||file_stamp(&st)!=stamp)){close(fd);fd=-1;}
   return fd;
 }
 return -1;
}
