#include "semantic_icons_settings.h"
#include "ui.h"
#include <stdint.h>
#include <string.h>

static const char *const packs[]={"rail","tile","gear"};
extern int32_t sangui_shm_semantic_viewport(int32_t*,uint64_t,int32_t,int32_t,int32_t,int32_t*,uint64_t);
extern int32_t sangui_shm_semantic_target(const int32_t*,uint64_t,int32_t,int32_t,int32_t);
extern int32_t sangui_shm_semantic_step(int32_t*,uint64_t,int32_t,int32_t,int32_t,int32_t,int32_t);
extern void sangui_shm_semantic_paint(uint64_t,const int32_t*,uint64_t,const uint32_t*,uint64_t,int32_t,int32_t,int32_t,int32_t,int32_t,const int32_t*,uint64_t);
static int active_pack(void){for(int i=0;i<3;i++)if(!strcmp(semantic_live_pack(),packs[i]))return i;return 0;}
void semantic_settings_reset(SemanticSettingsView *v){*v=(SemanticSettingsView){.pack_focus=active_pack()};}
static void snapshot(const SemanticSettingsView*v,int32_t a[12]){int32_t b[12]={v->scroll,v->row,v->column,v->pack_focus,v->visible,v->drop_role,v->drop_selected,v->drop_x,v->drop_y,v->drop_h,v->height,v->drop_open};memcpy(a,b,sizeof b);}
static void apply(SemanticSettingsView*v,const int32_t a[12]){v->scroll=a[0];v->row=a[1];v->column=a[2];v->pack_focus=a[3];v->visible=a[4];v->drop_role=a[5];v->drop_selected=a[6];v->drop_x=a[7];v->drop_y=a[8];v->drop_h=a[9];v->height=a[10];v->drop_open=a[11]!=0;}
static int choices(const SemanticSettingsView*v){return v->drop_open?semantic_icons_choice_count(semantic_icons_role(v->drop_role)):0;}
static int step(SemanticSettingsView*v,int event,int a,int b){
 int32_t state[12];snapshot(v,state);int plan=sangui_shm_semantic_step(state,12,semantic_icons_count(),choices(v),event,a,b);apply(v,state);
 if(plan>=10&&plan<=12)return semantic_live_set_pack(packs[plan-10])?SEMANTIC_SETTINGS_CHANGED:SEMANTIC_SETTINGS_FAILED;
 if(plan==20)return semantic_live_reset_all()?SEMANTIC_SETTINGS_CHANGED:SEMANTIC_SETTINGS_FAILED;
 if(plan>=30&&plan<30+semantic_icons_count()){const char *r=semantic_icons_role(v->drop_role),*asset=semantic_live_override(r);int n=semantic_icons_choice_count(r);for(int i=0;i<n;i++)if(!strcmp(asset,semantic_icons_choice(r,i)))v->drop_selected=i+1;return SEMANTIC_SETTINGS_REDRAW;}
 if(plan>=100&&plan<100+semantic_icons_count())return SEMANTIC_SETTINGS_IMPORT_BASE+plan-100;
 if(plan>=200&&plan<200+semantic_icons_count())return semantic_live_reset(semantic_icons_role(plan-200))?SEMANTIC_SETTINGS_CHANGED:SEMANTIC_SETTINGS_FAILED;
 if(plan>=300&&plan<=303){const char *r=semantic_icons_role(v->drop_role);int n=plan-300;return (n?semantic_live_set_role(r,semantic_icons_choice(r,n-1)):semantic_live_reset(r))?SEMANTIC_SETTINGS_CHANGED:SEMANTIC_SETTINGS_FAILED;}
 return plan;
}
int semantic_settings_escape(SemanticSettingsView*v){return step(v,4,0,0);}
int semantic_settings_scroll(SemanticSettingsView*v,int delta){return step(v,3,delta,0);}
static bool closing_hit(const SemanticSettingsView*v,int x,int y){return !v->drop_open&&v->drop_visual_set&&x>=v->drop_visual[7]&&x<v->drop_visual[7]+242&&y>=v->drop_visual[8]&&y<v->drop_visual[8]+v->drop_visual[9];}
int semantic_settings_target(const SemanticSettingsView*v,int x,int y){if(closing_hit(v,x,y))return 0;int32_t state[12];snapshot(v,state);return sangui_shm_semantic_target(state,12,semantic_icons_count(),x,y);}
int semantic_settings_hit(const SemanticSettingsView*v,int x,int y){int t=semantic_settings_target(v,x,y);return t&&t!=9;}
int semantic_settings_click(SemanticSettingsView*v,int x,int y){return closing_hit(v,x,y)?SEMANTIC_SETTINGS_NONE:step(v,1,x,y);}
int semantic_settings_key(SemanticSettingsView*v,int key){return step(v,2,key,0);}
static cairo_t *canvas(uint64_t h){return (cairo_t*)(uintptr_t)h;}
void sangui_shm_semantic_ui_fill(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t ht,int32_t r,uint32_t c){ui_fill(canvas(h),x,y,w,ht,r,c);}
void sangui_shm_semantic_ui_outline(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t ht,int32_t r,double line,uint32_t c){ui_outline(canvas(h),x,y,w,ht,r,line,c);}
void sangui_shm_semantic_ui_text(uint64_t h,const uint8_t*t,uint64_t n,int32_t kind,int32_t x,int32_t y,int32_t w,int32_t ht,int32_t size,int32_t bold,uint32_t c){
 char b[256];if(!t||n>=sizeof b)return;memcpy(b,t,n);b[n]=0;
 if(kind==1)ui_text_fit(canvas(h),b,x,y,w,ht,size,bold,c);else if(kind==2)ui_center(canvas(h),b,x,y,w,ht,size,bold,c);else ui_text(canvas(h),b,x,y,ht,size,bold,c);
}
int32_t sangui_shm_semantic_ui_meta(int32_t role,int32_t kind,int32_t choice,uint8_t*out,uint64_t cap){
 const char*r=semantic_icons_role(role),*s=kind==3?semantic_live_pack():!r?NULL:kind==0?r:kind==1?semantic_live_override(r):kind==2?semantic_live_resolved(r):kind==4?semantic_icons_choice(r,choice):NULL;
 size_t n=s?strlen(s):0;if(!out||n>cap)return 0;if(n)memcpy(out,s,n);return (int32_t)n;
}
void sangui_shm_semantic_ui_glyph(uint64_t h,int32_t kind,int32_t role,int32_t option,int32_t x,int32_t y,int32_t size,uint32_t color){
 const char*r=semantic_icons_role(role);cairo_t*cr=canvas(h);
 if(kind==1&&option>=0&&option<3){semantic_live_preview(cr,"settings",semantic_icons_default_asset(packs[option],"settings"),x,y,size,color);return;}
 if(kind==3){semantic_live_draw(cr,"chevron-down",x,y,size,color);return;}
 if(!r)return;
 if(kind==2){const char*a=option?semantic_icons_choice(r,option-1):semantic_icons_default_asset(semantic_live_pack(),r);if(a)semantic_live_preview(cr,r,a,x,y,size,color);}
 else if(kind==0)semantic_live_draw(cr,r,x,y,size,color);
}
void sangui_shm_semantic_ui_group(uint64_t h,int32_t alpha){cairo_t*cr=canvas(h);if(alpha<0)cairo_push_group(cr);else{cairo_pop_group_to_source(cr);cairo_paint_with_alpha(cr,alpha/100.0);}}
void semantic_settings_cancel_motion(SemanticSettingsView*v){v->drop_visual_set=false;dropdown_motion_reset(&v->drop_motion);}
void semantic_settings_draw_motion(SemanticSettingsView*v,cairo_t*cr,int height,int scale,int px,int py,const uint32_t c[8],int scheme,int duration,bool preview,uint64_t now){
 if(!v||!cr||!c)return;(void)scale;int32_t state[12],bar[4]={0};snapshot(v,state);int n=choices(v),count=semantic_icons_count();
 if(!sangui_shm_semantic_viewport(state,12,count,height,n,bar,2))return;apply(v,state);
 if(v->drop_open){
   if(!v->drop_visual_set||v->drop_visual[5]!=v->drop_role)dropdown_motion_reset(&v->drop_motion);
   memcpy(v->drop_visual,state,sizeof v->drop_visual);v->drop_visual_set=true;
 }else if(v->drop_visual_set&&v->drop_visual[10]!=height)semantic_settings_cancel_motion(v);
 if(v->drop_visual_set){
   dropdown_motion_frame(&v->drop_motion,scheme,duration,v->drop_open,preview,now);
   if(!v->drop_open&&!v->drop_motion.active&&v->drop_motion.alpha<=0.0)semantic_settings_cancel_motion(v);
 }
 if(v->drop_visual_set){
   if(!v->drop_open){for(int i=5;i<=9;i++)state[i]=v->drop_visual[i];state[11]=1;n=semantic_icons_choice_count(semantic_icons_role(state[5]));}
   bar[2]=dropdown_motion_alpha(&v->drop_motion);bar[3]=v->drop_open;
 }else{bar[2]=100;bar[3]=v->drop_open;}
 sangui_shm_semantic_paint((uint64_t)(uintptr_t)cr,state,12,c,8,count,active_pack(),n,px,py,bar,4);
}
void semantic_settings_draw(SemanticSettingsView*v,cairo_t*cr,int height,int scale,int px,int py,const uint32_t c[8]){
 semantic_settings_draw_motion(v,cr,height,scale,px,py,c,3,100,false,0);
}
