#define _GNU_SOURCE
#include "video_process.h"
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/prctl.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

struct child { pid_t pid; int pidfd; };

static char *backend(void) {
    const char *path=getenv("PATH");
    if (!path) return NULL;
    char *dirs=strdup(path), *cursor=NULL, *exe=NULL;
    if (!dirs) return NULL;
    for (char *dir=strtok_r(dirs,":",&cursor);dir;dir=strtok_r(NULL,":",&cursor)) {
        if (*dir!='/') continue;
        char candidate[PATH_MAX];
        int n=snprintf(candidate,sizeof candidate,"%s/mpvpaper",dir);
        struct stat st;
        if (n<0 || (size_t)n>=sizeof candidate || access(candidate,X_OK) ||
            stat(candidate,&st) || !S_ISREG(st.st_mode)) continue;
        exe=realpath(candidate,NULL);
        if (exe) break;
    }
    free(dirs);
    return exe;
}
int32_t sangui_shm_video_available(void) {
    char *exe=backend();
    int found=exe!=NULL;
    free(exe);
    return found;
}
static char *copy_arg(const uint8_t *arg,uint64_t len,size_t cap) {
    if (!arg || !len || len>=cap || memchr(arg,0,(size_t)len)) return NULL;
    return strndup((const char*)arg,(size_t)len);
}
static int exact_output(const char *s) {
    if (*s=='-' || !strcasecmp(s,"ALL")) return 0;
    for (;*s;s++) if (!((*s>='0'&&*s<='9')||(*s>='A'&&*s<='Z')||
                         (*s>='a'&&*s<='z')||*s=='-'||*s=='.'||*s=='_')) return 0;
    return 1;
}
static const char *format(const char *path) {
    const char *ext=strrchr(path,'.');
    if (!ext) return NULL;
    if (!strcasecmp(ext,".mp4")||!strcasecmp(ext,".mov")||!strcasecmp(ext,".m4v")) return "mov";
    if (!strcasecmp(ext,".mkv")||!strcasecmp(ext,".webm")) return "matroska";
    if (!strcasecmp(ext,".avi")) return "avi";
    if (!strcasecmp(ext,".ogv")) return "ogg";
    return NULL;
}
/* Only a closed set of mpv options crosses the ABI; paths/outputs remain
 * separate argv entries, never shell strings or interpolated mpv options. */
static int safe_options(const char *opts,const char *path) {
    const char *fmt=format(path);
    if (!fmt) return 0;
    char expected[256];
    int n=snprintf(expected,sizeof expected,
        "no-config no-audio loop-file=inf ytdl=no load-scripts=no demuxer=lavf demuxer-lavf-format=%s demuxer-lavf-o=protocol_whitelist=file",fmt);
    if (n<0 || (size_t)n>=sizeof expected) return 0;
    if(strncmp(opts,expected,(size_t)n))return 0;
    const char*suffix=opts+n;if(!strncmp(suffix," hwdec=auto-safe",16))suffix+=16;
    return !*suffix||!strcmp(suffix," panscan=1.0")||!strcmp(suffix," keepaspect=no");
}
static int poll_child(struct child *c) {
    if (c->pid<=0) return 0;
    pid_t r;
    do r=waitpid(c->pid,NULL,WNOHANG); while (r<0&&errno==EINTR);
    if (r==0) return 1;
    c->pid=0;
    return 0;
}
static void signal_child(struct child *c,int sig) {
    if (!poll_child(c)) return;
#ifdef SYS_pidfd_send_signal
    if (c->pidfd>=0) {
        if (syscall(SYS_pidfd_send_signal,c->pidfd,sig,NULL,0)==0||errno==ESRCH) return;
        /* A seccomp filter may deny pidfd_send_signal but allow kill.
           Recheck the still-owned child before using the PID fallback. */
        if (!poll_child(c)) return;
    }
#endif
    /* Child PID cannot be reused until our waitpid reaps it. Host must
       not use waitpid(-1) or SIGCHLD=SIG_IGN for these owned children. */
    (void)kill(c->pid,sig);
}
int32_t sangui_shm_video_status(uint64_t handle) {
    struct child *c=(struct child*)(uintptr_t)handle;
    return c?poll_child(c):0;
}
void sangui_shm_video_close(uint64_t handle) {
    struct child *c=(struct child*)(uintptr_t)handle;
    if (!c) return;
    signal_child(c,SIGTERM);
    const struct timespec delay={.tv_nsec=10000000};
    for (int i=0;i<20&&poll_child(c);i++) nanosleep(&delay,NULL);
    if (poll_child(c)) {
        signal_child(c,SIGKILL);
        if (c->pid>0) while (waitpid(c->pid,NULL,0)<0&&errno==EINTR) {}
    }
    if (c->pidfd>=0) close(c->pidfd);
    free(c);
}
uint64_t sangui_shm_video_start(const uint8_t *output,uint64_t olen,
    const uint8_t *file,uint64_t flen,const uint8_t *options,uint64_t optlen) {
    char *out=copy_arg(output,olen,128), *path=copy_arg(file,flen,PATH_MAX);
    char *opts=copy_arg(options,optlen,256), *exe=backend();
    struct child *c=NULL;
    struct stat st;
    if (!out||!path||!opts||!exe||!exact_output(out)||path[0]!='/'||
        stat(path,&st)||!S_ISREG(st.st_mode)||access(path,R_OK)||!safe_options(opts,path)) goto done;
    c=calloc(1,sizeof *c);
    if (!c) goto done;
    c->pidfd=-1;
    int errpipe[2];
    if (pipe2(errpipe,O_CLOEXEC)) { free(c);c=NULL;goto done; }
    int nullfd=open("/dev/null",O_RDWR|O_CLOEXEC);
    if (nullfd<0) {close(errpipe[0]);close(errpipe[1]);free(c);c=NULL;goto done;}
    long maxfd=sysconf(_SC_OPEN_MAX);
    if (maxfd<0) maxfd=1024;
    pid_t parent=getpid();
    /* Bottom layer remains behind regular windows and above our static fallback. */
    char *argv[]={exe,"-l","bottom","-o",opts,"--",out,path,NULL};
    pid_t pid=fork();
    if (pid==0) {
        close(errpipe[0]);
        if (prctl(PR_SET_PDEATHSIG,SIGKILL)<0||getppid()!=parent) _exit(127);
        if (dup2(nullfd,0)<0||dup2(nullfd,1)<0||dup2(nullfd,2)<0) _exit(127);
#ifdef SYS_close_range
        if (syscall(SYS_close_range,3u,~0u,4u)<0)
#endif
            for (long fd=3;fd<maxfd;fd++) if (fd!=errpipe[1]) close((int)fd);
        execv(exe,argv);
        unsigned char failed=1;
        (void)write(errpipe[1],&failed,1);
        _exit(127);
    }
    close(nullfd);close(errpipe[1]);
    if (pid<0) {close(errpipe[0]);free(c);c=NULL;goto done;}
    c->pid=pid;
#ifdef SYS_pidfd_open
    c->pidfd=(int)syscall(SYS_pidfd_open,pid,0);
#endif
    unsigned char failed=0;
    ssize_t n;
    do n=read(errpipe[0],&failed,1); while(n<0&&errno==EINTR);
    close(errpipe[0]);
    if (n!=0) {sangui_shm_video_close((uint64_t)(uintptr_t)c);c=NULL;}
done:
    free(out);free(path);free(opts);free(exe);
    return (uint64_t)(uintptr_t)c;
}
