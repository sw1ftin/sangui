#define _GNU_SOURCE
#include "auth.h"
#include <security/pam_appl.h>
#include <glib.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <pwd.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <errno.h>

static bool service_exists(void){
 // Require the explicit system-admin service. Never allow PAM's implicit "other" fallback.
 int fd=open("/etc/pam.d/sangui-lock",O_RDONLY|O_CLOEXEC|O_NOFOLLOW);if(fd<0)return false;
 struct stat st;bool ok=!fstat(fd,&st)&&S_ISREG(st.st_mode)&&st.st_uid==0&&!(st.st_mode&(S_IWGRP|S_IWOTH))&&st.st_size>0;
 close(fd);return ok;
}
struct conversation {const char*password;bool used;};
static int ask(int n,const struct pam_message**msg,struct pam_response**resp,void*data){
 struct conversation*c=data;if(n<1||n>PAM_MAX_NUM_MSG||!msg||!resp)return PAM_CONV_ERR;
 struct pam_response *r=calloc((size_t)n,sizeof *r);if(!r)return PAM_BUF_ERR;
 for(int i=0;i<n;i++){
    if(!msg[i])goto reject;
    switch(msg[i]->msg_style){
      case PAM_PROMPT_ECHO_OFF:if(c->used)goto reject;c->used=true;r[i].resp=strdup(c->password);if(!r[i].resp)goto reject;break;
      case PAM_TEXT_INFO:case PAM_ERROR_MSG:break; // do not display or log arbitrary PAM text
      default:goto reject;
    }
 }
 *resp=r;return PAM_SUCCESS;
 reject:for(int i=0;i<n;i++)if(r[i].resp){explicit_bzero(r[i].resp,strlen(r[i].resp));free(r[i].resp);}free(r);return PAM_CONV_ERR;
}
static bool authenticate(const char*user,struct lock_secret*s){
 if(!s->len)return false;
 struct conversation data={s->bytes,false};struct pam_conv conv={ask,&data};pam_handle_t*handle=NULL;
 int rc=pam_start("sangui-lock",user,&conv,&handle);if(rc!=PAM_SUCCESS)return false;
 rc=pam_authenticate(handle,PAM_DISALLOW_NULL_AUTHTOK);if(rc==PAM_SUCCESS&&!data.used)rc=PAM_AUTH_ERR;
 if(rc==PAM_SUCCESS)rc=pam_acct_mgmt(handle,0);
 int end=pam_end(handle,rc);return rc==PAM_SUCCESS&&end==PAM_SUCCESS;
}
static bool read_full(int fd,void*p,size_t n){char*b=p;while(n){ssize_t t=read(fd,b,n);if(t<0&&errno==EINTR)continue;if(t<=0)return false;b+=t;n-=(size_t)t;}return true;}
static bool write_full(int fd,const void*p,size_t n){const char*b=p;while(n){ssize_t t=write(fd,b,n);if(t<0&&errno==EINTR)continue;if(t<=0)return false;b+=t;n-=(size_t)t;}return true;}
static void worker(int in,int out,const char*user){
 struct lock_secret s={0};unsigned char ready=mlock(&s,sizeof s)==0?1:0;
 if(!write_full(out,&ready,1)||!ready)_exit(1);
 while(read_full(in,&s,sizeof s)){
    bool ok=s.len>0&&s.len<sizeof s.bytes&&s.bytes[s.len]==0&&strnlen(s.bytes,sizeof s.bytes)==s.len&&authenticate(user,&s);
    lock_secret_clear(&s);unsigned char result=ok?2:1;if(!write_full(out,&result,1))break;
 }
 lock_secret_clear(&s);munlock(&s,sizeof s);_exit(0);
}
int lock_auth_start(struct lock_auth*a){
 *a=(struct lock_auth){.tx=-1,.rx=-1,.pid=-1};
 if(!getuid()||getuid()!=geteuid()||getgid()!=getegid())return -1;
if(!service_exists())return -1;
 struct passwd pw,*result;char buf[16384];if(getpwuid_r(getuid(),&pw,buf,sizeof buf,&result)||!result||!pw.pw_name)return -1;
 if(prctl(PR_SET_DUMPABLE,0L,0L,0L,0L)<0)return -1;
 struct rlimit rl={0,0};if(setrlimit(RLIMIT_CORE,&rl)<0)return -1;
 if(signal(SIGPIPE,SIG_IGN)==SIG_ERR)return -1;
 int req[2],res[2];if(pipe2(req,O_CLOEXEC)<0)return -1;if(pipe2(res,O_CLOEXEC)<0){close(req[0]);close(req[1]);return -1;}
 pid_t parent=getpid();a->pid=fork();if(!a->pid){if(prctl(PR_SET_PDEATHSIG,(unsigned long)SIGKILL,0L,0L,0L)||getppid()!=parent)_exit(1);close(req[1]);close(res[0]);int null=open("/dev/null",O_RDWR|O_CLOEXEC);if(null<0)_exit(1);for(int i=0;i<3;i++)if(dup2(null,i)<0)_exit(1);if(null>2)close(null);worker(req[0],res[1],pw.pw_name);}
 close(req[0]);close(res[1]);a->tx=req[1];a->rx=res[0];
 unsigned char ready=0;if(a->pid<0||!read_full(a->rx,&ready,1)||ready!=1){lock_auth_close(a);return -1;}
 int flags=fcntl(a->rx,F_GETFL);if(flags<0||fcntl(a->rx,F_SETFL,flags|O_NONBLOCK)<0){lock_auth_close(a);return -1;}return 0;
}
int lock_auth_send(struct lock_auth*a,struct lock_secret*s){bool ok=!a->pending&&a->tx>=0&&s->len&&write_full(a->tx,s,sizeof *s);lock_secret_clear(s);if(ok)a->pending=true;return ok?0:-1;}
int lock_auth_result(struct lock_auth*a){
 if(a->rx<0)return -1;
 unsigned char code=0;ssize_t n=read(a->rx,&code,1);if(n<0&&(errno==EAGAIN||errno==EINTR))return 0;
 if(n!=1||!a->pending||(code!=1&&code!=2)){a->pending=false;return -1;}a->pending=false;return code;
}
void lock_auth_close(struct lock_auth*a){if(a->tx>=0)close(a->tx);if(a->rx>=0)close(a->rx);if(a->pid>0){kill(a->pid,SIGKILL);while(waitpid(a->pid,NULL,0)<0&&errno==EINTR){}}*a=(struct lock_auth){.tx=-1,.rx=-1,.pid=-1};}
