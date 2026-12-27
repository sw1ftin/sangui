#define _GNU_SOURCE
#include "control.h"
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
static int sock=-1,lockfd=-1;
static char path[108];
static int address(struct sockaddr_un*a){
    const char*runtime=getenv("XDG_RUNTIME_DIR"),*display=getenv("WAYLAND_DISPLAY");
    if(!runtime||!*runtime||!display||!*display)return -1;
    struct stat st;if(lstat(runtime,&st)<0||!S_ISDIR(st.st_mode)||st.st_uid!=getuid()||(st.st_mode&0077))return -1;
    /* Stable hash handles display paths without creating arbitrary filenames. */
    uint64_t hash=1469598103934665603ULL;
    for(const unsigned char*p=(const unsigned char*)display;*p;p++)hash=(hash^*p)*1099511628211ULL;
    int n=snprintf(a->sun_path,sizeof a->sun_path,"%s/sangui-%016llx.sock",runtime,(unsigned long long)hash);
    a->sun_family=AF_UNIX;return n>0&&n<(int)sizeof a->sun_path?0:-1;
}
static int decode(const char*c){
    if(!strcmp(c,"clipboard"))return CTL_CLIPBOARD;
    if(!strcmp(c,"toggle"))return CTL_START;
    if(!strcmp(c,"runner"))return CTL_RUNNER;
    if(!strcmp(c,"settings"))return CTL_SETTINGS;
    if(!strcmp(c,"reload"))return CTL_RELOAD;
    if(!strcmp(c,"stop"))return CTL_STOP;
    if(!strcmp(c,"tray"))return CTL_TRAY;
    if(!strcmp(c,"layout-refresh"))return CTL_LAYOUT;
    if(!strcmp(c,"capture-region"))return CTL_CAPTURE_REGION;
    if(!strcmp(c,"capture-screen"))return CTL_CAPTURE_SCREEN;
    if(!strcmp(c,"capture-region-save"))return CTL_CAPTURE_REGION_SAVE;
    if(!strcmp(c,"capture-region-copy"))return CTL_CAPTURE_REGION_COPY;
    if(!strcmp(c,"capture-screen-save"))return CTL_CAPTURE_SCREEN_SAVE;
    if(!strcmp(c,"capture-screen-copy"))return CTL_CAPTURE_SCREEN_COPY;
    return CTL_NONE;
}
int ctl_open(void){
    struct sockaddr_un a={0};if(address(&a)<0)return -1;
    char lock[128];snprintf(lock,sizeof lock,"%s.lock",a.sun_path);
    lockfd=open(lock,O_CREAT|O_CLOEXEC|O_NOFOLLOW|O_RDWR,0600);
    if(lockfd<0)return -1;
    if(flock(lockfd,LOCK_EX|LOCK_NB)<0){close(lockfd);lockfd=-1;return -1;}
    sock=socket(AF_UNIX,SOCK_DGRAM|SOCK_CLOEXEC|SOCK_NONBLOCK,0);
    if(sock<0){ctl_close();return -1;}
    struct stat st;
    if(lstat(a.sun_path,&st)==0){
        if(!S_ISSOCK(st.st_mode)||st.st_uid!=getuid()){ctl_close();return -1;}
        if(unlink(a.sun_path)<0){ctl_close();return -1;}
    }
    mode_t old=umask(0077);int ok=bind(sock,(struct sockaddr*)&a,sizeof a);umask(old);
    if(ok<0){ctl_close();return -1;}strcpy(path,a.sun_path);return 0;
}
int ctl_fd(void){return sock;}
int ctl_next(void){
    if(sock<0)return 0;char buf[32];ssize_t n=recv(sock,buf,sizeof buf-1,MSG_DONTWAIT|MSG_TRUNC);
    if(n<=0||n>=(ssize_t)sizeof buf)return 0;buf[n]=0;
    if(memchr(buf,0,(size_t)n))return 0;return decode(buf);
}
int ctl_send(const char*c){
    struct sockaddr_un a={0};if(!decode(c)||address(&a)<0)return -1;
    int fd=socket(AF_UNIX,SOCK_DGRAM|SOCK_CLOEXEC,0);if(fd<0)return -1;
    ssize_t n=sendto(fd,c,strlen(c),MSG_NOSIGNAL,(struct sockaddr*)&a,sizeof a);close(fd);
    return n==(ssize_t)strlen(c)?0:-1;
}
void ctl_close(void){
    if(sock>=0)close(sock);sock=-1;
    if(path[0]){unlink(path);path[0]=0;}
    if(lockfd>=0)close(lockfd);lockfd=-1;
}
