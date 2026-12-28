#define _GNU_SOURCE
#include "google_calendar_loopback.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <poll.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>

#define OAUTH_HTTP_LIMIT 8192u
#define OAUTH_CONNECTION_US 2000000
#define OAUTH_ATTEMPT_US 180000000
#define OAUTH_INVALID_MAX 16
static void loopback_wipe(void *p,size_t n){volatile uint8_t *q=p;while(n--)*q++=0;}
static void wipe_free(char *p){if(p){loopback_wipe(p,strlen(p));g_free(p);}}
static gboolean loopback_cancelled(GCancellable *cancel){return cancel&&g_cancellable_is_cancelled(cancel);}
static char *oauth_request_target(const char *request,size_t length,uint16_t port){
 if(!request||length<30||length>OAUTH_HTTP_LIMIT||memchr(request,0,length)||port<1024)return NULL;
 char *copy=g_strndup(request,length),*target=NULL;char *line_end=strstr(copy,"\r\n");
 if(!line_end||!g_str_has_prefix(copy,"GET /?"))goto done;
 *line_end=0;char *space=strchr(copy+4,' ');if(!space||(strcmp(space," HTTP/1.1")&&strcmp(space," HTTP/1.0")))goto done;
 *space=0;for(char *p=copy+4;*p;p++)if((unsigned char)*p<=32||(unsigned char)*p>=127)goto done;
 char expected[32];g_snprintf(expected,sizeof expected,"127.0.0.1:%u",port);
 gboolean have_host=FALSE,have_length=FALSE;char *line=line_end+2;
 for(;;){
  char *end=strstr(line,"\r\n");if(!end)goto done;*end=0;
  if(!*line){if(end+2!=copy+length||!have_host)goto done;target=g_strdup(copy+4);break;}
  char *colon=strchr(line,':');if(!colon||colon==line)goto done;
  for(char *p=line;p<colon;p++)if(!g_ascii_isalnum(*p)&&!strchr("!#$%&'*+-.^_`|~",*p))goto done;
  *colon=0;
  for(char *p=colon+1;*p;p++)if(((unsigned char)*p<32&&*p!='\t')||(unsigned char)*p==127)goto done;
  char *value=g_strstrip(colon+1);
  if(!g_ascii_strcasecmp(line,"Host")){if(have_host||strcmp(value,expected))goto done;have_host=TRUE;}
  else if(!g_ascii_strcasecmp(line,"Transfer-Encoding"))goto done;
  else if(!g_ascii_strcasecmp(line,"Content-Length")){if(have_length||strcmp(value,"0"))goto done;have_length=TRUE;}
  line=end+2;
 }
 done:loopback_wipe(copy,length);g_free(copy);return target;
}
static int wait_fd(int fd,short events,gint64 deadline,GCancellable *cancel){
 while(!loopback_cancelled(cancel)){
  gint64 left=deadline-g_get_monotonic_time();if(left<=0)return 0;
  struct pollfd p={.fd=fd,.events=events};int ms=(int)MIN(100,(left+999)/1000);int n=poll(&p,1,ms);
  if(n<0&&errno==EINTR)continue;if(n<0)return -1;
  if(n&&p.revents&events)return 1;if(n&&p.revents&(POLLERR|POLLHUP|POLLNVAL))return -1;
 }
 return -1;
}
static void browser_response(int fd,int result,GCancellable *cancel){
 static const char *ok="<!doctype html><meta charset=utf-8><title>Sangui Calendar</title><p>Authorization received. Return to Sangui to finish connecting.</p>";
 static const char *denied="<!doctype html><meta charset=utf-8><title>Sangui Calendar</title><p>Authorization was not completed. You can close this tab.</p>";
 static const char *invalid="<!doctype html><meta charset=utf-8><title>Sangui Calendar</title><p>This callback is not valid. Return to Sangui.</p>";
 const char *body=result==0?ok:result==1?denied:invalid;
 char response[1024];int length=g_snprintf(response,sizeof response,"HTTP/1.1 %s\r\nContent-Type: text/html; charset=utf-8\r\nContent-Length: %zu\r\nCache-Control: no-store\r\nReferrer-Policy: no-referrer\r\nContent-Security-Policy: default-src 'none'; frame-ancestors 'none'\r\nX-Content-Type-Options: nosniff\r\nConnection: close\r\n\r\n%s",result<0?"400 Bad Request":"200 OK",strlen(body),body);
 if(length<=0||length>=(int)sizeof response)return;gint64 deadline=g_get_monotonic_time()+OAUTH_CONNECTION_US;
 size_t sent=0;while(sent<(size_t)length&&wait_fd(fd,POLLOUT,deadline,cancel)>0){
  ssize_t n=send(fd,response+sent,(size_t)length-sent,MSG_DONTWAIT|MSG_NOSIGNAL);
  if(n<0&&(errno==EINTR||errno==EAGAIN||errno==EWOULDBLOCK))continue;
  if(n<=0)break;sent+=(size_t)n;
 }
}
static int oauth_handle_client(int fd,GoogleOAuthAttempt *attempt,GCancellable *cancel){
 char request[OAUTH_HTTP_LIMIT+1];size_t length=0;int result=-1;request[0]=0;
 gint64 deadline=g_get_monotonic_time()+OAUTH_CONNECTION_US;
 while(length<OAUTH_HTTP_LIMIT&&wait_fd(fd,POLLIN,deadline,cancel)>0){
  ssize_t n=recv(fd,request+length,OAUTH_HTTP_LIMIT-length,MSG_DONTWAIT);
  if(n<0&&(errno==EINTR||errno==EAGAIN||errno==EWOULDBLOCK))continue;if(n<=0)break;
  length+=(size_t)n;request[length]=0;
  if(memchr(request,0,length))break;
  if(strstr(request,"\r\n\r\n")){char *target=oauth_request_target(request,length,attempt->port);if(target){result=google_oauth_callback(attempt,target);wipe_free(target);}break;}
 }
 loopback_wipe(request,sizeof request);if(!loopback_cancelled(cancel))browser_response(fd,result,cancel);return result;
}
int google_oauth_listener_open(gboolean explicit_action,GoogleOAuthListener *listener){
 if(!explicit_action||!listener||listener->fd>=0)return -1;
 int fd=socket(AF_INET,SOCK_STREAM|SOCK_CLOEXEC|SOCK_NONBLOCK,0);if(fd<0)return -1;
 struct sockaddr_in addr={.sin_family=AF_INET,.sin_port=0,.sin_addr={.s_addr=htonl(INADDR_LOOPBACK)}};
 socklen_t len=sizeof addr;
 if(bind(fd,(struct sockaddr*)&addr,sizeof addr)||listen(fd,4)||getsockname(fd,(struct sockaddr*)&addr,&len)||len!=sizeof addr||ntohs(addr.sin_port)<1024||addr.sin_addr.s_addr!=htonl(INADDR_LOOPBACK)){close(fd);return -1;}
 listener->fd=fd;listener->port=ntohs(addr.sin_port);return 0;
}
void google_oauth_listener_close(GoogleOAuthListener *listener){
 if(!listener)return;if(listener->fd>=0)close(listener->fd);listener->fd=-1;listener->port=0;
}
int google_oauth_listener_receive(GoogleOAuthListener *listener,GoogleOAuthAttempt *attempt,GCancellable *cancel){
 if(!listener||listener->fd<0||!attempt||attempt->port!=listener->port||attempt->consumed)return -1;
 gint64 deadline=g_get_monotonic_time()+OAUTH_ATTEMPT_US;unsigned invalid=0;int result=-1;
 while(invalid<OAUTH_INVALID_MAX&&wait_fd(listener->fd,POLLIN,deadline,cancel)>0){
  struct sockaddr_in peer={0};socklen_t n=sizeof peer;int fd=accept4(listener->fd,(struct sockaddr*)&peer,&n,SOCK_CLOEXEC|SOCK_NONBLOCK);
  if(fd<0&&(errno==EINTR||errno==EAGAIN||errno==EWOULDBLOCK))continue;if(fd<0)break;
  if(n==sizeof peer&&peer.sin_family==AF_INET&&peer.sin_addr.s_addr==htonl(INADDR_LOOPBACK))result=oauth_handle_client(fd,attempt,cancel);
  close(fd);if(result>=0)break;invalid++;
 }
 if(loopback_cancelled(cancel)){google_oauth_attempt_clear(attempt);result=-1;}
 google_oauth_listener_close(listener);return result;
}
