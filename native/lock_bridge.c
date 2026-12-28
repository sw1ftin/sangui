#include "lock_bridge.h"
#include "notifications_bus.h"
#include <glib.h>
#include <stdio.h>
#include <sys/wait.h>
#include <sys/socket.h>
#include <unistd.h>
#include <errno.h>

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
static int observer=-1;
static bool confirmed;
static void observer_close(void){if(observer>=0)close(observer);observer=-1;confirmed=false;}
int sangui_lock_observer_fd(void){return observer;}
bool sangui_lock_confirmed(void){
 if(observer<0||!active_locker)return false;
 char msg;ssize_t n;
 while((n=recv(observer,&msg,1,MSG_DONTWAIT))>0){if(msg=='L')confirmed=true;else if(msg=='U')confirmed=false;else{observer_close();return false;}}
 if(n==0||(n<0&&errno!=EAGAIN&&errno!=EWOULDBLOCK)){observer_close();return false;}
 return confirmed;
}
static void lock_exited(GPid pid,gint status,gpointer data){(void)data;g_spawn_close_pid(pid);active_locker=0;observer_close();if(WIFEXITED(status)&&WEXITSTATUS(status)==0)sangui_notice_local_lock(false);}
int sangui_lock_launch(void){
 if(active_locker)return 0;
 char*path=locker_path();if(!path)return 2;if(locker_run(path,true,true)){g_free(path);return 2;}
 char*argv[]={path,"--lock",NULL};GPid pid=0;sangui_notice_local_lock(true);bool ok=g_spawn_async(NULL,argv,NULL,G_SPAWN_DO_NOT_REAP_CHILD,NULL,NULL,&pid,NULL);g_free(path);if(ok){active_locker=pid;g_child_watch_add(pid,lock_exited,NULL);}else sangui_notice_local_lock(false);return ok?0:2;
}

/* The observer is only used for opted-in automatic lock. The manual path
 * above stays unchanged, including compatibility with older lockers. */
int sangui_lock_launch_observed(void){
 if(active_locker)return observer>=0?0:2;
 char*path=locker_path();if(!path)return 2;if(locker_run(path,true,true)){g_free(path);return 2;}
 int pair[2];if(socketpair(AF_UNIX,SOCK_SEQPACKET|SOCK_CLOEXEC|SOCK_NONBLOCK,0,pair)<0){g_free(path);return 2;}
 const char*argv[]={path,"--lock-observer","3",NULL};int target=3;GPid pid=0;
 sangui_notice_local_lock(true);
 bool ok=g_spawn_async_with_pipes_and_fds(NULL,argv,NULL,G_SPAWN_DO_NOT_REAP_CHILD,NULL,NULL,-1,-1,-1,&pair[1],&target,1,&pid,NULL,NULL,NULL,NULL);
 close(pair[1]);g_free(path);if(!ok){close(pair[0]);sangui_notice_local_lock(false);return 2;}
 observer_close();observer=pair[0];active_locker=pid;g_child_watch_add(pid,lock_exited,NULL);return 0;
}
