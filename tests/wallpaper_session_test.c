#include "../native/wallpaper_session.h"
#include <assert.h>
#include <glib/gstdio.h>
#include <string.h>
static void make(const char *dir,const char *name){char*p=g_build_filename(dir,name,NULL);assert(g_file_set_contents(p,"test",4,NULL));g_free(p);}
static void cleanup(const char *dir,const char *name){char*p=g_build_filename(dir,name,NULL);assert(!g_remove(p));g_free(p);assert(!g_rmdir(dir));}
static void await(struct wallpaper_session*s){while(wallpaper_session_busy(s))g_main_context_iteration(NULL,TRUE);}
int main(void){
 char*a=g_dir_make_tmp("sangui-gallery-a-XXXXXX",NULL),*b=g_dir_make_tmp("sangui-gallery-b-XXXXXX",NULL);assert(a&&b);make(a,"A.png");make(b,"B.jpg");
 struct wallpaper_session*s=wallpaper_session_new();assert(s&&!wallpaper_session_busy(s));
 assert(!wallpaper_session_scan(s,a));assert(!wallpaper_session_scan(s,b));assert(wallpaper_session_status(s)==2);await(s);
 assert(wallpaper_session_status(s)==1&&!strcmp(wallpaper_session_root(s),b));
 const struct wallpaper_catalog*c=wallpaper_session_catalog(s);assert(wallpaper_catalog_count(c)==1&&!strcmp(wallpaper_catalog_item(c,0)->name,"B.jpg"));
 assert(!wallpaper_session_scan(s,"/nonexistent/sangui-gallery"));await(s);assert(wallpaper_session_status(s)==-1&&!wallpaper_session_catalog(s));
 assert(!wallpaper_session_scan(s,a));wallpaper_session_free(s);while(g_main_context_pending(NULL))g_main_context_iteration(NULL,FALSE);
 cleanup(a,"A.png");cleanup(b,"B.jpg");g_free(a);g_free(b);
 g_print("PASS: gallery latest folder demand, stale cancellation, explicit scan failure and safe close\n");
}
