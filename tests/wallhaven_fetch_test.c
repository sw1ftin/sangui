#include "wallhaven_fetch.h"
#include <assert.h>
#include <gio/gio.h>
#include <stdio.h>
#include <string.h>
int main(int argc,char**argv){
 if(argc>1){assert(!strcmp(argv[1],"-q"));const char*url=argv[argc-1];int kind=wallhaven_url_kind(url);assert(kind);if(kind==1)fputs("{}",stdout);else {const unsigned char b[]={0,1,2,255};fwrite(b,1,sizeof b,stdout);}return 0;}
 assert(wallhaven_url_kind("https://wallhaven.cc/api/v1/search?purity=100&categories=111&sorting=relevance&order=desc&page=1&q=space%20%26%20purity%3D111")==1);
 assert(wallhaven_url_kind("https://wallhaven.cc/api/v1/search?purity=100&categories=111&sorting=relevance&order=desc&page=1&q=space&apikey=secret")==0);
 assert(wallhaven_url_kind("https://wallhaven.cc/api/v1/search?purity=101&categories=111&sorting=relevance&order=desc&page=1&q=space")==0);
 assert(wallhaven_url_kind("https://th.wallhaven.cc/lg/94/94x38z.jpg")==2);
 assert(wallhaven_url_kind("https://th.wallhaven.cc/lg/ab/94x38z.jpg")==0);
 assert(wallhaven_url_kind("https://w.wallhaven.cc/full/94/wallhaven-94x38z.png")==3);
 assert(wallhaven_url_kind("https://w.wallhaven.cc.evil/full/94/wallhaven-94x38z.png")==0);
 assert(wallhaven_url_kind("https://w.wallhaven.cc/full/94/wallhaven-94x38z.png?key=secret")==0);
 assert(wallhaven_url_kind("http://th.wallhaven.cc/lg/94/94x38z.jpg")==0);
 struct wallhaven_fetch*f=wallhaven_fetch_new();size_t len=0;uint8_t*b=NULL;
 const char*search="https://wallhaven.cc/api/v1/search?purity=100&categories=111&sorting=relevance&order=desc&page=1&q=space";
 assert(wallhaven_fetch_fixture(f,1,search,argv[0])==0);
 assert(wallhaven_fetch_fixture(f,2,search,argv[0])==-2);
 while(wallhaven_fetch_busy(f))g_main_context_iteration(NULL,TRUE);
 assert(!wallhaven_fetch_take(f,2,&len));b=wallhaven_fetch_take(f,1,&len);assert(b&&len==2&&!memcmp(b,"{}",2));g_free(b);
 assert(wallhaven_fetch_fixture(f,2,"https://th.wallhaven.cc/lg/94/94x38z.jpg",argv[0])==0);
 while(wallhaven_fetch_busy(f))g_main_context_iteration(NULL,TRUE);
 b=wallhaven_fetch_take(f,2,&len);assert(b&&len==4&&b[0]==0&&b[3]==255);g_free(b);
 assert(wallhaven_fetch_fixture(f,3,search,argv[0])==0);wallhaven_fetch_cancel(f);
 while(wallhaven_fetch_busy(f))g_main_context_iteration(NULL,TRUE);
 assert(!wallhaven_fetch_take(f,3,&len));
 wallhaven_fetch_free(f);
 return 0;
}
