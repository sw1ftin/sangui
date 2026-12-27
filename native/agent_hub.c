#define _GNU_SOURCE
#include "agent_hub.h"
#include <errno.h>
#include <fcntl.h>
#include <glib.h>
#include <json-c/json.h>
#include <signal.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <sys/syscall.h>
#include <linux/close_range.h>
#include <sys/stat.h>
#include <unistd.h>
#include <poll.h>
#include <stdio.h>

/* The transport does not recognize ACP methods or choose permission outcomes.
 * It only handles argv, a managed subprocess, bounded JSONL and JSON access. */
#define FRAME (256u*1024u)
#define MAX_ARGV 64u
struct acp_pipe { pid_t pid; int rd,wr; char *in,*out; size_t used,queued,sent; json_object *msg; bool eof; };
static struct acp_pipe *ptr(uint64_t h){return (void*)(uintptr_t)h;}
static void closefd(int *fd){if(*fd>=0)close(*fd);*fd=-1;}
static json_object *parse(const char *s,size_t n){
    if(!n||n>FRAME||memchr(s,0,n)||!g_utf8_validate(s,(gssize)n,NULL))return NULL;
    /* Some JSON-C releases reject valid unescaped multibyte strings in strict
       mode. Normalize validated UTF-8 string characters to JSON escapes first. */
    char *ascii=malloc(n*6+1);if(!ascii)return NULL;size_t len=0;bool quoted=false,escaped=false;
    for(size_t i=0;i<n;){unsigned char c=(unsigned char)s[i];if(c<128){ascii[len++]=(char)c;i++;if(escaped)escaped=false;else if(c=='\\')escaped=true;else if(c=='"')quoted=!quoted;continue;}
        if(!quoted||escaped){free(ascii);return NULL;}
        gunichar cp=g_utf8_get_char(s+i);i=(size_t)(g_utf8_next_char(s+i)-s);
        if(cp<=0xffff)len+=(size_t)snprintf(ascii+len,7,"\\u%04x",cp);
        else{cp-=0x10000;len+=(size_t)snprintf(ascii+len,13,"\\u%04x\\u%04x",0xd800+(cp>>10),0xdc00+(cp&1023));}}
    ascii[len]=0;
    struct json_tokener *t=json_tokener_new_ex(32);if(!t){free(ascii);return NULL;}
    json_tokener_set_flags(t,JSON_TOKENER_STRICT);
    json_object *o=json_tokener_parse_ex(t,ascii,(int)len);
    if(json_tokener_get_error(t)!=json_tokener_success||json_tokener_get_parse_end(t)!=len){json_object_put(o);o=NULL;}
    json_tokener_free(t);free(ascii);return o;
}
static void child_stop(struct acp_pipe*p){
    closefd(&p->wr);closefd(&p->rd);
    if(p->pid<=0)return;
    kill(-p->pid,SIGTERM);kill(p->pid,SIGTERM);
    int status;for(int i=0;i<20;i++){pid_t r=waitpid(p->pid,&status,WNOHANG);if(r==p->pid|| (r<0&&errno==ECHILD)){kill(-p->pid,SIGKILL);p->pid=-1;return;}usleep(5000);}
    kill(-p->pid,SIGKILL);kill(p->pid,SIGKILL);while(waitpid(p->pid,&status,0)<0&&errno==EINTR){}p->pid=-1;
}
void sangui_shm_acp_close(uint64_t h){struct acp_pipe*p=ptr(h);if(!p)return;child_stop(p);json_object_put(p->msg);free(p->in);free(p->out);free(p);}
uint64_t sangui_shm_acp_open(const uint8_t *argv_json,uint64_t n,const uint8_t *cwd,uint64_t k){
    if(!k||k>4096||cwd[0]!='/'||memchr(cwd,0,k))return 0;
    json_object*a=parse((const char*)argv_json,n);char *args[MAX_ARGV+1]={0};size_t argc=0;uint64_t result=0;
    char*dir=g_strndup((const char*)cwd,k);char*exe=NULL;int in[2]={-1,-1},out[2]={-1,-1},execerr[2]={-1,-1};
    if(!a||!json_object_is_type(a,json_type_array)||!(argc=json_object_array_length(a))||argc>MAX_ARGV)goto done;
    for(size_t i=0;i<argc;i++){json_object*v=json_object_array_get_idx(a,i);if(!json_object_is_type(v,json_type_string))goto done;const char*s=json_object_get_string(v);size_t l=json_object_get_string_len(v);if(l>4096||strlen(s)!=l||(!i&&!l))goto done;args[i]=(char*)s;}
    if(strchr(args[0],'/')&&args[0][0]!='/')goto done;exe=g_find_program_in_path(args[0]);if(!exe||exe[0]!='/')goto done;
    if(pipe2(in,O_CLOEXEC)||pipe2(out,O_CLOEXEC)||pipe2(execerr,O_CLOEXEC))goto done;
    struct acp_pipe*p=calloc(1,sizeof *p);if(!p)goto done;p->rd=p->wr=-1;p->pid=-1;p->in=malloc(FRAME+1);p->out=malloc(FRAME+1);if(!p->in||!p->out){sangui_shm_acp_close((uintptr_t)p);goto done;}
    int null=open("/dev/null",O_WRONLY|O_CLOEXEC);if(null<0){sangui_shm_acp_close((uintptr_t)p);goto done;}
    long maxfd=sysconf(_SC_OPEN_MAX);if(maxfd<0)maxfd=65536;
    p->pid=fork();if(!p->pid){
        if(setpgid(0,0)||chdir(dir)||dup2(in[0],STDIN_FILENO)<0||dup2(out[1],STDOUT_FILENO)<0||dup2(null,STDERR_FILENO)<0)goto failed;
        close(execerr[0]);
        if(syscall(SYS_close_range,3u,~0u,CLOSE_RANGE_CLOEXEC)<0)for(int fd=3;fd<maxfd;fd++)if(fd!=execerr[1])close(fd);
        signal(SIGPIPE,SIG_DFL);execv(exe,args);
failed: {int e=errno;ssize_t ignored=write(execerr[1],&e,sizeof e);(void)ignored;_exit(127);}}
    close(null);closefd(&execerr[1]);closefd(&in[0]);closefd(&out[1]);
    if(p->pid<0){sangui_shm_acp_close((uintptr_t)p);goto done;}
    (void)setpgid(p->pid,p->pid);struct pollfd ef={execerr[0],POLLIN|POLLHUP,0};
    int ready=poll(&ef,1,1000);int e;if(ready<=0||read(execerr[0],&e,sizeof e)!=0){sangui_shm_acp_close((uintptr_t)p);goto done;}
    p->wr=in[1];in[1]=-1;p->rd=out[0];out[0]=-1;
    if(fcntl(p->wr,F_SETFL,O_NONBLOCK)<0||fcntl(p->rd,F_SETFL,O_NONBLOCK)<0){sangui_shm_acp_close((uintptr_t)p);goto done;}
    signal(SIGPIPE,SIG_IGN);result=(uintptr_t)p;
done: for(int i=0;i<2;i++){closefd(&in[i]);closefd(&out[i]);closefd(&execerr[i]);}g_free(exe);g_free(dir);json_object_put(a);return result;
}
static int flush(struct acp_pipe*p){while(p->sent<p->queued){ssize_t s=write(p->wr,p->out+p->sent,p->queued-p->sent);if(s<0){if(errno==EINTR)continue;if(errno==EAGAIN)return 0;return -1;}if(!s)return -1;p->sent+=(size_t)s;}p->sent=p->queued=0;return 0;}
int32_t sangui_shm_acp_send(uint64_t h,const uint8_t *s,uint64_t n){
    struct acp_pipe*p=ptr(h);if(!p||n<2||n>=FRAME||memchr(s,'\n',n)||memchr(s,'\r',n))return -1;
    json_object*a=parse((const char*)s,n);if(!a||!json_object_is_type(a,json_type_object)){json_object_put(a);return -1;}json_object_put(a);
    if(flush(p)<0)return -1;
    if(p->sent){memmove(p->out,p->out+p->sent,p->queued-p->sent);p->queued-=p->sent;p->sent=0;}
    if(n+1>FRAME-p->queued)return -1;
    memcpy(p->out+p->queued,s,n);p->queued+=n;p->out[p->queued++]='\n';return flush(p);
}
/* 1 frame, 0 not ready, -1 disconnected, -2 malformed/oversize frame. */
int32_t sangui_shm_acp_next(uint64_t h){
    struct acp_pipe*p=ptr(h);if(!p)return -1;json_object_put(p->msg);p->msg=NULL;
    if(!p->eof&&flush(p)<0)return -1;
    for(;;){char*nl=memchr(p->in,'\n',p->used);if(nl){size_t n=nl-p->in;size_t len=n;if(n&&p->in[n-1]=='\r')len--;
            p->msg=parse(p->in,len);memmove(p->in,nl+1,p->used-n-1);p->used-=n+1;
            if(!p->msg||!json_object_is_type(p->msg,json_type_object))return -2;
            json_object*v;if(!json_object_object_get_ex(p->msg,"jsonrpc",&v)||!json_object_is_type(v,json_type_string)||strcmp(json_object_get_string(v),"2.0"))return -2;
            json_object *id=NULL,*method=NULL,*result=NULL,*error=NULL;
            bool hasid=json_object_object_get_ex(p->msg,"id",&id),hasmethod=json_object_object_get_ex(p->msg,"method",&method),hasresult=json_object_object_get_ex(p->msg,"result",&result),haserror=json_object_object_get_ex(p->msg,"error",&error);
            if(hasid&&id&&!json_object_is_type(id,json_type_string)&&!json_object_is_type(id,json_type_int))return -2;
            if(hasmethod){if(!json_object_is_type(method,json_type_string)||!json_object_get_string_len(method)||hasresult||haserror||(hasid&&!id))return -2;}
            else if(!hasid||hasresult==haserror)return -2;
            return 1;}
        if(p->used>=FRAME)return -2;if(p->eof)return p->used?-2:-1;
        ssize_t n=read(p->rd,p->in+p->used,FRAME-p->used);if(n<0){if(errno==EINTR)continue;if(errno==EAGAIN)return 0;return -1;}if(!n)p->eof=true;else p->used+=(size_t)n;
    }
}
/* slash-separated fixed keys, numeric array indices; strings are serialized JSON
 * too (used safely for ids and outbound payloads); missing is distinct from null. */
