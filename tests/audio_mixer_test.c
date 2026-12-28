#include "../native/audio_mixer.h"
#include <assert.h>
#include <glib.h>
#include <stdio.h>
#include <string.h>
static void ready_status(int expected){
 gint64 end=g_get_monotonic_time()+8000000;
 while(sangui_shm_mixer_status()==1&&g_get_monotonic_time()<end){while(g_main_context_iteration(NULL,FALSE)){}g_usleep(1000);}
 assert(sangui_shm_mixer_status()==expected);
}
static void ready(void){ready_status(2);}
int main(void){
 int32_t row[4];uint8_t label[128];
 assert(sangui_shm_mixer_status()==0&&sangui_shm_mixer_count(0)==0);
 assert(sangui_shm_mixer_action(0,0,0,37,0)<0);
 sangui_shm_mixer_enable(1);ready();
 assert(sangui_shm_mixer_count(0)==2&&sangui_shm_mixer_count(1)==2&&sangui_shm_mixer_count(2)==2);
 assert(sangui_shm_mixer_row(0,0,row,4)==1&&row[0]==42&&row[1]==58&&row[2]==0);
 assert(sangui_shm_mixer_row(1,0,row,4)==1&&row[0]==9&&row[3]==1);
 int n=sangui_shm_mixer_label(0,0,label,sizeof label);assert(n==7&&!memcmp(label,"Browser",7));
 n=sangui_shm_mixer_icon(0,0,label,sizeof label);assert(n==8&&!memcmp(label,"chromium",8));
 assert(sangui_shm_mixer_icon(0,1,label,sizeof label)==0);
 assert(sangui_shm_mixer_icon(1,0,label,sizeof label)==0);
 assert(sangui_shm_mixer_icon(0,0,label,3)<0);
 const char*delay=g_getenv("MIXER_DELAY"),*captured=g_getenv("MIXER_CAPTURED"),*state=g_getenv("MIXER_STATE");
 assert(delay&&captured&&state&&g_file_set_contents(delay,"1",1,NULL));
 sangui_shm_mixer_refresh();gint64 deadline=g_get_monotonic_time()+3000000;
 while(!g_file_test(captured,G_FILE_TEST_EXISTS)&&g_get_monotonic_time()<deadline){while(g_main_context_iteration(NULL,FALSE)){}g_usleep(1000);}
 assert(g_file_test(captured,G_FILE_TEST_EXISTS)&&sangui_shm_mixer_status()==1);
 assert(g_file_set_contents(state,"{\"volume\":61,\"mute\":false,\"sink\":\"speaker\",\"source\":\"mic\"}",-1,NULL));
 sangui_shm_mixer_refresh();ready();assert(sangui_shm_mixer_row(0,0,row,4)==1&&row[1]==61);
 uint32_t rev=sangui_shm_mixer_revision();
 assert(sangui_shm_mixer_action(0,0,0,101,rev)<0);
 assert(sangui_shm_mixer_action(0,0,0,37,rev-1)<0);
 assert(sangui_shm_mixer_action(0,0,0,37,rev)==0);ready();
 assert(sangui_shm_mixer_row(0,0,row,4)==1&&row[1]==37);
 assert(sangui_shm_mixer_action(0,0,1,1,sangui_shm_mixer_revision())==0);ready();
 assert(sangui_shm_mixer_row(0,0,row,4)==1&&row[2]==1);
 assert(sangui_shm_mixer_action(1,1,2,1,sangui_shm_mixer_revision())==0);ready();
 assert(sangui_shm_mixer_row(1,1,row,4)==1&&row[3]==1);
 assert(sangui_shm_mixer_action(2,1,2,1,sangui_shm_mixer_revision())==0);ready();
 assert(sangui_shm_mixer_row(2,1,row,4)==1&&row[3]==1);
 const char*stale=g_getenv("MIXER_STALE");assert(stale&&g_file_set_contents(stale,"1",1,NULL));
 assert(sangui_shm_mixer_action(0,0,0,25,sangui_shm_mixer_revision())==0);ready_status(3);
 assert(sangui_shm_mixer_row(0,0,row,4)==1&&row[1]==37);
 sangui_shm_mixer_enable(0);
 assert(sangui_shm_mixer_status()==0&&sangui_shm_mixer_count(0)==0);
 assert(sangui_shm_mixer_action(1,0,2,1,sangui_shm_mixer_revision())<0);
 puts("Audio mixer: observed streams/devices; explicit volume/mute/default and stale snapshot rejected");
}
