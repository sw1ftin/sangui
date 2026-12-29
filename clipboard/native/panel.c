#include "panel.h"
#include "policy.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
enum {ROWS=5, PAINT_ROWS=6, ROW_Y=74, ROW_STEP=40, ROW_H=36, MOTION_MS=140, HOVER_MS=100};
struct row_slot {uint64_t id;int y,from_y;bool image,pinned;};
struct thumb_entry {uint64_t id;cairo_surface_t *surface;};
static uint64_t owner_serial;
struct clip_panel {
 struct clip_history *history;struct clip_wayland *wayland;cairo_t *cr;cairo_surface_t *surface;
 uint32_t roles[7];uint64_t ids[CLIP_MAX_ENTRIES];int count,selected,offset,width;double scroll_pixels,scroll_from,scroll_target;uint64_t scroll_since;int scroll_phase;bool scrolling,scroll_animating;
 char query[96];bool fixture,external_entry,clear_armed,motion,inside,pressed,reordering,query_dirty;
 uint64_t view_revision;unsigned hover_ms,order_ms;bool hover_motion,order_motion;
 uint64_t owner,hot_id,previous_hot,hover_since,target_since,order_since,press_since,now;
 struct thumb_entry thumbs[CLIP_THUMB_CACHE];uint64_t desired[CLIP_THUMB_CACHE];int desired_count;
 struct clip_target hot,previous_target,down;
 struct row_slot slots[PAINT_ROWS];int slot_count,px,py;
};
static bool matches(const struct clip_item *p,const char *q){
 if(!*q)return true;
 const unsigned char *b=p->data;size_t n=p->size,k=strlen(q);
 if(p->kind==CLIP_PNG){b=(const unsigned char*)"image png";n=9;}
 if(k>n)return false;
 for(size_t i=0;i<=n-k;i++){size_t j=0;while(j<k&&tolower(b[i+j])==tolower((unsigned char)q[j]))j++;if(j==k)return true;}return false;
}
static void wipe_surface(cairo_surface_t *s){clip_thumb_wipe_surface(s);}
static struct thumb_entry *thumb_find(struct clip_panel *p,uint64_t id){
 for(int i=0;i<CLIP_THUMB_CACHE;i++)if(p->thumbs[i].id==id)return &p->thumbs[i];return NULL;
}
static bool thumb_wanted(const struct clip_panel *p,uint64_t id){
 for(int i=0;i<p->desired_count;i++)if(p->desired[i]==id)return true;return false;
}
static bool thumb_visible(const struct clip_panel *p,uint64_t id){
 for(int i=p->offset;i<p->count&&i<p->offset+ROWS+(p->scroll_phase!=0);i++)if(p->ids[i]==id)return true;return false;
}
static void thumb_clear(struct clip_panel *p){
 clip_thumb_cancel(p->owner);
 for(int i=0;i<CLIP_THUMB_CACHE;i++){wipe_surface(p->thumbs[i].surface);p->thumbs[i]=(struct thumb_entry){0};}
 p->desired_count=0;clip_thumb_reap_cancelled();
}
static void thumb_reconcile(struct clip_panel *p){
 p->desired_count=0;
 /* Policy returns visible rows first, then one neighbour above and below. */
 for(int slot=0;slot<CLIP_THUMB_CACHE;slot++){
   int i=sangui_clip_policy_demand(p->offset,p->count,ROWS+(p->scroll_phase!=0),slot);
   if(i<0)continue;
   const struct clip_item *item=clip_get(p->history,p->ids[i]);
   if(item&&item->kind==CLIP_PNG)p->desired[p->desired_count++]=item->id;
 }
 for(int i=0;i<CLIP_THUMB_CACHE;i++)if(p->thumbs[i].id&&!thumb_wanted(p,p->thumbs[i].id)){wipe_surface(p->thumbs[i].surface);p->thumbs[i]=(struct thumb_entry){0};}
 uint64_t pending=clip_thumb_pending(p->owner);if(pending&&!thumb_wanted(p,pending))clip_thumb_cancel(p->owner);
}
static void thumb_store(struct clip_panel *p,uint64_t id,cairo_surface_t *image){
 if(!thumb_wanted(p,id)){wipe_surface(image);return;}
 for(int i=0;i<CLIP_THUMB_CACHE;i++)if(!p->thumbs[i].id){p->thumbs[i]=(struct thumb_entry){id,image};return;}
 wipe_surface(image);
}
static void thumb_schedule(struct clip_panel *p){
 if(!p->fixture&&clip_thumb_fd()>=0)return;
 for(int i=0;i<p->desired_count;i++){
   uint64_t id=p->desired[i];if(thumb_find(p,id))continue;
   const struct clip_item *item=clip_get(p->history,id);if(!item)continue;
   if(p->fixture){thumb_store(p,id,clip_thumb_fixture(item->data,item->size));continue;}
   int result=clip_thumb_request(p->owner,id,item->data,item->size);
   if(result>=0)return; /* busy or one new job; never queue extra payloads */
   thumb_store(p,id,NULL); /* reject malformed image once until it leaves cache */
 }
}
static bool scroll_to(struct clip_panel *p,double pixels);
static void refresh(struct clip_panel *p){
 bool rebuilt=p->query_dirty||p->view_revision!=p->history->revision;
 int previous_offset=p->offset,previous_phase=p->scroll_phase;
 if(rebuilt){
   uint64_t active=p->selected<p->count?p->ids[p->selected]:0;p->count=0;
   for(size_t i=0;i<p->history->count;i++)if(matches(&p->history->items[i],p->query))p->ids[p->count++]=p->history->items[i].id;
   int match=-1;for(int i=0;i<p->count;i++)if(p->ids[i]==active){match=i;break;}
   p->selected=sangui_clip_policy_selected(p->selected,p->count,match);
   p->view_revision=p->history->revision;p->query_dirty=false;
 }
 if(rebuilt){
   p->scroll_animating=false;
   int next=sangui_clip_policy_offset(p->selected,p->offset,p->count,ROWS);
   if(next!=p->offset||p->scroll_pixels>(p->count>ROWS?p->count-ROWS:0)*ROW_STEP||p->selected==p->offset||p->selected>=p->offset+ROWS-1){p->scroll_pixels=next*ROW_STEP;p->scroll_phase=0;}
   p->offset=next;
 }
 if(rebuilt||previous_offset!=p->offset||previous_phase!=p->scroll_phase)thumb_reconcile(p);
 if(!p->history->count)p->clear_armed=false;
}
bool clip_panel_thumbnail_event(struct clip_panel *p){
 if(!p)return false;
 refresh(p);clip_thumb_reap_cancelled();
 uint64_t id=0;cairo_surface_t *image=NULL;bool redraw=false;
 if(clip_thumb_take(p->owner,&id,&image)){redraw=image&&thumb_visible(p,id);thumb_store(p,id,image);}
 thumb_schedule(p);return redraw;
}
struct clip_panel *clip_panel_open(struct clip_history *h,struct clip_wayland *w,const uint32_t roles[7]){
 if(!h||!roles)return NULL;struct clip_panel *p=calloc(1,sizeof *p);if(!p)return NULL;
 p->history=h;p->wayland=w;p->hover_ms=HOVER_MS;p->order_ms=MOTION_MS;p->hover_motion=p->order_motion=true;p->query_dirty=true;p->owner=++owner_serial;if(!p->owner)p->owner=++owner_serial;memcpy(p->roles,roles,sizeof p->roles);refresh(p);return p;
}
void clip_panel_close(struct clip_panel *p){if(!p)return;thumb_clear(p);if(p->fixture){cairo_destroy(p->cr);wipe_surface(p->surface);clip_clear(p->history);free(p->history);}clip_wipe(p->query,sizeof p->query);free(p);}
void clip_panel_rebind(struct clip_panel *p,struct clip_wayland *w,const uint32_t roles[7],bool external_entry){p->wayland=w;memcpy(p->roles,roles,sizeof p->roles);p->external_entry=external_entry;}
int clip_panel_visible(struct clip_panel *p){int n=p->count-p->offset;int limit=ROWS+(p->scroll_phase!=0);return n>limit?limit:n<0?0:n;}
uint64_t clip_panel_selected_id(const struct clip_panel *p){return p&&p->count?p->ids[p->selected]:0;}
void clip_panel_motion(struct clip_panel*p,bool hover,unsigned hm,bool order,unsigned om){if(!p)return;p->hover_motion=hover;p->order_motion=order;p->hover_ms=hm?hm:HOVER_MS;p->order_ms=om?om:MOTION_MS;if(!hover){p->previous_hot=p->hot_id;p->previous_target=p->hot;}if(!order)p->reordering=false;}
bool clip_panel_animating(const struct clip_panel *p,uint64_t now){
 if(!p)return false;if(p->scroll_animating)return true;if(!p->motion)return false;
 bool order=p->order_motion&&p->reordering&&sangui_clip_policy_motion_due(now,p->order_since,p->order_ms);
 bool hover=p->hover_motion&&((p->hot_id!=p->previous_hot&&sangui_clip_policy_motion_due(now,p->hover_since,p->hover_ms))||(!clip_target_equal(p->hot,p->previous_target)&&sangui_clip_policy_motion_due(now,p->target_since,p->hover_ms))||sangui_clip_policy_motion_due(now,p->press_since,p->hover_ms));
 return order||hover;
}
void clip_panel_frame(struct clip_panel *p,cairo_t *cr,uint64_t now,bool motion){
 p->cr=cr;p->now=now;p->motion=motion;refresh(p);
 if(p->scroll_animating){double t=motion&&p->order_motion?sangui_clip_policy_ease(now,p->scroll_since,p->order_ms):1.;scroll_to(p,p->scroll_from+(p->scroll_target-p->scroll_from)*t);if(t>=1.)p->scroll_animating=false;}
 clip_panel_thumbnail_event(p);
 int n=clip_panel_visible(p);bool changed=n!=p->slot_count;
 for(int i=0;i<n&&!changed;i++)if(p->slots[i].id!=p->ids[p->offset+i])changed=true;
 if(changed){
   p->clear_armed=false;
   uint64_t old_ids[PAINT_ROWS];int32_t old_y[PAINT_ROWS],origins[PAINT_ROWS];int oldn=p->slot_count;
   for(int i=0;i<oldn;i++){old_ids[i]=p->slots[i].id;old_y[i]=p->slots[i].y;}
   p->slot_count=n;p->reordering=!p->scrolling&&motion&&p->order_motion&&oldn>0;p->order_since=now;
   int valid=sangui_clip_policy_origins(old_ids,oldn,old_y,oldn,p->ids+p->offset,n,p->reordering,origins,PAINT_ROWS);
   for(int i=0;i<n;i++){
     uint64_t id=p->ids[p->offset+i];int y=ROW_Y+i*ROW_STEP-p->scroll_phase;
     const struct clip_item *item=clip_get(p->history,id);
     p->slots[i]=(struct row_slot){.id=id,.y=y,.from_y=valid==n&&p->reordering?origins[i]:y,.image=item&&item->kind==CLIP_PNG,.pinned=item&&item->pinned};
   }
 }
 if(p->scrolling){p->scrolling=false;p->reordering=false;for(int i=0;i<n;i++)p->slots[i].y=p->slots[i].from_y=ROW_Y+i*ROW_STEP-p->scroll_phase;}
 if(!motion||!p->order_motion||!sangui_clip_policy_motion_due(now,p->order_since,p->order_ms))p->reordering=false;
 if(!motion||!p->hover_motion||!sangui_clip_policy_motion_due(now,p->hover_since,p->hover_ms))p->previous_hot=p->hot_id;
 if(!motion||!p->hover_motion||!sangui_clip_policy_motion_due(now,p->target_since,p->hover_ms))p->previous_target=p->hot;
 if(p->inside&&!p->pressed)clip_panel_pointer(p,p->px,p->py,true,false,now,motion);
}
void clip_panel_begin(struct clip_panel *p,cairo_t *cr){clip_panel_frame(p,cr,0,false);}
void clip_panel_query(struct clip_panel *p,const char *s,size_t n){
 clip_wipe(p->query,sizeof p->query);if(!p->history->enabled)n=0;if(n>=sizeof p->query)n=sizeof p->query-1;if(s&&n){while(n&&!clip_text_valid((const unsigned char*)s,n))n--;if(n)memcpy(p->query,s,n);}
 p->selected=p->offset=0;p->scroll_pixels=0;p->scroll_phase=0;p->scrolling=true;p->scroll_animating=false;p->clear_armed=false;p->query_dirty=true;refresh(p);
}
void clip_panel_clear_query(struct clip_panel *p){clip_panel_query(p,NULL,0);}
int clip_panel_count(struct clip_panel *p){refresh(p);return p->count;}
int clip_panel_selected(struct clip_panel *p){return p->selected;}
static bool scroll_to(struct clip_panel *p,double pixels){
 int max=(p->count>ROWS?p->count-ROWS:0)*ROW_STEP;
 double next=fmax(0.,fmin(max,pixels));int rounded=(int)floor(next+.5);
 if(next==p->scroll_pixels)return false;
 p->scroll_pixels=next;p->offset=rounded/ROW_STEP;p->scroll_phase=rounded%ROW_STEP;
 p->scrolling=true;p->reordering=false;p->pressed=false;p->clear_armed=false;
 if(p->selected<p->offset)p->selected=p->offset;if(p->selected>=p->offset+ROWS+(p->scroll_phase!=0))p->selected=p->offset+ROWS-1;
 thumb_reconcile(p);return true;
}
void clip_panel_select(struct clip_panel *p,int index){
 if(index<0||index>=p->count)return;p->scroll_animating=false;p->selected=index;refresh(p);
 double top=index*ROW_STEP,bottom=top+ROW_H,view=ROWS*ROW_STEP;
 if(top<p->scroll_pixels)scroll_to(p,top);else if(bottom>p->scroll_pixels+view)scroll_to(p,(index-ROWS+1)*ROW_STEP);
}
bool clip_panel_scroll(struct clip_panel*p,double axis){
 if(!p||!isfinite(axis)||!axis)return false;refresh(p);p->scroll_animating=false;
 if(!scroll_to(p,p->scroll_pixels+fmax(-120.,fmin(120.,axis))*4.))return false;
 if(p->selected<p->offset)p->selected=p->offset;
 if(p->selected>=p->offset+ROWS+(p->scroll_phase!=0))p->selected=p->offset+ROWS-1;
 return true;
}
bool clip_panel_scroll_wheel(struct clip_panel*p,double axis,uint64_t now,bool motion){
 if(!p||!isfinite(axis)||!axis)return false;
 if(!motion||!p->order_motion)return clip_panel_scroll(p,axis);refresh(p);
 double base=p->scroll_animating?p->scroll_target:p->scroll_pixels,max=(p->count>ROWS?p->count-ROWS:0)*ROW_STEP;
 double target=fmax(0.,fmin(max,base+fmax(-120.,fmin(120.,axis))*4.));if(target==base)return false;
 p->scroll_from=p->scroll_pixels;p->scroll_target=target;p->scroll_since=now;p->scroll_animating=true;p->scrolling=true;p->reordering=false;p->pressed=false;p->clear_armed=false;return true;
}
static int row_at(const struct clip_panel *p,int x,int y){
 int32_t rows[PAINT_ROWS];for(int i=0;i<p->slot_count;i++)rows[i]=p->slots[i].y;
 return sangui_clip_policy_row_at(p->width,x,y,rows,p->slot_count);
}
bool clip_target_equal(struct clip_target a,struct clip_target b){return a.action==b.action&&a.id==b.id;}
struct clip_target clip_panel_hit(const struct clip_panel *p,int x,int y,uint64_t now){
 if(!p)return (struct clip_target){0};
 uint64_t ids[PAINT_ROWS];int32_t rows[PAINT_ROWS],pins[PAINT_ROWS];int n=p->slot_count;
 for(int i=0;i<n;i++){ids[i]=p->slots[i].id;rows[i]=p->slots[i].y;pins[i]=p->slots[i].pinned;}
 int moving=p->scrolling||p->scroll_animating||(p->reordering&&p->motion&&p->order_motion&&sangui_clip_policy_motion_due(now,p->order_since,p->order_ms));
 int action=sangui_clip_policy_hit(p->width,x,y,p->history->enabled,p->history->count!=0,moving,ids,n,rows,n,pins,n,p->hot_id,clip_panel_selected_id(p));
 uint64_t id=action>=100&&action%100<n?ids[action%100]:0;
 if(action>=100&&action<200&&!p->fixture&&!clip_wayland_available(p->wayland))action=0;
 return (struct clip_target){action,id};
}
bool clip_panel_pointer(struct clip_panel *p,int x,int y,bool inside,bool pressed,uint64_t now,bool motion){
 if(!p)return false;
 int r=inside?row_at(p,x,y):-1;uint64_t id=r>=0?p->slots[r].id:0;
 bool changed=id!=p->hot_id||pressed!=p->pressed||inside!=p->inside;
 if(id!=p->hot_id){p->previous_hot=motion&&p->hover_motion?p->hot_id:id;p->hot_id=id;p->hover_since=now;}
 p->inside=inside;p->px=x;p->py=y;p->motion=motion;
 struct clip_target target=inside?clip_panel_hit(p,x,y,now):(struct clip_target){0};
 if(!clip_target_equal(target,p->hot)){p->previous_target=motion&&p->hover_motion?p->hot:target;p->hot=target;p->target_since=now;changed=true;}
 if(pressed!=p->pressed){p->press_since=now;p->pressed=pressed;if(pressed)p->down=target;}
 return changed;
}
int clip_panel_action_target(struct clip_panel *p,struct clip_target target,uint64_t now){
 int action=target.action;
 refresh(p);
 if(action!=2&&p->clear_armed)p->clear_armed=false;
 int index=-1;if(action>=100&&target.id)for(int i=0;i<p->count;i++)if(p->ids[i]==target.id){index=i;break;}
 const struct clip_item *item=index>=0?clip_get(p->history,target.id):NULL;
 int plan=sangui_clip_policy_action(action,p->history->enabled,p->history->count!=0,p->clear_armed,item!=NULL);
 if(plan==1)return 2;
 if(plan==2)return -1;
 if(plan==3){p->clear_armed=true;return 4;}
 if(plan==4){
   if(p->wayland)clip_wayland_clear(p->wayland);else clip_clear(p->history);
   thumb_clear(p);clip_panel_clear_query(p);return 1;
 }
 if(plan==5)return 3;
 if(plan==6)return !clip_wayland_available(p->wayland)?1:clip_wayland_restore(p->wayland,clip_panel_selected_id(p),now)?-1:0;
 if(index<0||!p->history->enabled)return 0;
 p->selected=index;
 if(plan==7)return !clip_wayland_available(p->wayland)?1:clip_wayland_restore(p->wayland,target.id,now)?-1:0;
 if(plan==8){if(!clip_pin(p->history,target.id,now))return 0;refresh(p);return 1;}
 if(plan==9){if(!clip_delete(p->history,target.id))return 0;refresh(p);return 1;}
 return 0;
}
int clip_panel_action(struct clip_panel *p,int action,uint64_t now){
 int row=action%100+p->offset;
 return clip_panel_action_target(p,(struct clip_target){action,action>=100&&row<p->count?p->ids[row]:0},now);
}
static struct clip_panel *ptr(uint64_t h){return (void*)(uintptr_t)h;}
static void rgb(cairo_t *c,uint32_t v){cairo_set_source_rgb(c,((v>>16)&255)/255.,((v>>8)&255)/255.,(v&255)/255.);}
static void round_path(cairo_t *c,double x,double y,double w,double h,double r){
 if(r>w/2)r=w/2;if(r>h/2)r=h/2;cairo_new_sub_path(c);
 if(r<=0){cairo_rectangle(c,x,y,w,h);return;}
 cairo_arc(c,x+w-r,y+r,r,-1.57079632679,0);cairo_arc(c,x+w-r,y+h-r,r,0,1.57079632679);
 cairo_arc(c,x+r,y+h-r,r,1.57079632679,3.14159265359);cairo_arc(c,x+r,y+r,r,3.14159265359,4.71238898038);cairo_close_path(c);
}
static void fill(struct clip_panel *p,double x,double y,double w,double h,double r,uint32_t color){
 if(w<=0||h<=0)return;rgb(p->cr,color);round_path(p->cr,x,y,w,h,r);cairo_fill(p->cr);
}
static void outline(struct clip_panel *p,double x,double y,double w,double h,double r,uint32_t color){
 if(w<=1||h<=1)return;rgb(p->cr,color);cairo_set_line_width(p->cr,1);round_path(p->cr,x+.5,y+.5,w-1,h-1,r);cairo_stroke(p->cr);
}
static void text(struct clip_panel *p,const char *s,int x,int y,int w,int h,int size,int role,bool bold){
 if(w<=0||h<=0||role<0||role>6||!s)return;cairo_t *c=p->cr;
 cairo_save(c);cairo_rectangle(c,x,y,w,h);cairo_clip(c);cairo_select_font_face(c,"sans-serif",CAIRO_FONT_SLANT_NORMAL,bold?CAIRO_FONT_WEIGHT_BOLD:CAIRO_FONT_WEIGHT_NORMAL);cairo_set_font_size(c,size);
 char shortened[256]={0};const char *shown=s;cairo_text_extents_t metrics;cairo_text_extents(c,s,&metrics);
 if(metrics.x_advance>w){
   size_t n=strlen(s);if(n>252)n=252;
   while(n&&((unsigned char)s[n]&0xc0)==0x80)n--;
   memcpy(shortened,s,n);
   do{
     if(n){n--;while(n&&((unsigned char)shortened[n]&0xc0)==0x80)n--;}
     memcpy(shortened+n,"…",4);cairo_text_extents(c,shortened,&metrics);
   }while(n&&metrics.x_advance>w);
   shown=metrics.x_advance<=w?shortened:"";
 }
 cairo_font_extents_t e;cairo_font_extents(c,&e);rgb(c,p->roles[role]);cairo_move_to(c,x,y+(h-e.ascent-e.descent)/2+e.ascent);cairo_show_text(c,shown);cairo_new_path(c);cairo_restore(c);clip_wipe(shortened,sizeof shortened);
}
extern int semantic_live_draw(cairo_t*,const char*,double,double,int,uint32_t) __attribute__((weak));
static void icon(struct clip_panel *p,int x,int y,int kind,uint32_t ink,double alpha){
 const char*roles[]={NULL,"search","pin","close","camera","text","trash","settings","unpin"};
 if(semantic_live_draw&&kind>0&&kind<(int)(sizeof roles/sizeof *roles)){
   if(alpha<1)cairo_push_group(p->cr);int ok=semantic_live_draw(p->cr,roles[kind],x,y,16,ink);
   if(alpha<1){cairo_pop_group_to_source(p->cr);cairo_paint_with_alpha(p->cr,alpha);}if(ok)return;
 }
 cairo_t *c=p->cr;cairo_save(c);cairo_translate(c,x,y);cairo_new_path(c);cairo_set_source_rgba(c,((ink>>16)&255)/255.,((ink>>8)&255)/255.,(ink&255)/255.,alpha);cairo_set_line_width(c,1.5);cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);cairo_set_line_join(c,CAIRO_LINE_JOIN_ROUND);
 if(kind==1){cairo_arc(c,6.6,6.6,4.7,0,6.283);cairo_move_to(c,10,10);cairo_line_to(c,14.5,14.5);}
 else if(kind==2||kind==8){cairo_move_to(c,5,2);cairo_line_to(c,11,2);cairo_line_to(c,10,8);cairo_line_to(c,13,11);cairo_line_to(c,3,11);cairo_line_to(c,6,8);cairo_close_path(c);if(kind==8)cairo_fill(c);cairo_move_to(c,8,11);cairo_line_to(c,8,15.5);}
 else if(kind==3){cairo_move_to(c,4.5,4.5);cairo_line_to(c,11.5,11.5);cairo_move_to(c,11.5,4.5);cairo_line_to(c,4.5,11.5);}
 else if(kind==4){cairo_rectangle(c,1.8,2.5,12.4,11);cairo_move_to(c,3,11);cairo_line_to(c,6.5,7.5);cairo_line_to(c,10,10.5);cairo_line_to(c,13,7.5);}
 else if(kind==6){cairo_rectangle(c,4,5,8,9);cairo_move_to(c,2,4);cairo_line_to(c,14,4);cairo_move_to(c,6,2);cairo_line_to(c,10,2);cairo_move_to(c,7,7);cairo_line_to(c,7,12);cairo_move_to(c,9,7);cairo_line_to(c,9,12);}
 else if(kind==7){cairo_arc(c,8,8,4.4,0,6.283);for(int i=0;i<8;i++){double a=i*.785398; cairo_move_to(c,8+5*cos(a),8+5*sin(a));cairo_line_to(c,8+7*cos(a),8+7*sin(a));}}
 else {cairo_rectangle(c,3,1.5,10,13);cairo_move_to(c,5,5);cairo_line_to(c,11,5);cairo_move_to(c,5,8);cairo_line_to(c,10,8);}
 cairo_stroke(c);cairo_restore(c);
}
static bool image(struct clip_panel *p,const struct clip_item *i,int x,int y){
 struct thumb_entry *entry=thumb_find(p,i->id);if(!entry||!entry->surface)return false;
 cairo_save(p->cr);cairo_translate(p->cr,x,y);cairo_scale(p->cr,.4,.4);cairo_set_source_surface(p->cr,entry->surface,0,0);cairo_paint(p->cr);cairo_restore(p->cr);return true;
}
static void snippet(const struct clip_item *i,char out[160]){
 size_t n=i->size<150?i->size:150;while(n<i->size&&n&&(i->data[n]&0xc0)==0x80)n--;
 for(size_t j=0;j<n;j++){unsigned char c=i->data[j];out[j]=(c<32||c==127)?' ':(char)c;}out[n]=0;
}
struct fixture_png {unsigned char data[4096];size_t n;};
static cairo_status_t fixture_write(void *d,const unsigned char *b,unsigned int n){
 struct fixture_png *p=d;if(n>sizeof p->data-p->n)return CAIRO_STATUS_WRITE_ERROR;memcpy(p->data+p->n,b,n);p->n+=n;return CAIRO_STATUS_SUCCESS;
}
static void fixture_image(struct clip_history *h){
 struct fixture_png p={0};
 cairo_surface_t *s=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,64,48);cairo_t *c=cairo_create(s);
 rgb(c,0x263344);cairo_paint(c);rgb(c,0xe87979);cairo_arc(c,44,13,7,0,6.283);cairo_fill(c);
 rgb(c,0x536b78);cairo_move_to(c,0,46);cairo_line_to(c,24,16);cairo_line_to(c,52,48);cairo_close_path(c);cairo_fill(c);
 if(cairo_surface_write_to_png_stream(s,fixture_write,&p)==CAIRO_STATUS_SUCCESS)clip_add(h,CLIP_PNG,p.data,p.n,102);
 cairo_destroy(c);wipe_surface(s);clip_wipe(&p,sizeof p);
}
uint64_t sangui_clip_preview_sized(int32_t populated,int32_t width,int32_t scale){
 if(width<220||width>720||scale<1||scale>3)return 0;
 struct clip_history *h=calloc(1,sizeof *h);if(!h)return 0;clip_enable(h,populated!=0);
 const char *samples[]={"Build complete • 12 tests passed","https://example.org/design-notes","git status --short","A small detail is worth getting right."};
 if(populated){for(int i=3;i>=0;i--){if(i==1)fixture_image(h);clip_add(h,CLIP_TEXT,samples[i],strlen(samples[i]),100+(unsigned)i);}if(h->count>1)clip_pin(h,h->items[1].id,105);}
 uint32_t roles[]={0x17181c,0x22242a,0xe9ebef,0xa2a5af,0xe87979,0x373a43,0x30333a};
 struct clip_panel *p=clip_panel_open(h,NULL,roles);if(!p){clip_clear(h);free(h);return 0;}
 p->fixture=true;p->width=width;
 p->surface=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,width*scale,300*scale);p->cr=cairo_create(p->surface);cairo_scale(p->cr,scale,scale);
 clip_panel_begin(p,p->cr);if(p->slot_count>1){p->hot_id=p->slots[1].id;p->previous_hot=p->hot_id;}
 return (uintptr_t)p;
}
uint64_t sangui_clip_preview_mode(int32_t populated){return sangui_clip_preview_sized(populated,320,1);}
uint64_t sangui_clip_preview(void){return sangui_clip_preview_mode(1);}
int32_t sangui_clip_paint_frame(uint64_t h,int32_t w,int32_t *flags,uint64_t nf,uint64_t *ids,uint64_t ni,uint64_t *times,uint64_t nt,uint32_t *colors,uint64_t nc){
 struct clip_panel *p=ptr(h);if(!p||!p->cr||!flags||nf<17||!ids||ni<5||!times||nt<7||!colors||nc<7||w<24)return 0;
 p->width=w;const struct clip_item *hot=clip_get(p->history,p->hot.id);
 int32_t f[17]={p->history->enabled,p->history->count!=0,p->external_entry,*p->query!=0,p->fixture||clip_wayland_available(p->wayland),p->clear_armed,p->hot.action,hot&&hot->pinned,clip_panel_visible(p),p->motion,p->hover_motion,p->reordering,p->pressed,p->previous_target.action,p->down.action,(p->count<<8)|p->offset,(int)floor(p->scroll_pixels+.5)};
 uint64_t i[5]={p->hot_id,p->previous_hot,p->hot.id,p->previous_target.id,p->down.id},t[7]={p->now,p->hover_since,p->target_since,p->press_since,p->order_since,p->hover_ms,p->order_ms};
 memcpy(flags,f,sizeof f);memcpy(ids,i,sizeof i);memcpy(times,t,sizeof t);memcpy(colors,p->roles,sizeof p->roles);return 1;
}
static const struct clip_item *paint_item(struct clip_panel *p,int row){int index=p->offset+row;return row>=0&&row<p->slot_count&&index>=0&&index<p->count?clip_get(p->history,p->ids[index]):NULL;}
int32_t sangui_clip_paint_row_state(uint64_t h,int32_t row,int32_t *data,uint64_t n,uint64_t *identity,uint64_t m){
 struct clip_panel *p=ptr(h);if(!p||!data||n<5||!identity||m<2)return 0;const struct clip_item *i=paint_item(p,row);if(!i)return 0;
 data[0]=i->kind;data[1]=i->pinned;data[2]=p->offset+row==p->selected;data[3]=p->slots[row].from_y;data[4]=ROW_Y+row*ROW_STEP-p->scroll_phase;identity[0]=i->id;identity[1]=i->size;return 1;
}
void sangui_clip_paint_row_commit(uint64_t h,int32_t row,uint64_t id,int32_t y){
 struct clip_panel *p=ptr(h);const struct clip_item *i=p?paint_item(p,row):NULL;if(!i||i->id!=id)return;
 p->slots[row].y=y;p->slots[row].image=i->kind==CLIP_PNG;p->slots[row].pinned=i->pinned;
}
void sangui_clip_paint_fill(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t ht,int32_t r,uint32_t c){fill(ptr(h),x,y,w,ht,r,c);}
void sangui_clip_paint_outline(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t ht,int32_t r,uint32_t c){outline(ptr(h),x,y,w,ht,r,c);}
void sangui_clip_text(uint64_t h,const unsigned char *s,size_t n,int32_t x,int32_t y,int32_t w,int32_t ht,int32_t size,int32_t role,int32_t bold){
 char b[256];if(n>=sizeof b)n=sizeof b-1;memcpy(b,s,n);b[n]=0;text(ptr(h),b,x,y,w,ht,size,role,bold!=0);clip_wipe(b,sizeof b);
}
void sangui_clip_paint_query(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t ht,int32_t size,int32_t role){struct clip_panel *p=ptr(h);if(p&&p->history->enabled&&!p->external_entry)text(p,p->query,x,y,w,ht,size,role,false);}
void sangui_clip_paint_payload(uint64_t h,int32_t row,uint64_t id,int32_t x,int32_t y,int32_t w,int32_t ht,int32_t size,int32_t role){
 struct clip_panel *p=ptr(h);const struct clip_item *i=p?paint_item(p,row):NULL;if(!i||i->id!=id||i->kind!=CLIP_TEXT)return;
 char line[160]={0};snippet(i,line);text(p,line,x,y,w,ht,size,role,false);clip_wipe(line,sizeof line);
}
void sangui_clip_paint_icon(uint64_t h,int32_t x,int32_t y,int32_t kind,uint32_t ink,double alpha){icon(ptr(h),x,y,kind,ink,alpha);}
int32_t sangui_clip_paint_image(uint64_t h,uint64_t id,int32_t x,int32_t y){struct clip_panel *p=ptr(h);const struct clip_item *i=p?clip_get(p->history,id):NULL;return i&&i->kind==CLIP_PNG&&image(p,i,x,y);}
void sangui_clip_paint_clip(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t ht){struct clip_panel*p=ptr(h);cairo_save(p->cr);cairo_rectangle(p->cr,x,y,w,ht);cairo_clip(p->cr);}
void sangui_clip_paint_restore(uint64_t h){cairo_restore(ptr(h)->cr);}
int32_t sangui_clip_save(uint64_t h,const unsigned char *s,size_t n){
 struct clip_panel *p=ptr(h);char path[1024];if(!p->fixture||!n||n>=sizeof path||memchr(s,0,n))return -1;memcpy(path,s,n);path[n]=0;return cairo_surface_write_to_png(p->surface,path)==CAIRO_STATUS_SUCCESS?0:-1;
}
void sangui_clip_close(uint64_t h){clip_panel_close(ptr(h));}
