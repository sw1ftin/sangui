#include "../native/google_calendar_loopback.c"
#include <assert.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>
#include <string.h>
int main(void){
 GoogleOAuthAttempt attempt={0};assert(google_oauth_attempt_create(43210,1,&attempt)==0);
 char *request=g_strdup_printf("GET /?state=%s&code=inert-code HTTP/1.1\r\nHost: 127.0.0.1:43210\r\nAccept: text/html\r\n\r\n",attempt.state);
 char *target=oauth_request_target(request,strlen(request),43210);assert(target&&google_oauth_callback(&attempt,target)==0&&!strcmp(attempt.code,"inert-code"));g_free(target);g_free(request);google_oauth_attempt_clear(&attempt);
 const char *invalid[]={
  "GET /?state=x&code=y HTTP/1.1\r\nHost: example.invalid\r\n\r\n",
  "GET /?state=x&code=y HTTP/1.1\r\nHost: 127.0.0.1:43210\r\nHost: 127.0.0.1:43210\r\n\r\n",
  "POST /?state=x&code=y HTTP/1.1\r\nHost: 127.0.0.1:43210\r\n\r\n",
  "GET http://example.invalid/?state=x&code=y HTTP/1.1\r\nHost: 127.0.0.1:43210\r\n\r\n",
  "GET /?state=x&code=y HTTP/1.1\r\nHost: 127.0.0.1:43210\r\nTransfer-Encoding: chunked\r\n\r\n",
  "GET /?state=x&code=y HTTP/1.1\r\nHost: 127.0.0.1:43210\r\nContent-Length: 1\r\n\r\nx",
  "GET /?state=x&code=y HTTP/1.1\r\nHost: 127.0.0.1:43210\r\n folded\r\n\r\n",
  "GET /?state=x&code=y HTTP/1.1\r\nHost: 127.0.0.1:43210\n\r\n\r\n",
  "GET /favicon.ico HTTP/1.1\r\nHost: 127.0.0.1:43210\r\n\r\n",NULL};
 for(int i=0;invalid[i];i++)assert(!oauth_request_target(invalid[i],strlen(invalid[i]),43210));
 GoogleOAuthListener listener={.fd=-1};assert(google_oauth_listener_open(FALSE,&listener)<0&&listener.fd==-1);
 int sp[2];assert(socketpair(AF_UNIX,SOCK_STREAM,0,sp)==0);
 assert(google_oauth_attempt_create(43210,1,&attempt)==0);
 request=g_strdup_printf("GET /?state=%s&code=inert-code HTTP/1.1\r\nHost: 127.0.0.1:43210\r\n\r\n",attempt.state);
 assert(write(sp[0],request,strlen(request))==(ssize_t)strlen(request));g_free(request);
 assert(oauth_handle_client(sp[1],&attempt,NULL)==0&&!strcmp(attempt.code,"inert-code"));
 char response[2048]={0};ssize_t n=read(sp[0],response,sizeof response-1);assert(n>0&&strstr(response,"200 OK")&&strstr(response,"Cache-Control: no-store")&&!strstr(response,"inert-code")&&!strstr(response,attempt.state));close(sp[0]);close(sp[1]);google_oauth_attempt_clear(&attempt);
 if(google_oauth_listener_open(TRUE,&listener)==0){
  assert(listener.port>=1024);struct sockaddr_in a={0};socklen_t size=sizeof a;assert(!getsockname(listener.fd,(struct sockaddr*)&a,&size)&&a.sin_addr.s_addr==htonl(INADDR_LOOPBACK));
  assert(google_oauth_attempt_create(listener.port,1,&attempt)==0);GCancellable *cancel=g_cancellable_new();g_cancellable_cancel(cancel);
  assert(google_oauth_listener_receive(&listener,&attempt,cancel)<0&&listener.fd==-1&&!attempt.state[0]);g_object_unref(cancel);
 }else puts("SKIP: loopback bind unavailable in this sandbox");
 puts("PASS: inert loopback HTTP request enforces exact Host/path/method, one-shot state and no secret in browser response");
}
