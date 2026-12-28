/* A pidfd may open while pidfd_send_signal is filtered. Fault-inject that
 * one syscall and exercise only inert, owned children (no capture backend). */
#define _GNU_SOURCE
#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <unistd.h>
#if defined(SYS_pidfd_open) && defined(SYS_pidfd_send_signal)
static int failure,attempts;
static long denied_syscall(long number,...){
 assert(number==SYS_pidfd_send_signal);attempts++;errno=failure;return -1;
}
#define syscall denied_syscall
#include "../native/recording_backend.c"
#undef syscall
static volatile sig_atomic_t owned_child;
static void watchdog(int sig){
 (void)sig;pid_t pid=(pid_t)owned_child;
 if(pid>0){
   pid_t r;do r=waitpid(pid,NULL,WNOHANG);while(r<0&&errno==EINTR);
   if(r==0){(void)kill(pid,SIGKILL);while(waitpid(pid,NULL,0)<0&&errno==EINTR){}}
 }
 _exit(124);
}
static RecorderSession*fixture(int error){
 int ready[2];assert(pipe(ready)==0);pid_t pid=fork();assert(pid>=0);
 if(!pid){
   close(ready[0]);signal(SIGINT,SIG_IGN);signal(SIGTERM,SIG_IGN);
   assert(write(ready[1],"r",1)==1);close(ready[1]);for(;;)pause();
 }
 owned_child=pid;close(ready[1]);char b;assert(read(ready[0],&b,1)==1);close(ready[0]);
 int fd=(int)syscall(SYS_pidfd_open,pid,0);
 if(fd<0){kill(pid,SIGKILL);assert(waitpid(pid,NULL,0)==pid);owned_child=0;puts("SKIP: pidfd_open unavailable");return NULL;}
 RecorderSession*s=calloc(1,sizeof *s);assert(s);
 s->pid=pid;s->pidfd=fd;s->dirfd=s->tmpfd=-1;s->state=RECORDER_RUNNING;
 failure=error;attempts=0;return s;
}
static int exercise(int error){
 RecorderSession*s=fixture(error);if(!s)return 0;pid_t pid=s->pid;
 alarm(3);assert(recorder_stop(s)==0);s->deadline=0;
 while(recorder_poll(s)==RECORDER_STOPPING){struct timespec t={.tv_nsec=1000000};nanosleep(&t,NULL);}
 alarm(0);assert(s->state==RECORDER_FAILED&&attempts==2&&s->pid==0);
 assert(waitpid(pid,NULL,WNOHANG)==-1&&errno==ECHILD);owned_child=0;recorder_close(s);
 s=fixture(error);if(!s)return 0;pid=s->pid;
 alarm(3);recorder_close(s);alarm(0);
 assert(attempts==1&&waitpid(pid,NULL,WNOHANG)==-1&&errno==ECHILD);owned_child=0;
 return 1;
}
int main(void){
 signal(SIGALRM,watchdog);
 /* The caller's own PID isn't its child, so a stale non-owned identity is
    never used as a fallback target. */
 RecorderSession stale={.pid=getpid(),.pidfd=-1,.dirfd=-1,.tmpfd=-1,.state=RECORDER_RUNNING};
 signal_child(&stale,SIGKILL);assert(stale.pid==0&&attempts==0);
 if(!exercise(EPERM)||!exercise(ENOSYS))return 0;
 puts("PASS: denied/unavailable pidfd signals fall back only to owned recorder children and reap on timeout or close");
 return 0;
}
#else
#include <stdio.h>
int main(void){puts("SKIP: pidfd syscall definitions unavailable");return 0;}
#endif
