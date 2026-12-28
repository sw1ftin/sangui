/* A pidfd can be opened even when the signal syscall is filtered. Exercise
 * the real child-close path with only pidfd_send_signal fault-injected. */
#define _GNU_SOURCE
#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <unistd.h>

#if defined(SYS_pidfd_open) && defined(SYS_pidfd_send_signal)
static int failure, attempts;
static long denied_syscall(long number, ...) {
    assert(number == SYS_pidfd_send_signal);
    attempts++;
    errno=failure;
    return -1;
}
#define syscall denied_syscall
#include "../native/video_process.c"
#undef syscall

static volatile sig_atomic_t owned_child;
static void timed_out(int sig) {
    (void)sig;
    pid_t pid=(pid_t)owned_child;
    if (pid>0) {
        pid_t result;
        do result=waitpid(pid,NULL,WNOHANG); while (result<0&&errno==EINTR);
        /* In this single-threaded fixture, a live child remains ours until
           reaped. ECHILD (or an already-dead child) must never be signalled. */
        if (result==0) {
            (void)kill(pid,SIGKILL);
            while (waitpid(pid,NULL,0)<0&&errno==EINTR) {}
        }
    }
    _exit(124);
}
static int exercise(int error) {
    int ready[2];
    assert(pipe(ready)==0);
    pid_t pid=fork();
    assert(pid>=0);
    if (!pid) {
        close(ready[0]);
        signal(SIGTERM,SIG_IGN);
        assert(write(ready[1],"r",1)==1);
        close(ready[1]);
        for (;;) pause();
    }
    owned_child=pid;
    close(ready[1]);
    char marker;
    assert(read(ready[0],&marker,1)==1);
    close(ready[0]);
    int fd=(int)syscall(SYS_pidfd_open,pid,0);
    if (fd<0) {
        (void)kill(pid,SIGKILL);
        assert(waitpid(pid,NULL,0)==pid);
        owned_child=0;
        puts("SKIP: pidfd_open unavailable");
        return 0;
    }
    struct child *child=calloc(1,sizeof *child);
    assert(child);
    child->pid=pid;child->pidfd=fd;
    failure=error;attempts=0;
    alarm(3);
    sangui_shm_video_close((uint64_t)(uintptr_t)child);
    alarm(0);
    assert(attempts==2); /* Child ignores TERM; both signals use fallback. */
    assert(waitpid(pid,NULL,WNOHANG)==-1&&errno==ECHILD);
    owned_child=0;
    return 1;
}
int main(void) {
    signal(SIGALRM,timed_out);
    /* Simulate a live reused PID that is not a child, safely using the
       probe's own PID. A broken watchdog would SIGKILL only the probe. */
    pid_t probe=fork();
    assert(probe>=0);
    if (!probe) {
        owned_child=getpid();
        timed_out(SIGALRM);
    }
    int status;
    assert(waitpid(probe,&status,0)==probe);
    assert(WIFEXITED(status)&&WEXITSTATUS(status)==124);
    if (!exercise(EPERM)||!exercise(ENOSYS)) return 0;
    puts("PASS: denied pidfd signal falls back to owned-child signals and reaps child");
    return 0;
}
#else
#include <stdio.h>
int main(void) { puts("SKIP: pidfd syscall definitions unavailable");return 0; }
#endif
