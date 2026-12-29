#include "../native/host.c"
#include <assert.h>
int main(void){
 struct host*p=calloc(1,sizeof *p);assert(p);p->scale=1;p->mode=-1;panel_probe_host=p;
 struct output*o=&p->outputs[0];o->owner=p;o->wl=(struct wl_output*)(uintptr_t)1;o->scale=1;o->name=5;o->panel_token=11;
 output_connector(o,"DP-1");assert(p->pending&REDRAW);p->pending=0;
 int32_t geometry[2]={0};assert(!sangui_shm_desktop_geometry((uintptr_t)p,0,geometry,2));
 // The compositor may publish connector first, then current mode/logical size later.
 output_mode(o,NULL,WL_OUTPUT_MODE_CURRENT,1920,1080,60000);output_done(o,NULL);
 assert(sangui_shm_desktop_geometry((uintptr_t)p,0,geometry,2)&&geometry[0]==1920&&geometry[1]==1080);
 assert(p->pending&REDRAW); /* must wake main desktop_sync after incomplete discovery */
 p->pending=0;output_mode(o,NULL,WL_OUTPUT_MODE_CURRENT,1920,1080,60000);output_done(o,NULL);assert(!(p->pending&REDRAW));
 xdg_logical_size(o,NULL,1280,720);xdg_output_done(o,NULL);
 assert(sangui_shm_desktop_geometry((uintptr_t)p,0,geometry,2)&&geometry[0]==1280&&geometry[1]==720);
 assert(p->pending&REDRAW);p->pending=0;xdg_logical_size(o,NULL,1280,720);xdg_output_done(o,NULL);assert(!(p->pending&REDRAW));
 output_scale(o,NULL,2);assert(p->pending&REDRAW);p->pending=0;
 output_geometry(o,NULL,0,0,0,0,0,"Fixture","DP-1",WL_OUTPUT_TRANSFORM_90);assert(p->pending&REDRAW);p->pending=0;
 xdg_logical_position(o,NULL,-1280,0);assert(p->pending&REDRAW);
 panel_probe_host=NULL;free(p);g_print("PASS: real probe output late geometry/scale/transform/position wake, unchanged metadata does not redraw; desktop output geometry becomes available\n");
}
