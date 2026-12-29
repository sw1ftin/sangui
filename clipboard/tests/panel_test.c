/* Native render/hit geometry and cache fixtures; no display connection. */
#include "../native/panel.c"
#include <assert.h>
#include <poll.h>

static void draw(struct clip_panel *p,cairo_t *cr,int w,uint64_t now,bool motion){
 clip_panel_frame(p,cr,now,motion);
 sangui_clip_paint((uintptr_t)p,w);
}
static int cache_count(struct clip_panel *p){int n=0;for(int i=0;i<CLIP_THUMB_CACHE;i++)if(p->thumbs[i].id)n++;return n;}
static void wait_cache(struct clip_panel *p,int expected){
 for(int i=0;i<32&&cache_count(p)<expected;i++){
   int fd=clip_thumb_fd();assert(fd>=0);
   struct pollfd event={.fd=fd,.events=POLLIN};assert(poll(&event,1,2000)>0);
   clip_panel_thumbnail_event(p);
 }
 assert(cache_count(p)==expected);assert(clip_thumb_fd()<0);
}
static void add_unique_png(struct clip_history *h,unsigned n){
 struct fixture_png bytes={0};
 cairo_surface_t *s=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,32,24);cairo_t *cr=cairo_create(s);
 cairo_set_source_rgb(cr,(double)n/16.,.2,.4);cairo_paint(cr);
 assert(cairo_surface_write_to_png_stream(s,fixture_write,&bytes)==CAIRO_STATUS_SUCCESS);
 assert(clip_add(h,CLIP_PNG,bytes.data,bytes.n,100+n));
 cairo_destroy(cr);wipe_surface(s);clip_wipe(&bytes,sizeof bytes);
}
int main(void){
 struct clip_history h={0};clip_enable(&h,true);
 assert(clip_add(&h,CLIP_TEXT,"first",5,1));uint64_t a=h.items[0].id;
 assert(clip_add(&h,CLIP_TEXT,"second",6,2));uint64_t b=h.items[0].id;
 assert(clip_add(&h,CLIP_TEXT,"third",5,3));uint64_t c=h.items[0].id;
 uint32_t roles[]={0x17181c,0x22242a,0xe9ebef,0xa2a5af,0xe87979,0x373a43,0x30333a};
 struct clip_panel *p=clip_panel_open(&h,NULL,roles);assert(p);
 cairo_surface_t *surf=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,360,300);cairo_t *cr=cairo_create(surf);
 draw(p,cr,360,1000,false);
 // Stored entries remain locally manageable without an available clipboard;
 // actual restore hit is disabled and the compact footer states why.
 assert(!clip_panel_hit(p,100,90,1000).action&&clip_panel_hit(p,100,90,1000).id==c);
 cairo_surface_flush(surf);uint32_t*status_pixels=(uint32_t*)cairo_image_surface_get_data(surf);int status_stride=cairo_image_surface_get_stride(surf)/4,status_ink=0;
 for(int y=278;y<294;y++)for(int x=12;x<180;x++)if((status_pixels[y*status_stride+x]&0xffffff)!=roles[0])status_ink++;
 assert(status_ink>20);
 assert(clip_panel_action_target(p,(struct clip_target){5,0},1000)==1&&h.count==3);
 assert(clip_panel_action_target(p,(struct clip_target){100,c},1000)==1&&h.count==3);
 assert(!clip_panel_hit(p,18,30,1000).action);
 assert(clip_panel_hit(p,300,18,1000).action==1);assert(clip_panel_hit(p,330,18,1000).action==2);
 assert(clip_panel_hit(p,20,53,1000).action==3);assert(!clip_panel_hit(p,20,111,1000).action);
 assert(!clip_panel_hit(p,302,134,1000).action); /* hidden action before hover */
 assert(clip_panel_pointer(p,302,134,true,false,1000,false));
 struct clip_target press=clip_panel_hit(p,302,134,1000);assert(press.action==201&&press.id==b);
 assert(clip_panel_pointer(p,302,134,true,true,1000,false));
 struct clip_target release=clip_panel_hit(p,305,134,1000);assert(clip_target_equal(press,release));
 assert(!clip_target_equal(press,clip_panel_hit(p,335,134,1000)));
 assert(clip_panel_pointer(p,302,134,true,false,1000,false));
 assert(clip_panel_action_target(p,release,1000)==1&&h.items[0].id==b&&clip_panel_selected_id(p)==b);
 draw(p,cr,360,1000,true);
 assert(clip_panel_animating(p,1001));assert(!clip_panel_hit(p,100,90,1001).action);
 draw(p,cr,360,1140,true);assert(!p->reordering);assert(clip_panel_hit(p,100,90,1140).id==b);
 // Interior of the pinned head is solid accent, not hollow outline.
 cairo_surface_flush(surf);uint32_t *pixels=(uint32_t*)cairo_image_surface_get_data(surf);
 int stride=cairo_image_surface_get_stride(surf)/4;assert((pixels[90*stride+308]&0xffffff)==roles[4]);
 clip_panel_pointer(p,-1,-1,false,false,1140,false);draw(p,cr,360,1140,false);
 assert(!clip_panel_animating(p,1140));
 assert(clip_panel_action_target(p,(struct clip_target){202,a},1200)==1);
 assert(h.items[0].id==a&&h.items[1].id==b&&clip_panel_selected_id(p)==a);
 assert(clip_panel_action_target(p,(struct clip_target){201,b},1201)==1);
 assert(h.items[0].id==a&&h.items[0].pinned&&h.items[1].id==b&&!h.items[1].pinned&&clip_panel_selected_id(p)==b);
 assert(clip_panel_action_target(p,(struct clip_target){300,c},1202)==1&&!clip_get(&h,c));
 /* Explicit confirmation still protects pins when search hides all items. */
 clip_panel_query(p,"no match",8);draw(p,cr,260,1203,false);
 assert(clip_panel_visible(p)==0);assert(clip_panel_hit(p,230,18,1203).action==2);
 assert(clip_panel_action_target(p,(struct clip_target){2,0},1203)==4&&h.count==2);
 assert(clip_panel_action_target(p,(struct clip_target){2,0},1204)==1&&!h.count&&!h.bytes);
 /* Automatic visible image + one-row overscan per side. */
 for(unsigned i=1;i<=10;i++)add_unique_png(&h,i);
 assert(h.count==10);
 draw(p,cr,260,1300,false);assert(p->desired_count==6&&cache_count(p)==0&&clip_thumb_fd()>=0);
 wait_cache(p,6);
 for(int i=0;i<6;i++)assert(thumb_find(p,h.items[i].id)&&thumb_find(p,h.items[i].id)->surface);
 for(int i=6;i<10;i++)assert(!thumb_find(p,h.items[i].id));
 cairo_surface_t *retained=thumb_find(p,h.items[3].id)->surface;
 draw(p,cr,260,1301,false);assert(clip_thumb_fd()<0&&thumb_find(p,h.items[3].id)->surface==retained);
 clip_panel_select(p,6);draw(p,cr,260,1302,false);assert(p->offset==2&&p->desired_count==7);
 wait_cache(p,7);assert(!thumb_find(p,h.items[0].id)&&thumb_find(p,h.items[3].id)->surface==retained);
 for(int i=1;i<=7;i++)assert(thumb_find(p,h.items[i].id)&&thumb_find(p,h.items[i].id)->surface);
 assert(!thumb_find(p,h.items[8].id)&&!thumb_find(p,h.items[9].id));
 // Fractional trackpad deltas move rows immediately, with clipped partial slots.
 uint64_t selected=clip_panel_selected_id(p);assert(clip_panel_scroll(p,1.25));
 assert(p->offset==2&&p->scroll_phase==5&&clip_panel_selected_id(p)==selected);
 assert(!clip_panel_hit(p,100,90,1303).action);draw(p,cr,260,1310,true);
 assert(!p->reordering&&p->slot_count==6&&p->slots[0].y==69&&p->slots[5].y==269);
 assert(clip_panel_hit(p,100,90,1310).id==h.items[2].id);
 assert(clip_panel_hit(p,100,272,1310).id==h.items[7].id);
 assert(!clip_panel_hit(p,100,274,1310).action);
 assert(p->desired_count<=CLIP_THUMB_CACHE);
 assert(clip_panel_scroll(p,8.75));draw(p,cr,260,1320,true);
 assert(p->offset==3&&p->scroll_phase==0&&!p->reordering&&clip_panel_selected_id(p)==selected);
 assert(clip_panel_scroll(p,-10));assert(p->offset==2&&clip_panel_selected_id(p)==selected);
 // Discrete wheel motion eases through the same continuous pixel viewport.
 draw(p,cr,260,1500,true);assert(clip_panel_scroll_wheel(p,10,1500,true));assert(clip_panel_animating(p,1501));
 draw(p,cr,260,1535,true);assert(p->scroll_pixels>80&&p->scroll_pixels<120&&p->scroll_phase!=0&&p->slot_count==6);
 assert(!clip_panel_hit(p,100,100,1535).action);draw(p,cr,260,1640,true);assert(!p->scroll_animating&&p->scroll_pixels==120);
 assert(clip_panel_scroll_wheel(p,-10,1640,false));draw(p,cr,260,1640,false);assert(p->scroll_pixels==80&&!p->scroll_animating);
 // Filtering wipes caches outside the desired set and cancels in-flight jobs.
 clip_panel_query(p,"no match",8);assert(!cache_count(p)&&!p->desired_count);
 clip_panel_query(p,"",0);draw(p,cr,260,1303,false);assert(clip_thumb_fd()>=0);
 clip_panel_query(p,"no match",8);assert(!cache_count(p));
 if(clip_thumb_fd()>=0){struct pollfd e={.fd=clip_thumb_fd(),.events=POLLIN};assert(poll(&e,1,2000)>0);clip_panel_thumbnail_event(p);}
 assert(!cache_count(p)&&clip_thumb_fd()<0);
 // A malformed PNG is cached as a failed placeholder, not retried per frame.
 clip_clear(&h);static const unsigned char broken[24]={0x89,'P','N','G',13,10,26,10,0,0,0,13,'I','H','D','R',0,0,0,16,0,0,0,16};
 assert(clip_add(&h,CLIP_PNG,broken,sizeof broken,200));uint64_t invalid=h.items[0].id;
 clip_panel_query(p,"",0);draw(p,cr,260,1310,false);wait_cache(p,1);
 assert(thumb_find(p,invalid)&&!thumb_find(p,invalid)->surface);
 draw(p,cr,260,1311,false);assert(clip_thumb_fd()<0&&!clip_panel_animating(p,1311));
 clip_clear(&h);for(unsigned i=1;i<=10;i++)add_unique_png(&h,i);
 // Closing while decoding never waits on the worker; final shutdown reaps it.
 clip_panel_query(p,"",0);draw(p,cr,260,1304,false);assert(clip_thumb_fd()>=0);
 clip_enable(&h,false);draw(p,cr,260,1312,false);
 assert(!clip_panel_hit(p,196,18,1312).action);
 assert(clip_panel_hit(p,230,18,1312).action==1);
 assert(!clip_panel_hit(p,20,53,1312).action);
 assert(clip_panel_action_target(p,(struct clip_target){3,0},1312)==0);
 clip_panel_query(p,"hidden",6);assert(!*p->query);
 clip_panel_close(p);clip_thumb_shutdown();cairo_destroy(cr);cairo_surface_destroy(surf);clip_clear(&h);
 puts("PASS: native clipboard pin/select/reorder, exact hit targets, clear confirmation, motion, solid pin, bounded async visible/overscan cache and cancellation");
}
