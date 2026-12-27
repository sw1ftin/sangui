#include "../native/host.c"
#include <assert.h>
#include <glib/gstdio.h>
static void render(uint64_t h,int first,int second){
 struct host*s=host(h);assert(sangui_shm_begin(h)==1);sangui_shm_fill(h,cfg_color(C_BG));sangui_shm_designer_begin(h);
 for(int z=0;z<3;z++)sangui_shm_designer_zone(h,z,20+188*z,140,184,124);
 if(first)sangui_shm_designer_module(h,first,cfg_zone(first),24+188*cfg_zone(first),164,55,42);
 if(second)sangui_shm_designer_module(h,second,cfg_zone(second),83+188*cfg_zone(second),164,55,42);
 sangui_shm_designer_module(h,M_CLOCK,-1,133,362,109,52);sangui_shm_designer_end(h);
 sangui_shm_setting_begin(h);if(s->widget_selected>=10000)sangui_shm_setting_draw(h,SET_WIDGET_CLOCK,SETTING_SELECT,5,settings_origin(s)+84,552,290,28);
 assert(sangui_shm_present(h)==0);
}
static int drag(uint64_t h,int x,int y,int dx,int dy){struct host*s=host(h);s->inside=true;s->px=x;s->py=y;pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_PRESSED);pointer_motion(s,NULL,0,wl_fixed_from_int(dx),wl_fixed_from_int(dy));pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_RELEASED);return sangui_shm_settings_event(h,CLICK);}
int main(void){
 char*root=g_dir_make_tmp("sangui-repeat-ui-XXXXXX",NULL);assert(root);g_setenv("XDG_CONFIG_HOME",root,TRUE);cfg_load();
 while(cfg_nmodules())assert(cfg_remove_widget(cfg_instance(0))==0);
 for(int scale=1;scale<=2;scale++){
 uint64_t h=sangui_shm_preview_scaled(900,680,scale);assert(h);struct host*s=host(h);sangui_shm_mode(h,3);s->inside=true;int ox=settings_origin(s);
 render(h,0,0);assert(drag(h,ox+146,380,ox+40,185)==1);int a=s->widget_selected;assert(a>=10000&&cfg_zone(a)==0);
 render(h,a,0);assert(drag(h,ox+146,380,ox+420,185)==1);int b=s->widget_selected;assert(a!=b&&cfg_nmodules()==2&&cfg_zone(b)==2);
 render(h,a,b);assert(drag(h,ox+40,185,ox+40,185)==1&&s->widget_selected==a);
 render(h,a,b);assert(drag(h,ox+100,565,ox+100,565)==0&&s->setting_dropdown==SET_WIDGET_CLOCK);
 assert(sangui_shm_begin(h)==1);sangui_shm_setting_popup(h,ox+84,370,290,176);assert(sangui_shm_present(h)==0);
 assert(drag(h,ox+100,370+4+28+12,ox+100,370+4+28+12)==1&&cfg_instance_option(a)==1&&cfg_instance_option(b)!=1);
 render(h,a,b);assert(drag(h,ox+40,185,ox+410,230)==1&&cfg_zone(a)==2);assert(cfg_panel_undo()==0&&cfg_zone(a)==0);
 render(h,a,b);assert(drag(h,ox+40,185,ox+590,590)==0&&cfg_zone(a)==0);
 sangui_shm_close(h);assert(cfg_remove_widget(a)==0&&cfg_remove_widget(b)==0);
 }
 cfg_close();g_print("PASS: native 1x/2x pointer add, select, options, drag, cancel, undo\n");return 0;
}
