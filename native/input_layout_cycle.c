#include "input_layout_cycle.h"
#include <stdio.h>
#include <string.h>
extern int32_t sangui_shm_input_cycle_pick(const int32_t*,uint64_t);
extern int32_t sangui_shm_input_cycle_next(int32_t,int32_t);
int input_cycle_target(const InputSnapshot*s,InputCycleTarget*out){
 if(!out)return -1;memset(out,0,sizeof *out);
 if(!s||s->count<1||s->count>INPUT_LIMIT||s->truncated||s->omitted)return -1;
 int32_t rows[INPUT_LIMIT*6];
 for(int i=0;i<s->count;i++){
   const InputDevice*d=&s->devices[i];int32_t*p=rows+i*6;
   p[0]=d->kind;p[1]=d->main;p[2]=d->enabled;p[3]=d->active_index;
   p[4]=memchr(d->layout,0,sizeof d->layout)?input_layout_count(d->layout):0;
   p[5]=memchr(d->name,0,sizeof d->name)&&input_layout_device_name(d->name)&&memchr(d->active,0,sizeof d->active)&&*d->active;
 }
 int i=sangui_shm_input_cycle_pick(rows,(uint64_t)s->count*6);
 if(i<0||i>=s->count)return -1;
 const InputDevice*d=&s->devices[i];snprintf(out->name,sizeof out->name,"%s",d->name);snprintf(out->active,sizeof out->active,"%s",d->active);
 out->index=d->active_index;out->count=rows[i*6+4];return 0;
}
int input_cycle_session(const char*expected,InputCycleTarget*observed,const InputCycleBackend*b){
 if(!observed)return -1;memset(observed,0,sizeof *observed);
 if(!expected||!input_layout_device_name(expected)||!b||!b->read||!b->next)return -1;
 InputSnapshot snapshot;InputCycleTarget before,after;
 if(b->read(b->context,&snapshot)||input_cycle_target(&snapshot,&before))return -1;
 *observed=before;
 if(strcmp(expected,before.name))return -1;
 int next=sangui_shm_input_cycle_next(before.index,before.count);if(next<0)return -1;
 /* A failed ACK can still follow an applied command. Never retry. */
 int ack=b->next(b->context,before.name);
 memset(observed,0,sizeof *observed);
 if(b->read(b->context,&snapshot)||input_cycle_target(&snapshot,&after))return 0;
 *observed=after;
 return !ack&&!strcmp(before.name,after.name)&&before.count==after.count&&after.index==next?1:0;
}
static int read_devices(void*context,InputSnapshot*s){(void)context;return input_devices_load(s);}
static int next_device(void*context,const char*name){(void)context;return input_layout_next_device(name);}
int input_layout_cycle(const char*expected,InputCycleTarget*observed){
 InputCycleBackend b={.read=read_devices,.next=next_device};
 return input_cycle_session(expected,observed,&b);
}
