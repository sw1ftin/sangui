#include "idle_engine.h"
extern int32_t sangui_shm_idle_action(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t);
static void restore(struct idle_engine*s,idle_dispatch dispatch,void*data){
 if(s->screen_off&&dispatch(data,IDLE_DISPLAY_ON)==0)s->screen_off=false;
}
void idle_engine_idled(struct idle_engine*s,int i){if(i>=0&&i<3)s->idled|=1<<i;}
void idle_engine_resumed(struct idle_engine*s,idle_dispatch dispatch,void*data){
 s->idled=s->fired=0;s->lock_deadline=0;restore(s,dispatch,data);
}
bool idle_engine_pending(const struct idle_engine*s){return (s->idled&~s->fired&7)!=0;}
void idle_engine_tick(struct idle_engine*s,struct idle_gate g,uint64_t now,idle_dispatch dispatch,void*data){
 int due=s->idled&~s->fired&7;
 if(!g.enabled||!g.ready||!g.active||g.blocked){
   s->fired|=due;s->lock_deadline=0;restore(s,dispatch,data);return;
 }
 if(!g.confirmed)restore(s,dispatch,data);
 else {s->fired|=s->idled&1;s->lock_deadline=0;}
 int action=sangui_shm_idle_action(g.enabled,g.ready,g.active,g.blocked,g.confirmed,s->idled,s->fired);
 if(action>0){
   s->fired|=1<<(action-1);
   int rc=dispatch(data,action);
   if(action==IDLE_LOCK&&rc==0)s->lock_deadline=now+10000;
   else if(action==IDLE_DISPLAY_OFF&&rc==0)s->screen_off=true;
   return;
 }
 if(!g.confirmed&&(!s->lock_deadline||now>=s->lock_deadline)){s->fired|=due;s->lock_deadline=0;}
}