int32_t sangui_shm_acp_get(uint64_t h,const uint8_t*path,uint64_t n,uint8_t*buf,uint64_t cap){
    struct acp_pipe*p=ptr(h);if(!p||!p->msg||n>256||!cap)return -1;char key[257];memcpy(key,path,n);key[n]=0;
    json_object*v=p->msg;char*save=NULL;
    for(char*part=strtok_r(key,"/",&save);part;part=strtok_r(NULL,"/",&save)){
        if(json_object_is_type(v,json_type_object)){if(!json_object_object_get_ex(v,part,&v))return -1;}
        else if(json_object_is_type(v,json_type_array)){char*end;unsigned long i=strtoul(part,&end,10);if(!*part||*end||i>=json_object_array_length(v))return -1;v=json_object_array_get_idx(v,i);}else return -1;
    }
    const char*s=json_object_to_json_string_ext(v,JSON_C_TO_STRING_PLAIN|JSON_C_TO_STRING_NOSLASHESCAPE);size_t len=strlen(s);if(len>=cap)return -2;memcpy(buf,s,len);return (int32_t)len;
}

/* Single opt-in resume bookmark. Only preset index and opaque session id,
 * never prompt, tool payload, executable arguments, cwd or credentials. */
static int bookmark_dir(bool create){
    const char*root=g_get_user_state_dir();if(!root||root[0]!='/')return -1;
    if(create&&g_mkdir_with_parents(root,0700)<0)return -1;
    int d=open(root,O_DIRECTORY|O_CLOEXEC|O_NOFOLLOW);if(d<0)return -1;
    if(create&&mkdirat(d,"sangui",0700)<0&&errno!=EEXIST){close(d);return -1;}
    int f=openat(d,"sangui",O_DIRECTORY|O_CLOEXEC|O_NOFOLLOW);close(d);if(f<0)return -1;
    struct stat s;if(fstat(f,&s)||s.st_uid!=getuid()||(s.st_mode&0077)){close(f);return -1;}return f;
}
int32_t sangui_shm_acp_bookmark_save(int32_t preset,const uint8_t*sid,uint64_t n){
    if(preset<0||preset>=7||!n||n>1024||memchr(sid,0,n)||!g_utf8_validate((const char*)sid,n,NULL))return -1;
    int dir=bookmark_dir(true);if(dir<0)return -1;
    int fd=openat(dir,"agent-bookmark.tmp",O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0600);if(fd<0){close(dir);return -1;}
    json_object*j=json_object_new_object();json_object_object_add(j,"preset",json_object_new_int(preset));json_object_object_add(j,"session",json_object_new_string_len((const char*)sid,n));
    const char*text=json_object_to_json_string_ext(j,JSON_C_TO_STRING_PLAIN);size_t len=strlen(text);ssize_t w=write(fd,text,len);int ok=w==(ssize_t)len&&fsync(fd)==0;close(fd);json_object_put(j);
    if(ok)ok=renameat(dir,"agent-bookmark.tmp",dir,"agent-bookmark.json")==0;if(!ok)unlinkat(dir,"agent-bookmark.tmp",0);close(dir);return ok?0:-1;
}
int32_t sangui_shm_acp_bookmark_load(int32_t preset,uint8_t*out,uint64_t cap){
    int dir=bookmark_dir(false);if(dir<0)return -1;int fd=openat(dir,"agent-bookmark.json",O_RDONLY|O_NONBLOCK|O_NOFOLLOW|O_CLOEXEC);close(dir);if(fd<0)return -1;
    struct stat st;char data[8192];ssize_t len=-1;if(!fstat(fd,&st)&&S_ISREG(st.st_mode)&&st.st_uid==getuid()&&!(st.st_mode&0077)&&st.st_size>0&&st.st_size<(off_t)sizeof data)len=read(fd,data,sizeof data);close(fd);if(len<=0)return -1;
    json_object*j=parse(data,len),*a,*b;int ret=-1;if(j&&json_object_object_get_ex(j,"preset",&a)&&json_object_is_type(a,json_type_int)&&json_object_get_int(a)==preset&&json_object_object_get_ex(j,"session",&b)&&json_object_is_type(b,json_type_string)){
        int n=json_object_get_string_len(b);const char*s=json_object_get_string(b);if(n>0&&n<=1024&&(uint64_t)n<cap&&strlen(s)==(size_t)n){memcpy(out,s,n);ret=n;}}
    json_object_put(j);return ret;
}
int32_t sangui_shm_acp_bookmark_clear(void){int dir=bookmark_dir(false);if(dir<0)return -1;int r=unlinkat(dir,"agent-bookmark.json",0);int e=errno;close(dir);return r==0||e==ENOENT?0:-1;}
int32_t sangui_shm_acp_wait(uint64_t h,int32_t timeout){struct acp_pipe*p=ptr(h);if(!p)return -1;struct pollfd f[2]={{p->rd,POLLIN,0},{p->wr,p->queued>p->sent?POLLOUT:0,0}};return poll(f,2,timeout);}
