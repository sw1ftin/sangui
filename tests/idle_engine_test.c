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
 idle_engine_resumed(&s,record,&r);assert(r.n==4&&r.actions[3]==IDLE_DISPLAY_ON&&!s.screen_off);
 idle_engine_resumed(&s,record,&r);assert(r.n==4);
 gate.confirmed=false;gate.blocked=true;due(&s);idle_engine_tick(&s,gate,600,record,&r);
 assert(r.n==4&&!idle_engine_pending(&s));
 idle_engine_resumed(&s,record,&r);gate.blocked=false;gate.ready=false;due(&s);
 idle_engine_tick(&s,gate,700,record,&r);assert(r.n==4);
 idle_engine_resumed(&s,record,&r);gate.ready=true;gate.enabled=false;due(&s);
 idle_engine_tick(&s,gate,800,record,&r);assert(r.n==4);
 idle_engine_resumed(&s,record,&r);gate.enabled=true;due(&s);r.fail=IDLE_LOCK;
 idle_engine_tick(&s,gate,900,record,&r);idle_engine_tick(&s,gate,1000,record,&r);
 assert(r.n==5&&!idle_engine_pending(&s)&&!s.screen_off);
 idle_engine_resumed(&s,record,&r);due(&s);r.fail=0;
 idle_engine_tick(&s,gate,1100,record,&r);idle_engine_tick(&s,gate,11100,record,&r);
 assert(r.n==6&&!idle_engine_pending(&s));
 idle_engine_resumed(&s,record,&r);due(&s);gate.confirmed=true;
 idle_engine_tick(&s,gate,12000,record,&r);assert(s.screen_off);
 gate.blocked=true;idle_engine_tick(&s,gate,12100,record,&r);
 assert(r.n==8&&r.actions[7]==IDLE_DISPLAY_ON&&!s.screen_off);
 puts("idle engine: inert dispatch, confirmation, inhibition, resume, timeout passed");
}
