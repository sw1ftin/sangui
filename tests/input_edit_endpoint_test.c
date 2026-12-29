#define _GNU_SOURCE
#include "../native/input_edit_endpoint.h"
#include "../native/input_snapshot.h"
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <glib.h>
#include <glib/gstdio.h>
#include <pthread.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <sys/file.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>

typedef struct {int listener,count;const char*const*request,*const*reply;} Mock;
typedef struct {int listener,new_listener;const char*path;bool replace;int delay_ms;} Disturbance;
static void*serve(void*opaque){Mock*m=opaque;for(int i=0;i<m->count;i++){struct pollfd p={.fd=m->listener,.events=POLLIN};assert(poll(&p,1,2500)==1);int fd=accept4(m->listener,NULL,NULL,SOCK_CLOEXEC);assert(fd>=0);char b[256];size_t at=0;for(;;){ssize_t n=recv(fd,b+at,sizeof b-at,0);if(n<0&&errno==EINTR)continue;assert(n>=0);if(!n)break;at+=(size_t)n;assert(at<sizeof b);}assert(at==strlen(m->request[i])&&!memcmp(b,m->request[i],at));assert(send(fd,m->reply[i],strlen(m->reply[i]),MSG_NOSIGNAL)==(ssize_t)strlen(m->reply[i]));close(fd);}return NULL;}
static void*disturb(void*opaque){Disturbance*d=opaque;int fd=accept4(d->listener,NULL,NULL,SOCK_CLOEXEC);assert(fd>=0);char b[64];size_t at=0;for(;;){ssize_t n=recv(fd,b+at,sizeof b-at,0);assert(n>=0);if(!n)break;at+=(size_t)n;assert(at<sizeof b);}assert(at==8&&!memcmp(b,"j/status",8));if(d->delay_ms)g_usleep((gulong)d->delay_ms*1000);if(d->replace){assert(!unlink(d->path));struct sockaddr_un a={.sun_family=AF_UNIX};assert(strlen(d->path)<sizeof a.sun_path);strcpy(a.sun_path,d->path);d->new_listener=socket(AF_UNIX,SOCK_STREAM|SOCK_CLOEXEC,0);assert(d->new_listener>=0&&!bind(d->new_listener,(struct sockaddr*)&a,sizeof a)&&!listen(d->new_listener,4));}const char*reply="{\"configProvider\":\"lua\",\"backend\":\"wayland\"}";(void)send(fd,reply,strlen(reply),MSG_NOSIGNAL);close(fd);return NULL;}
static void no_connection(int listener){struct pollfd p={.fd=listener,.events=POLLIN};assert(poll(&p,1,20)==0);}
static void check_path(void){char path[108];assert(!input_edit_endpoint_path("/run/user/1000","test-id.2",path,sizeof path));assert(!strcmp(path,"/run/user/1000/hypr/test-id.2/.socket.sock"));assert(input_edit_endpoint_path("relative","good",path,sizeof path));assert(input_edit_endpoint_path("/run/user/../1000","good",path,sizeof path));assert(input_edit_endpoint_path("/run/user/1000","../escape",path,sizeof path));assert(input_edit_endpoint_path("/run/user/1000","..",path,sizeof path));assert(input_edit_endpoint_path("/run/user/1000","bad name",path,sizeof path));assert(input_edit_endpoint_path("/","good",path,sizeof path));assert(input_edit_endpoint_path("/run/user/1000","good",path,8));}
int main(void){
    check_path();char*root=g_dir_make_tmp("sangui-edit-fixture-XXXXXX",NULL);assert(root);char*hypr=g_build_filename(root,"hypr",NULL),*instance=g_build_filename(hypr,"fixture",NULL),*lock=g_build_filename(root,"sangui-input-edit.lock",NULL),*socket_path=g_build_filename(instance,".socket.sock",NULL);
    assert(!g_mkdir(hypr,0700)&&!g_mkdir(instance,0700));g_setenv("XDG_RUNTIME_DIR",root,1);g_setenv("HYPRLAND_INSTANCE_SIGNATURE","fixture",1);g_unsetenv("NIRI_SOCKET");g_unsetenv("WAYLAND_SOCKET");
    InputEditSeen seen;assert(input_edit_local_observe(INPUT_SENSITIVITY,&seen,100)==EDIT_UNAVAILABLE); /* missing socket */
    struct sockaddr_un a={.sun_family=AF_UNIX};assert(strlen(socket_path)<sizeof a.sun_path);strcpy(a.sun_path,socket_path);int listener=socket(AF_UNIX,SOCK_STREAM|SOCK_CLOEXEC,0);if(listener<0&&(errno==EPERM||errno==EACCES||errno==EOPNOTSUPP)){assert(!g_getenv("CI")&&!g_getenv("SANGUI_REQUIRE_INPUT_ENDPOINT"));puts("SKIP: named UNIX listeners unavailable locally; path validation passed");goto cleanup;}assert(listener>=0);
    int bound=bind(listener,(struct sockaddr*)&a,sizeof a);if(bound<0&&(errno==EPERM||errno==EACCES||errno==EOPNOTSUPP)){assert(!g_getenv("CI")&&!g_getenv("SANGUI_REQUIRE_INPUT_ENDPOINT"));puts("SKIP: named UNIX listeners unavailable locally; path validation passed");close(listener);goto cleanup;}
    assert(bound==0&&!listen(listener,8));
    const char*status="{\"configProvider\":\"lua\",\"backend\":\"wayland\"}",*old="{\"option\":\"input.sensitivity\",\"float\":0.20,\"set\":true}",*new="{\"option\":\"input.sensitivity\",\"float\":0.30,\"set\":true}";
    const char*req1[]={"j/status","j/getoption input.sensitivity"};const char*rep1[]={status,old};Mock m={listener,2,req1,rep1};pthread_t thread;assert(!pthread_create(&thread,NULL,serve,&m));assert(input_edit_local_observe(INPUT_SENSITIVITY,&seen,1000)==EDIT_READY&&seen.units==20);assert(!pthread_join(thread,NULL));
    const char*req2[]={"j/status","j/getoption input.sensitivity","/eval hl.config({[\"input.sensitivity\"]=0.30})","j/status","j/getoption input.sensitivity"};const char*rep2[]={status,old,"ok",status,new};m=(Mock){listener,5,req2,rep2};assert(!pthread_create(&thread,NULL,serve,&m));assert(input_edit_local_apply(&seen,30,1000)==EDIT_OBSERVED);assert(!pthread_join(thread,NULL));
    int fd=open(lock,O_RDWR|O_CLOEXEC);assert(fd>=0&&!flock(fd,LOCK_EX|LOCK_NB));assert(input_edit_local_observe(INPUT_SENSITIVITY,&seen,100)==EDIT_UNAVAILABLE);close(fd);no_connection(listener);
    g_setenv("WAYLAND_SOCKET","3",1);assert(input_edit_local_observe(INPUT_SENSITIVITY,&seen,100)==EDIT_UNAVAILABLE);g_unsetenv("WAYLAND_SOCKET");g_setenv("NIRI_SOCKET","unused",1);assert(input_edit_local_observe(INPUT_SENSITIVITY,&seen,100)==EDIT_UNAVAILABLE);g_unsetenv("NIRI_SOCKET");
    assert(!unlink(lock));assert(!symlink(socket_path,lock));assert(input_edit_local_observe(INPUT_SENSITIVITY,&seen,100)==EDIT_UNAVAILABLE);assert(!unlink(lock));
    char*alias=g_build_filename(root,"runtime-alias",NULL);assert(!symlink(root,alias));g_setenv("XDG_RUNTIME_DIR",alias,1);assert(input_edit_local_observe(INPUT_SENSITIVITY,&seen,100)==EDIT_UNAVAILABLE);no_connection(listener);g_setenv("XDG_RUNTIME_DIR",root,1);assert(!unlink(alias));g_free(alias);
    char*parent=g_path_get_dirname(root),*base=g_path_get_basename(root);alias=g_build_filename(root,"parent-alias",NULL);assert(!symlink(parent,alias));char*through=g_build_filename(alias,base,NULL);g_setenv("XDG_RUNTIME_DIR",through,1);assert(input_edit_local_observe(INPUT_SENSITIVITY,&seen,100)==EDIT_UNAVAILABLE);no_connection(listener);g_setenv("XDG_RUNTIME_DIR",root,1);assert(!unlink(alias));g_free(through);g_free(alias);g_free(parent);g_free(base);
    Disturbance slow={.listener=listener,.new_listener=-1,.path=socket_path,.delay_ms=300};assert(!pthread_create(&thread,NULL,disturb,&slow));gint64 start=g_get_monotonic_time();assert(input_edit_local_observe(INPUT_SENSITIVITY,&seen,60)==EDIT_UNAVAILABLE);assert(g_get_monotonic_time()-start<250000);assert(!pthread_join(thread,NULL));no_connection(listener);
    Disturbance replaced={.listener=listener,.new_listener=-1,.path=socket_path,.replace=true};assert(!pthread_create(&thread,NULL,disturb,&replaced));assert(input_edit_local_observe(INPUT_SENSITIVITY,&seen,1000)==EDIT_UNAVAILABLE);assert(!pthread_join(thread,NULL));assert(replaced.new_listener>=0);no_connection(replaced.new_listener);close(replaced.new_listener);
    close(listener);puts("PASS: named synthetic endpoint, exact typed readback, lock, bounded timeout, inode replacement, inherited/foreign/symlink refusal");
 cleanup: g_unlink(socket_path);g_unlink(lock);g_rmdir(instance);g_rmdir(hypr);g_rmdir(root);g_free(socket_path);g_free(lock);g_free(instance);g_free(hypr);g_free(root);return 0;
}
