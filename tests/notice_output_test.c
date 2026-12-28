#include "../native/host.c"
#include <assert.h>
int main(void){
 struct host s={.mode=81,.scale=1};
 struct wl_output *a=(struct wl_output*)(uintptr_t)1,*b=(struct wl_output*)(uintptr_t)2,*lost=(struct wl_output*)(uintptr_t)3;
 s.outputs[0]=(struct output){.wl=a,.entered=true,.scale=1};strcpy(s.outputs[0].connector,"eDP-1");
 s.outputs[1]=(struct output){.wl=b,.scale=2};strcpy(s.outputs[1].connector,"DP-2");
 assert(notice_output_choose(&s,a,"Missing")==a&&s.outputs[0].entered&&!s.outputs[1].entered&&s.scale==1);
 assert(notice_output_choose(&s,a,"DP-2")==b&&!s.outputs[0].entered&&s.outputs[1].entered&&s.scale==2);
 assert(notice_output_choose(&s,b,"Missing")==b&&s.scale==2);
 assert(notice_output_choose(&s,lost,"Missing")==a&&s.outputs[0].entered&&!s.outputs[1].entered&&s.scale==1);
 s.mode=80;assert(notice_output_choose(&s,lost,NULL)==NULL);assert(notice_output_choose(&s,b,NULL)==b&&s.scale==2);
 return 0;
}
