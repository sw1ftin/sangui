#include "idle_engine.h"
#include <assert.h>
#include <stdio.h>
struct recorder { int n,actions[16],fail; };
static int record(void *data,int action){
 struct recorder *r=data;assert(r->n<16);r->actions[r->n++]=action;
 return r->fail==action?-1:0;
}
static void due(struct idle_engine *s){for(int i=0;i<3;i++)idle_engine_idled(s,i);}
int main(void){
 struct idle_engine s={0};struct recorder r={0};
 struct idle_gate gate={true,true,true,false,false};
 due(&s);idle_engine_tick(&s,gate,100,record,&r);
 assert(r.n==1&&r.actions[0]==IDLE_LOCK);
 idle_engine_tick(&s,gate,200,record,&r);assert(r.n==1);
 gate.confirmed=true;idle_engine_tick(&s,gate,300,record,&r);
 assert(r.n==2&&r.actions[1]==IDLE_DISPLAY_OFF&&s.screen_off);
 idle_engine_tick(&s,gate,400,record,&r);assert(r.n==3&&r.actions[2]==IDLE_SUSPEND);
 idle_engine_tick(&s,gate,500,record,&r);assert(r.n==3);
 idle_engine_resumed(&s,500,record,&r);assert(r.n==4&&r.actions[3]==IDLE_DISPLAY_ON&&!s.screen_off);
 idle_engine_resumed(&s,550,record,&r);assert(r.n==4);
 gate.confirmed=false;gate.blocked=true;due(&s);idle_engine_tick(&s,gate,600,record,&r);
 assert(r.n==4&&!idle_engine_pending(&s));
 idle_engine_resumed(&s,650,record,&r);gate.blocked=false;gate.ready=false;due(&s);
 idle_engine_tick(&s,gate,700,record,&r);assert(r.n==4);
 idle_engine_resumed(&s,750,record,&r);gate.ready=true;gate.enabled=false;due(&s);
 idle_engine_tick(&s,gate,800,record,&r);assert(r.n==4);
 idle_engine_resumed(&s,850,record,&r);gate.enabled=true;due(&s);r.fail=IDLE_LOCK;
 idle_engine_tick(&s,gate,900,record,&r);idle_engine_tick(&s,gate,1000,record,&r);
 assert(r.n==5&&!idle_engine_pending(&s)&&!s.screen_off);
 idle_engine_resumed(&s,1050,record,&r);due(&s);r.fail=0;
 idle_engine_tick(&s,gate,1100,record,&r);idle_engine_tick(&s,gate,11100,record,&r);
 assert(r.n==6&&!idle_engine_pending(&s));
 idle_engine_resumed(&s,11200,record,&r);due(&s);gate.confirmed=true;
 idle_engine_tick(&s,gate,12000,record,&r);assert(s.screen_off);
 gate.blocked=true;idle_engine_tick(&s,gate,12100,record,&r);
 assert(r.n==8&&r.actions[7]==IDLE_DISPLAY_ON&&!s.screen_off);
 gate.blocked=false;idle_engine_resumed(&s,12200,record,&r);due(&s);
 idle_engine_tick(&s,gate,13000,record,&r);assert(s.screen_off);
 r.fail=IDLE_DISPLAY_ON;idle_engine_resumed(&s,13000,record,&r);
 assert(s.screen_off&&s.restore_requested&&r.n==10&&idle_engine_restore_due(&s)==13250);
 idle_engine_tick(&s,gate,13001,record,&r);assert(r.n==10);
 r.fail=0;idle_engine_tick(&s,gate,13250,record,&r);
 assert(r.n==11&&r.actions[10]==IDLE_DISPLAY_ON&&!s.screen_off&&!s.restore_requested&&idle_engine_restore_due(&s)==UINT64_MAX);
 idle_engine_tick(&s,gate,14000,record,&r);assert(r.n==11);
 struct idle_engine retry={.screen_off=true};struct recorder failed={.fail=IDLE_DISPLAY_ON};
 idle_engine_resumed(&retry,0,record,&failed);
 uint64_t waits[]={250,750,1750,3750,7750,12750,17750};
 for(unsigned i=0;i<sizeof waits/sizeof waits[0];i++){
   assert(idle_engine_restore_due(&retry)==waits[i]);
   idle_engine_restore_tick(&retry,waits[i]-1,record,&failed);assert(failed.n==(int)i+1);
   idle_engine_restore_tick(&retry,waits[i],record,&failed);assert(failed.n==(int)i+2);
 }
 failed.fail=0;idle_engine_restore_tick(&retry,22750,record,&failed);
 assert(!retry.screen_off&&!retry.restore_requested&&failed.n==9);
 puts("idle engine: inert dispatch, confirmation, inhibition, resume, timeout passed");
}
