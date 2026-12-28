#define _GNU_SOURCE
#include "night_gamma.h"
#include "wlr-gamma-control-unstable-v1-client-protocol.h"
#include <fcntl.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#define NIGHT_OUTPUTS 16
struct night_gamma;
struct night_slot {struct night_gamma*owner;struct wl_output*output;struct zwlr_gamma_control_v1*control;uint32_t size;int state;};
struct night_gamma {struct zwlr_gamma_control_manager_v1*manager;uint32_t global,revision;int kelvin;struct night_slot slots[NIGHT_OUTPUTS];};
extern int32_t sangui_shm_night_ramp(int32_t,int32_t,uint16_t*,uint64_t);
static void release(struct night_slot*s,int state){
 if(s->control){zwlr_gamma_control_v1_destroy(s->control);s->control=NULL;}s->size=0;s->state=state;s->owner->revision++;
}
static void apply(struct night_slot*s){
 if(!s->control||s->size<2||s->size>65536||s->owner->kelvin<3000||s->owner->kelvin>=6500)return;
 size_t count=(size_t)s->size*3,bytes=count*sizeof(uint16_t);int fd=memfd_create("sangui-night-ramp",MFD_CLOEXEC|MFD_ALLOW_SEALING);
 if(fd<0||ftruncate(fd,(off_t)bytes)<0){if(fd>=0)close(fd);release(s,3);return;}
 uint16_t*table=mmap(NULL,bytes,PROT_READ|PROT_WRITE,MAP_SHARED,fd,0);if(table==MAP_FAILED){close(fd);release(s,3);return;}
 int ok=sangui_shm_night_ramp((int32_t)s->size,s->owner->kelvin,table,(uint64_t)count)==1;munmap(table,bytes);
 if(!ok||lseek(fd,0,SEEK_SET)<0||fcntl(fd,F_ADD_SEALS,F_SEAL_GROW|F_SEAL_SHRINK|F_SEAL_WRITE|F_SEAL_SEAL)<0){close(fd);release(s,3);return;}
 zwlr_gamma_control_v1_set_gamma(s->control,fd);close(fd);s->state=2;s->owner->revision++;
}
static void gamma_size(void*data,struct zwlr_gamma_control_v1*control,uint32_t size){
 struct night_slot*s=data;if(s->control!=control)return;
 if(size<2||size>65536){release(s,3);return;}s->size=size;apply(s);
}
static void gamma_failed(void*data,struct zwlr_gamma_control_v1*control){struct night_slot*s=data;if(s->control==control)release(s,3);}
static const struct zwlr_gamma_control_v1_listener listener={.gamma_size=gamma_size,.failed=gamma_failed};
static void acquire(struct night_slot*s){
 if(!s->output||s->control||s->state==3||!s->owner->manager||!s->owner->kelvin)return;
 s->control=zwlr_gamma_control_manager_v1_get_gamma_control(s->owner->manager,s->output);
 if(!s->control||zwlr_gamma_control_v1_add_listener(s->control,&listener,s)<0){release(s,3);return;}s->state=1;s->owner->revision++;
}
struct night_gamma *night_gamma_new(void){struct night_gamma*n=calloc(1,sizeof *n);if(n)for(int i=0;i<NIGHT_OUTPUTS;i++)n->slots[i].owner=n;return n;}
void night_gamma_free(struct night_gamma*n){if(!n)return;
 for(int i=0;i<NIGHT_OUTPUTS;i++)if(n->slots[i].control)release(&n->slots[i],0);
 if(n->manager)zwlr_gamma_control_manager_v1_destroy(n->manager);
 free(n);}
void night_gamma_bind(struct night_gamma*n,struct wl_registry*r,uint32_t name,uint32_t version){
 if(!n||!r||!version||n->manager)return;
 n->manager=wl_registry_bind(r,name,&zwlr_gamma_control_manager_v1_interface,1);if(!n->manager)return;n->global=name;n->revision++;
 for(int i=0;i<NIGHT_OUTPUTS;i++)acquire(&n->slots[i]);
}
void night_gamma_unbind(struct night_gamma*n,uint32_t name){
 if(!n||!n->manager||n->global!=name)return;
 for(int i=0;i<NIGHT_OUTPUTS;i++)if(n->slots[i].output)release(&n->slots[i],0);
 zwlr_gamma_control_manager_v1_destroy(n->manager);n->manager=NULL;n->global=0;n->revision++;
}
void night_gamma_output_add(struct night_gamma*n,struct wl_output*output){
 if(!n||!output)return;
 for(int i=0;i<NIGHT_OUTPUTS;i++)if(n->slots[i].output==output)return;
 for(int i=0;i<NIGHT_OUTPUTS;i++)if(!n->slots[i].output){n->slots[i].output=output;n->slots[i].state=0;n->revision++;acquire(&n->slots[i]);return;}
}
void night_gamma_output_remove(struct night_gamma*n,struct wl_output*output){
 if(!n||!output)return;
 for(int i=0;i<NIGHT_OUTPUTS;i++)if(n->slots[i].output==output){release(&n->slots[i],0);n->slots[i].output=NULL;return;}
}
int night_gamma_configure(struct night_gamma*n,int kelvin){
 if(!n||(kelvin!=0&&(kelvin<3000||kelvin>6500)))return -1;
 if(kelvin==6500)kelvin=0;
 if(n->kelvin==kelvin)return 0;
 int old=n->kelvin;n->kelvin=kelvin;n->revision++;
 for(int i=0;i<NIGHT_OUTPUTS;i++){struct night_slot*s=&n->slots[i];if(!s->output)continue;
  if(!kelvin){release(s,0);continue;}if(!old){s->state=0;acquire(s);}else if(s->state==2)apply(s);
 }return 0;
}
void night_gamma_counts(const struct night_gamma*n,int32_t*out,uint64_t len){
 if(!out||len<4)return;
 memset(out,0,4*sizeof *out);if(!n)return;
 for(int i=0;i<NIGHT_OUTPUTS;i++)if(n->slots[i].output){out[0]++;int state=n->slots[i].state;if(state>=1&&state<=3)out[state]++;}
}
int night_gamma_status(const struct night_gamma*n){
 if(!n||!n->manager)return -1;
 if(!n->kelvin)return 0;
 int32_t counts[4];night_gamma_counts(n,counts,4);
 if(counts[1])return 1;
 if(counts[2]&&counts[3])return 3;
 if(counts[2])return 2;
 return 4;
}
uint32_t night_gamma_revision(const struct night_gamma*n){return n?n->revision:0;}
