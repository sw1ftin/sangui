#ifndef SANGUI_DROPDOWN_MOTION_H
#define SANGUI_DROPDOWN_MOTION_H
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
struct dropdown_motion {double values[16],alpha;uint64_t times[11];bool active;};
extern int32_t sangui_shm_dropdown_native_frame(int32_t,int32_t,int32_t,int32_t,uint64_t,double*,uint64_t,uint64_t*,uint64_t,double*,uint64_t);
static inline void dropdown_motion_reset(struct dropdown_motion*m){memset(m,0,sizeof *m);}
static inline void dropdown_motion_frame(struct dropdown_motion*m,int scheme,int duration,bool opening,bool preview,uint64_t now){
 m->active=sangui_shm_dropdown_native_frame(scheme,duration,opening,preview,now,m->values,16,m->times,11,&m->alpha,1)!=0;
}
static inline int dropdown_motion_alpha(const struct dropdown_motion*m){return (int)(m->alpha*100.0+0.5);}
#endif
