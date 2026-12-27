#include "lock_bridge.h"
#include "notifications_bus.h"
#include <glib.h>
#include <stdio.h>
#include <sys/wait.h>

static char* locker_path(void){
 char*exe=g_file_read_link("/proc/self/exe",NULL);char*path=NULL;
 if(exe){char*dir=g_path_get_dirname(exe);path=g_build_filename(dir,"sangui-lock",NULL);g_free(dir);g_free(exe);
   if(!g_file_test(path,G_FILE_TEST_IS_EXECUTABLE)||!g_file_test(path,G_FILE_TEST_IS_REGULAR))g_clear_pointer(&path,g_free);}
 return path?path:g_find_program_in_path("sangui-lock");
}
static int locker_run(const char*path,bool check,bool quiet){
 GError*err=NULL;gint status=0;char*argv[]={(char*)path,check?"--check":"--lock",NULL};
 gboolean ok=g_spawn_sync(NULL,argv,NULL,quiet?G_SPAWN_STDOUT_TO_DEV_NULL|G_SPAWN_STDERR_TO_DEV_NULL:0,NULL,NULL,NULL,NULL,&status,&err);
 if(!ok){if(!quiet&&err)fprintf(stderr,"sangui: %s\n",err->message);g_clear_error(&err);return 2;}
 return WIFEXITED(status)?WEXITSTATUS(status):2;
}
int sangui_lock_cli(bool check){char*path=locker_path();if(!path){fprintf(stderr,"sangui: optional sangui-lock executable is not installed\n");return 2;}int result=locker_run(path,check,false);g_free(path);return result;}
int sangui_lock_check(void){char*path=locker_path();if(!path)return 2;int result=locker_run(path,true,true);g_free(path);return result;}
static GPid active_locker;
static void lock_exited(GPid pid,gint status,gpointer data){(void)data;g_spawn_close_pid(pid);active_locker=0;if(WIFEXITED(status)&&WEXITSTATUS(status)==0)sangui_notice_local_lock(false);}
int sangui_lock_launch(void){
 if(active_locker)return 0;
 char*path=locker_path();if(!path)return 2;if(locker_run(path,true,true)){g_free(path);return 2;}
 char*argv[]={path,"--lock",NULL};GPid pid=0;sangui_notice_local_lock(true);bool ok=g_spawn_async(NULL,argv,NULL,G_SPAWN_DO_NOT_REAP_CHILD,NULL,NULL,&pid,NULL);g_free(path);if(ok){active_locker=pid;g_child_watch_add(pid,lock_exited,NULL);}else sangui_notice_local_lock(false);return ok?0:2;
}
