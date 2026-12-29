#include "../native/host.c"
#include <assert.h>
#include <glib/gstdio.h>
static void sync_round(struct host*s){assert(wl_display_roundtrip(s->display)>=0);}
static void counts(struct night_gamma*n,int a,int b,int c,int d){int32_t v[4];night_gamma_counts(n,v,4);assert(v[0]==a&&v[1]==b&&v[2]==c&&v[3]==d);}
int main(void){
 cfg_load();assert(cfg_night_value(0)==0);
 uint64_t handle=sangui_shm_panel_probe();assert(handle);struct host*s=host(handle);assert(s->night);
 assert(night_sync(s,NULL,NULL,-1)==-1);sync_round(s);counts(s->night,2,0,0,0);
 assert(!cfg_set_night_value(0,1));assert(night_sync(s,NULL,NULL,-1)==-1);counts(s->night,2,2,0,0);
 sync_round(s);sync_round(s);counts(s->night,2,0,1,1);
 assert(!cfg_set_night_value(1,3500));night_sync(s,NULL,NULL,-1);sync_round(s);counts(s->night,2,0,1,1);
 assert(!cfg_set_night_value(1,6500));night_sync(s,NULL,NULL,-1);sync_round(s);counts(s->night,2,0,0,0);
 assert(!cfg_set_night_value(1,4200));night_sync(s,NULL,NULL,-1);sync_round(s);sync_round(s);counts(s->night,2,0,1,1);
 assert(!cfg_set_night_value(0,0));night_sync(s,NULL,NULL,-1);sync_round(s);counts(s->night,2,0,0,0);
 assert(!cfg_set_night_value(0,2));assert(!cfg_set_night_value(2,0));assert(!cfg_set_night_value(3,0));assert(night_sync(s,NULL,NULL,-1)==-1);sync_round(s);counts(s->night,2,0,0,0);
 time_t now=time(NULL);struct tm t;assert(localtime_r(&now,&t));int minute=t.tm_hour*60+t.tm_min;assert(!cfg_set_night_value(2,(minute+60)%1440));assert(!cfg_set_night_value(3,(minute+120)%1440));assert(night_sync(s,NULL,NULL,-1)>0&&night_sync(s,NULL,NULL,-1)<=60000);
 assert(!cfg_set_night_value(0,0));night_sync(s,NULL,NULL,-1);sync_round(s);
 destroy(s);cfg_close();puts("PASS: actual panel-probe night light config/sync lifecycle (private server)");
}
