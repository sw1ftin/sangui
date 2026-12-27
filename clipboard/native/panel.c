#include "panel.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
struct clip_panel {
 struct clip_history *history;struct clip_wayland *wayland;cairo_t *cr;cairo_surface_t *surface;
 uint32_t roles[7];uint64_t ids[CLIP_MAX_ENTRIES];int count,selected,offset;
 char query[96];bool fixture,external_entry;uint64_t preview;
};
static bool matches(const struct clip_item *p,const char *q){
 if(!*q)return true;
 const unsigned char *b=p->data;size_t n=p->size,k=strlen(q);
 if(p->kind==CLIP_PNG){b=(const unsigned char*)"image png";n=9;}
 if(k>n)return false;
 for(size_t i=0;i<=n-k;i++){size_t j=0;while(j<k&&tolower(b[i+j])==tolower((unsigned char)q[j]))j++;if(j==k)return true;}return false;
}
static void refresh(struct clip_panel *p){
 uint64_t active=p->selected<p->count?p->ids[p->selected]:0;p->count=0;
 for(size_t i=0;i<p->history->count;i++)if(matches(&p->history->items[i],p->query))p->ids[p->count++]=p->history->items[i].id;
 if(p->selected>=p->count)p->selected=p->count?p->count-1:0;
 for(int i=0;i<p->count;i++)if(p->ids[i]==active){p->selected=i;break;}
 if(p->selected<p->offset)p->offset=p->selected;
 if(p->selected>=p->offset+5)p->offset=p->selected-4;
}
struct clip_panel *clip_panel_open(struct clip_history *h,struct clip_wayland *w,const uint32_t roles[7]){
 if(!h||!roles)return NULL;struct clip_panel *p=calloc(1,sizeof *p);if(!p)return NULL;p->history=h;p->wayland=w;memcpy(p->roles,roles,sizeof p->roles);refresh(p);return p;
}
void clip_panel_close(struct clip_panel *p){if(!p)return;if(p->fixture){cairo_destroy(p->cr);cairo_surface_destroy(p->surface);clip_clear(p->history);free(p->history);}clip_wipe(p->query,sizeof p->query);free(p);}
void clip_panel_rebind(struct clip_panel *p,struct clip_wayland *w,const uint32_t roles[7],bool external_entry){
 p->wayland=w;memcpy(p->roles,roles,sizeof p->roles);p->external_entry=external_entry;
}
int clip_panel_visible(struct clip_panel *p){int n=p->count-p->offset;return n>5?5:n<0?0:n;}
void clip_panel_begin(struct clip_panel *p,cairo_t *cr){p->cr=cr;refresh(p);}
void clip_panel_query(struct clip_panel *p,const char *s,size_t n){
 clip_wipe(p->query,sizeof p->query);if(n>=sizeof p->query)n=sizeof p->query-1;if(s&&n){while(n&&!clip_text_valid((const unsigned char*)s,n))n--;if(n)memcpy(p->query,s,n);}p->selected=p->offset=0;p->preview=0;refresh(p);
}
void clip_panel_clear_query(struct clip_panel *p){clip_panel_query(p,NULL,0);}
int clip_panel_count(struct clip_panel *p){refresh(p);return p->count;}
int clip_panel_selected(struct clip_panel *p){return p->selected;}
void clip_panel_select(struct clip_panel *p,int index){if(index>=0&&index<p->count){p->selected=index;refresh(p);}}
int clip_panel_action(struct clip_panel *p,int action,uint64_t now){
 refresh(p);
 if(action==1)return 2; /* request opt-in/settings action from shell */
 if(action==2){if(p->wayland)clip_wayland_clear(p->wayland);else clip_clear(p->history);p->preview=0;clip_panel_clear_query(p);return 1;}
 if(action==3)return 3; /* focus existing native search entry */
 if(action==4)return -1; /* escape */
 if(action==5)return clip_wayland_restore(p->wayland,p->count?p->ids[p->selected]:0,now)?-1:0;
 int group=action/100,row=action%100+p->offset;
 if(row<0||row>=p->count||action<100)return 0;
 uint64_t id=p->ids[row];p->selected=row;
 if(group==1)return clip_wayland_restore(p->wayland,id,now)?-1:0;
 if(group==2){clip_pin(p->history,id);return 1;}
 if(group==3){clip_delete(p->history,id);if(p->preview==id)p->preview=0;refresh(p);return 1;}
 if(group==4){const struct clip_item *i=clip_get(p->history,id);if(!i)return 0;if(i->kind==CLIP_TEXT)return clip_wayland_restore(p->wayland,id,now)?-1:0;p->preview=p->preview==id?0:id;return 1;}return 0;
}
static struct clip_panel *ptr(uint64_t h){return (void*)(uintptr_t)h;}
static void rgb(cairo_t *c,uint32_t v){cairo_set_source_rgb(c,((v>>16)&255)/255.,((v>>8)&255)/255.,(v&255)/255.);}
static void rect(struct clip_panel *p,int x,int y,int w,int h,int role){
 if(w<=0||h<=0||role<0||role>6)return;rgb(p->cr,p->roles[role]);cairo_rectangle(p->cr,x,y,w,h);cairo_fill(p->cr);
}
static void text(struct clip_panel *p,const char *s,int x,int y,int w,int h,int size,int role,bool bold){
 if(w<=0||h<=0||role<0||role>6||!s)return;cairo_t *c=p->cr;
 cairo_save(c);cairo_rectangle(c,x,y,w,h);cairo_clip(c);cairo_select_font_face(c,"sans-serif",CAIRO_FONT_SLANT_NORMAL,bold?CAIRO_FONT_WEIGHT_BOLD:CAIRO_FONT_WEIGHT_NORMAL);cairo_set_font_size(c,size);
 cairo_font_extents_t e;cairo_font_extents(c,&e);rgb(c,p->roles[role]);cairo_move_to(c,x,y+(h-e.ascent-e.descent)/2+e.ascent);cairo_show_text(c,s);cairo_restore(c);
}
static void icon(struct clip_panel *p,int x,int y,int kind,int role){
 cairo_t *c=p->cr;cairo_save(c);cairo_translate(c,x,y);rgb(c,p->roles[role]);cairo_set_line_width(c,1.5);cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);cairo_set_line_join(c,CAIRO_LINE_JOIN_ROUND);
 if(kind==1){cairo_arc(c,7,7,5,0,6.283);cairo_move_to(c,11,11);cairo_line_to(c,15,15);}
 else if(kind==2){cairo_move_to(c,5,3);cairo_line_to(c,11,3);cairo_line_to(c,10,9);cairo_line_to(c,13,12);cairo_line_to(c,3,12);cairo_line_to(c,6,9);cairo_close_path(c);cairo_move_to(c,8,12);cairo_line_to(c,8,17);}
 else if(kind==3){cairo_move_to(c,4,4);cairo_line_to(c,12,12);cairo_move_to(c,12,4);cairo_line_to(c,4,12);}
 else if(kind==4){cairo_rectangle(c,2,3,12,10);cairo_move_to(c,3,11);cairo_line_to(c,7,7);cairo_line_to(c,10,10);cairo_line_to(c,13,8);}
 else {cairo_rectangle(c,3,2,10,14);cairo_move_to(c,5,6);cairo_line_to(c,11,6);cairo_move_to(c,5,9);cairo_line_to(c,10,9);}
 cairo_stroke(c);cairo_restore(c);
}
struct png_reader {const unsigned char *b;size_t n;};
static cairo_status_t png_read(void *d,unsigned char *out,unsigned int len){struct png_reader *r=d;if(len>r->n)return CAIRO_STATUS_READ_ERROR;memcpy(out,r->b,len);r->b+=len;r->n-=len;return CAIRO_STATUS_SUCCESS;}
static uint32_t be32(const unsigned char *b){return (uint32_t)b[0]<<24|(uint32_t)b[1]<<16|(uint32_t)b[2]<<8|b[3];}
static void image(struct clip_panel *p,const struct clip_item *i,int x,int y){
 if(i->size<24||memcmp(i->data+12,"IHDR",4))return;
 uint32_t w=be32(i->data+16),h=be32(i->data+20);if(!w||!h||w>2048||h>2048)return;
 struct png_reader r={i->data,i->size};cairo_surface_t *s=cairo_image_surface_create_from_png_stream(png_read,&r);
 if(cairo_surface_status(s)==CAIRO_STATUS_SUCCESS){double scale=40.0/(w>h?w:h);cairo_save(p->cr);cairo_translate(p->cr,x,y);cairo_scale(p->cr,scale,scale);cairo_set_source_surface(p->cr,s,0,0);cairo_paint(p->cr);cairo_restore(p->cr);}
 cairo_surface_destroy(s);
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
 cairo_destroy(c);cairo_surface_destroy(s);clip_wipe(&p,sizeof p);
}
uint64_t sangui_clip_preview_mode(int32_t populated){
 struct clip_history *h=calloc(1,sizeof *h);if(!h)return 0;clip_enable(h,populated!=0);
 const char *samples[]={"Build complete • 12 tests passed","https://example.org/design-notes","git status --short","A small detail is worth getting right."};
 for(int i=3;i>=0;i--){if(i==1)fixture_image(h);clip_add(h,CLIP_TEXT,samples[i],strlen(samples[i]),100+(unsigned)i);}
 if(h->count>1)clip_pin(h,h->items[1].id);
 uint32_t roles[]={0x17181c,0x22242a,0xe9ebef,0xa2a5af,0xe87979,0x373a43,0x30333a};
 struct clip_panel *p=clip_panel_open(h,NULL,roles);if(!p){clip_clear(h);free(h);return 0;}
 p->fixture=true;for(size_t n=0;n<h->count;n++)if(h->items[n].kind==CLIP_PNG)p->preview=h->items[n].id;p->surface=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,360,404);p->cr=cairo_create(p->surface);return (uintptr_t)p;
}
uint64_t sangui_clip_preview(void){return sangui_clip_preview_mode(1);}
int32_t sangui_clip_count(uint64_t h){return clip_panel_count(ptr(h));}
int32_t sangui_clip_selected(uint64_t h){return clip_panel_selected(ptr(h));}
void sangui_clip_rect(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t ht,int32_t role){rect(ptr(h),x,y,w,ht,role);}
void sangui_clip_text(uint64_t h,const unsigned char *s,size_t n,int32_t x,int32_t y,int32_t w,int32_t ht,int32_t size,int32_t role,int32_t bold){
 char b[256];if(n>=sizeof b)n=sizeof b-1;memcpy(b,s,n);b[n]=0;text(ptr(h),b,x,y,w,ht,size,role,bold!=0);clip_wipe(b,sizeof b);
}
void sangui_clip_search(uint64_t h,int32_t w){struct clip_panel *p=ptr(h);rect(p,12,52,w-24,36,1);icon(p,23,61,1,3);if(!p->external_entry)text(p,*p->query?p->query:"Search history",47,52,w-66,36,13,*p->query?2:3,false);}
void sangui_clip_status(uint64_t h,int32_t w){
 struct clip_panel *p=ptr(h);const char *s=!p->history->enabled?"Disabled · Open settings here":(p->fixture||clip_wayland_available(p->wayland)?"RAM only · 30 min":"Data-control unavailable");
 text(p,s,14,30,w-94,17,11,3,false);
}
void sangui_clip_row(uint64_t h,int32_t row,int32_t y,int32_t w){
 struct clip_panel *p=ptr(h);int index=p->offset+row;if(index>=p->count)return;
 const struct clip_item *i=clip_get(p->history,p->ids[index]);if(!i)return;
 rect(p,12,y,w-24,48,index==p->selected?6:1);
 if(i->kind==CLIP_PNG&&p->preview==i->id)image(p,i,20,y+4);else icon(p,22,y+15,i->kind==CLIP_PNG?4:5,3);
 char line[160]={0};if(i->kind==CLIP_TEXT)snippet(i,line);else snprintf(line,sizeof line,"PNG image");
 int tx=i->kind==CLIP_PNG&&p->preview==i->id?68:48;text(p,line,tx,y+2,w-102-tx,25,13,2,false);clip_wipe(line,sizeof line);
 char meta[80];snprintf(meta,sizeof meta,"%s · %zu %s%s",i->kind==CLIP_TEXT?"Text":"Image",i->size>=1024?i->size/1024:i->size,i->size>=1024?"KiB":"B",i->pinned?" · Pinned":"");
 text(p,meta,tx,y+27,w-102-tx,17,11,3,false);
 if(i->kind==CLIP_PNG)icon(p,w-87,y+15,4,p->preview==i->id?4:3);
 icon(p,w-59,y+15,2,i->pinned?4:3);icon(p,w-31,y+15,3,3);
}
int32_t sangui_clip_save(uint64_t h,const unsigned char *s,size_t n){
 struct clip_panel *p=ptr(h);char path[1024];if(!p->fixture||!n||n>=sizeof path||memchr(s,0,n))return -1;memcpy(path,s,n);path[n]=0;return cairo_surface_write_to_png(p->surface,path)==CAIRO_STATUS_SUCCESS?0:-1;
}
void sangui_clip_close(uint64_t h){clip_panel_close(ptr(h));}
