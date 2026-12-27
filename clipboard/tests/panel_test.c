/* Native render/hit geometry and cache fixtures; no display connection. */
#include "../native/panel.c"
#include <assert.h>

static void draw(struct clip_panel *p,cairo_t *cr,int w,uint64_t now,bool motion){
 clip_panel_frame(p,cr,now,motion);
 sangui_clip_header((uintptr_t)p,w);sangui_clip_search((uintptr_t)p,w);
 for(int i=0;i<clip_panel_visible(p);i++)sangui_clip_row((uintptr_t)p,i,100+i*54,w);
 sangui_clip_footer((uintptr_t)p,w);
}
int main(void){
 struct clip_history h={0};clip_enable(&h,true);
 assert(clip_add(&h,CLIP_TEXT,"first",5,1));uint64_t a=h.items[0].id;
 assert(clip_add(&h,CLIP_TEXT,"second",6,2));uint64_t b=h.items[0].id;
 assert(clip_add(&h,CLIP_TEXT,"third",5,3));uint64_t c=h.items[0].id;
 uint32_t roles[]={0x17181c,0x22242a,0xe9ebef,0xa2a5af,0xe87979,0x373a43,0x30333a};
 struct clip_panel *p=clip_panel_open(&h,NULL,roles);assert(p);
 cairo_surface_t *surf=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,360,404);cairo_t *cr=cairo_create(surf);
 draw(p,cr,360,1000,false);
 assert(!clip_panel_hit(p,18,30,1000).action);
 assert(clip_panel_hit(p,300,30,1000).action==1);assert(clip_panel_hit(p,330,30,1000).action==2);
 assert(clip_panel_hit(p,20,65,1000).action==3);assert(!clip_panel_hit(p,20,150,1000).action);
 assert(!clip_panel_hit(p,302,175,1000).action); /* hidden action before hover */
 assert(clip_panel_pointer(p,302,175,true,false,1000,false));
 struct clip_target press=clip_panel_hit(p,302,175,1000);assert(press.action==201&&press.id==b);
 assert(clip_panel_pointer(p,302,175,true,true,1000,false));
 struct clip_target release=clip_panel_hit(p,305,175,1000);assert(clip_target_equal(press,release));
 assert(!clip_target_equal(press,clip_panel_hit(p,335,175,1000)));
 assert(clip_panel_pointer(p,302,175,true,false,1000,false));
 assert(clip_panel_action_target(p,release,1000)==1&&h.items[0].id==b&&clip_panel_selected_id(p)==b);
 draw(p,cr,360,1000,true);
 assert(clip_panel_animating(p,1001));assert(!clip_panel_hit(p,100,120,1001).action);
 draw(p,cr,360,1140,true);assert(!p->reordering);assert(clip_panel_hit(p,100,120,1140).id==b);
 clip_panel_pointer(p,-1,-1,false,false,1140,false);draw(p,cr,360,1140,false);
 assert(!clip_panel_animating(p,1140));
 assert(clip_panel_action_target(p,(struct clip_target){202,a},1200)==1);
 assert(h.items[0].id==a&&h.items[1].id==b&&clip_panel_selected_id(p)==a);
 assert(clip_panel_action_target(p,(struct clip_target){201,b},1201)==1);
 assert(h.items[0].id==a&&h.items[0].pinned&&h.items[1].id==b&&!h.items[1].pinned&&clip_panel_selected_id(p)==b);
 assert(clip_panel_action_target(p,(struct clip_target){300,c},1202)==1&&!clip_get(&h,c));
 /* Explicit confirmation still protects pins when search hides all items. */
 clip_panel_query(p,"no match",8);draw(p,cr,260,1203,false);
 assert(clip_panel_visible(p)==0);assert(clip_panel_hit(p,230,30,1203).action==2);
 assert(clip_panel_action_target(p,(struct clip_target){2,0},1203)==4&&h.count==2);
 assert(clip_panel_action_target(p,(struct clip_target){2,0},1204)==1&&!h.count&&!h.bytes);
 /* Explicit PNG decode is bound to the visible ID and retained across frames. */
 fixture_image(&h);assert(h.count==1);uint64_t image_id=h.items[0].id;
 draw(p,cr,260,1300,false);assert(clip_panel_action_target(p,(struct clip_target){400,image_id},1300)==4);
 draw(p,cr,260,1301,false);assert(p->thumbnail&&p->thumbnail_id==image_id);
 cairo_surface_t *thumb=p->thumbnail;
 draw(p,cr,260,1302,false);assert(p->thumbnail==thumb);
 clip_panel_query(p,"no match",8);assert(!p->thumbnail&&!p->preview);
 clip_panel_close(p);cairo_destroy(cr);cairo_surface_destroy(surf);clip_clear(&h);
 puts("PASS: native clipboard pin/select/reorder, exact hit targets, clear confirmation, motion and thumbnail cache");
}
