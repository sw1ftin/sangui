#include "weather_fetch.h"
#include <assert.h>
#include <glib.h>
#include <glib/gstdio.h>
#include <string.h>
#include <sys/stat.h>
static const char forecast[]="https://api.open-meteo.com/v1/forecast?latitude=60.16&longitude=24.9";
static const char search[]="https://geocoding-api.open-meteo.com/v1/search?name=M%C3%BCnchen";
static int start(uint64_t id,const char*url,const char*exe){return sangui_shm_weather_fetch_fixture(id,(const uint8_t*)url,strlen(url),exe);}
static void finish(void){gint64 deadline=g_get_monotonic_time()+4000000;while(sangui_shm_weather_fetch_busy()&&g_get_monotonic_time()<deadline){while(g_main_context_iteration(NULL,FALSE)) {}g_usleep(1000);}assert(!sangui_shm_weather_fetch_busy());}
static char* executable(const char*path,const char*name,const char*body){char*f=g_build_filename(path,name,NULL);assert(g_file_set_contents(f,body,-1,NULL)&&g_chmod(f,0700)==0);return f;}
int main(void){
 char*root=g_dir_make_tmp("sangui-weather-XXXXXX",NULL);assert(root);
 char*good=executable(root,"good","#!/bin/sh\n[ \"$1\" = '-q' ] || exit 3\nfor a in \"$@\"; do case \"$a\" in *open-meteo.com/v1/*) url=\"$a\";; --location|-L) exit 2;; esac; done\n[ -n \"$url\" ] || exit 4\nprintf '{\"synthetic\":true}'\n");
 char*oversize=executable(root,"oversize","#!/bin/sh\nhead -c 33000 /dev/zero | tr '\\000' 'x'\n");
 char*slow=executable(root,"slow","#!/bin/sh\nexec sleep 10\n");
 char*error=executable(root,"error","#!/bin/sh\nexit 7\n");
 assert(start(1,"https://example.com/v1/forecast?x=1",good)!=0);
 assert(start(1,"https://api.open-meteo.com.evil/v1/forecast?x=1",good)!=0);
 assert(start(1,"https://api.open-meteo.com/v1/forecast?bad=\n",good)!=0);
 assert(start(1,"https://api.open-meteo.com/v1/forecast?bad=#fragment",good)!=0);
 assert(!sangui_shm_weather_fetch_busy()&&!sangui_shm_weather_fetch_token());
 uint64_t revision=sangui_shm_weather_fetch_revision();assert(start(11,forecast,good)==0);
 assert(sangui_shm_weather_fetch_busy()&&start(12,search,good)!=0);
 finish();assert(sangui_shm_weather_fetch_revision()!=revision&&sangui_shm_weather_fetch_token()==11);
 uint8_t out[64];assert(sangui_shm_weather_fetch_read(12,out,sizeof out)<0&&sangui_shm_weather_fetch_token()==11);
 assert(sangui_shm_weather_fetch_read(11,out,2)<0&&sangui_shm_weather_fetch_token()==11);
 int n=sangui_shm_weather_fetch_read(11,out,sizeof out);assert(n==18&&!memcmp(out,"{\"synthetic\":true}",18)&&!sangui_shm_weather_fetch_token());
 assert(start(13,search,oversize)==0);finish();assert(sangui_shm_weather_fetch_token()==13&&sangui_shm_weather_fetch_read(13,out,sizeof out)<0&&!sangui_shm_weather_fetch_token());
 assert(start(14,forecast,error)==0);finish();assert(sangui_shm_weather_fetch_token()==14&&sangui_shm_weather_fetch_read(14,out,sizeof out)<0);
 assert(start(15,forecast,slow)==0);g_usleep(50000);sangui_shm_weather_fetch_cancel();finish();assert(!sangui_shm_weather_fetch_token());
 assert(start(16,forecast,good)==0);finish();assert(sangui_shm_weather_fetch_token()==16);sangui_shm_weather_fetch_cancel();assert(!sangui_shm_weather_fetch_token());
 g_remove(good);g_remove(oversize);g_remove(slow);g_remove(error);g_rmdir(root);g_free(good);g_free(oversize);g_free(slow);g_free(error);g_free(root);
 g_print("PASS: actual cancellable bounded subprocess, fixed provider URLs, no redirect, no user curl config and exact result token\n");
}
