#include "list_scroll.h"
#include <assert.h>
#include <math.h>
int main(void){
 assert(sangui_shm_list_scroll_clamp(NAN,600,200)==0);
 assert(sangui_shm_list_scroll_clamp(INFINITY,600,200)==0);
 assert(sangui_shm_list_scroll_target(18.25,100,2.5,600,200,1)==20.75);
 assert(sangui_shm_list_scroll_target(18.25,100,2.5,600,200,0)==102.5);
 assert(sangui_shm_list_scroll_target(5,90,NAN,600,200,0)==90);
 double last=0;
 for(int hz=60;hz<=180;hz+=60){last=0;for(int frame=0;frame<=hz;frame++){
  double v=sangui_shm_list_scroll_sample(0,200,(uint64_t)(1000.0*frame/hz),220,600,200);
  assert(v>=last&&v<=200);last=v;
 }assert(last==200);}
 assert(sangui_shm_list_scroll_sample(90,200,20,0,600,200)==200);
 assert(sangui_shm_list_scroll_reveal(90,300,330,600,200)==130);
 assert(sangui_shm_list_scroll_reveal(90,5,20,600,200)==5);
 assert(sangui_shm_list_scroll_sample(90,200,20,220,210,200)==10);
 return 0;
}
