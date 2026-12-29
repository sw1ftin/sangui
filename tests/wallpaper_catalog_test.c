#define _GNU_SOURCE
#include "../native/wallpaper_gallery.h"
#include <assert.h>
#include <fcntl.h>
#include <gio/gio.h>
#include <glib/gstdio.h>
#include <unistd.h>
#include <string.h>
static void file(const char*root,const char*name){
 char*p=g_build_filename(root,name,NULL);assert(g_file_set_contents(p,"fixture",7,NULL));g_free(p);
}
static void remove_all(const char*root){
 GDir*d=g_dir_open(root,0,NULL);assert(d);const char*n;
 while((n=g_dir_read_name(d))){char*p=g_build_filename(root,n,NULL);if(g_file_test(p,G_FILE_TEST_IS_DIR)&&!g_file_test(p,G_FILE_TEST_IS_SYMLINK))g_rmdir(p);else g_remove(p);g_free(p);}g_dir_close(d);g_rmdir(root);
}
struct scan_result {int done;struct wallpaper_catalog *catalog;};
static void completed(GObject *source,GAsyncResult *r,gpointer data){
 (void)source;struct scan_result*s=data;s->catalog=wallpaper_catalog_scan_finish(r);s->done=1;
}
static void await(struct scan_result*s){while(!s->done)g_main_context_iteration(NULL,TRUE);}
int main(void){
 char*root=g_dir_make_tmp("sangui-wallpaper-catalog-XXXXXX",NULL);assert(root);
 file(root,"A.PNG");file(root,"b.jpg");file(root,"loop.webm");file(root,".hidden.png");file(root,"playlist.m3u");
 char*p=g_build_filename(root,"nested.png",NULL);assert(g_mkdir(p,0700)==0);g_free(p);
 p=g_build_filename(root,"alias.png",NULL);assert(symlink("/dev/null",p)==0);g_free(p);
 p=g_build_filename(root,"oversize.png",NULL);int fd=open(p,O_CREAT|O_WRONLY|O_EXCL,0600);assert(fd>=0&&ftruncate(fd,65*1024*1024)==0);close(fd);g_free(p);
 struct scan_result async={0};
 wallpaper_catalog_scan_async(root,NULL,completed,&async);assert(!async.done);await(&async);
 assert(async.catalog&&wallpaper_catalog_count(async.catalog)==3);wallpaper_catalog_free(async.catalog);
 GCancellable*cancel=g_cancellable_new();g_cancellable_cancel(cancel);async=(struct scan_result){0};
 wallpaper_catalog_scan_async(root,cancel,completed,&async);await(&async);assert(!async.catalog);g_object_unref(cancel);
 struct wallpaper_catalog*c=NULL;assert(wallpaper_catalog_scan("relative",&c)!=0&&!c);
 assert(wallpaper_catalog_scan(root,&c)==0&&c&&wallpaper_catalog_count(c)==3&&!wallpaper_catalog_truncated(c));
 const struct wallpaper_item_meta*a=wallpaper_catalog_item(c,0),*b=wallpaper_catalog_item(c,1),*v=wallpaper_catalog_item(c,2);
 assert(a&&b&&v&&!strcmp(a->name,"A.PNG")&&!strcmp(b->name,"b.jpg")&&!strcmp(v->name,"loop.webm"));
 assert(a->kind==1&&b->kind==1&&v->kind==2&&a->id&&a->stamp&&a->id!=b->id);
 uint64_t id=a->id,stamp=a->stamp;fd=wallpaper_catalog_open(c,id,stamp);assert(fd>=0);close(fd);
 assert(wallpaper_catalog_open(c,id,stamp+1)<0);
 p=g_build_filename(root,"A.PNG",NULL);assert(g_file_set_contents(p,"changed file",12,NULL));g_free(p);
 assert(wallpaper_catalog_open(c,id,stamp)<0);wallpaper_catalog_free(c);c=NULL;
 assert(wallpaper_catalog_scan(root,&c)==0);a=wallpaper_catalog_item(c,0);assert(a->id==id&&a->stamp!=stamp);
 wallpaper_catalog_free(c);c=NULL;
 for(int i=0;i<1050;i++){char n[32];g_snprintf(n,sizeof n,"image-%04d.png",i);file(root,n);}
 assert(wallpaper_catalog_scan(root,&c)==0&&wallpaper_catalog_count(c)==1024&&wallpaper_catalog_truncated(c));
 wallpaper_catalog_free(c);remove_all(root);g_free(root);
 g_print("PASS: actual bounded explicit-folder catalog, regular supported files only, no symlink traversal, stable selection and exact file-stamp reopen\n");
}
