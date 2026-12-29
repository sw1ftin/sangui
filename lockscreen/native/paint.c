#define _GNU_SOURCE
#include <cairo/cairo.h>
#include <glib.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include "../../native/config.h"
#include "../../native/wallpaper.h"

#include "paint.h"
#include "profile.h"
static char *wall,*primary_output;
// Only static, fully opaque wallpaper pixels are cached, never UI or secrets.
struct background_cache {cairo_surface_t *image;int w,h,s,photo;uint64_t used;size_t bytes;};
static struct background_cache backgrounds[4];
static uint64_t background_clock,background_generation=1;
static size_t background_bytes;
#define BACKGROUND_LIMIT ((size_t)128*1024*1024)
static void background_drop(struct background_cache *b){if(b->image){cairo_surface_destroy(b->image);background_bytes-=b->bytes;}memset(b,0,sizeof *b);}
static void background_clear(void){for(size_t i=0;i<4;i++)background_drop(&backgrounds[i]);background_clock=0;if(!++background_generation)background_generation=1;}
static int conf[14]; // indices 0..7 visual settings; 9 keyboard layout
extern int32_t pulse_lock_preview_valid(int32_t,int32_t,int32_t);
extern int32_t pulse_lock_blur_size(int32_t,int32_t);
extern int32_t pulse_lock_blur_rgb24(uint32_t*,uint64_t,uint32_t*,uint64_t,int32_t,int32_t,int32_t);
void pulse_lock_config_open(void){
 background_clear();cfg_load();
 conf[0]=cfg_lock_setting(0);conf[1]=cfg_lock_setting(1);conf[2]=cfg_lock_setting(2);conf[3]=!cfg_lock_setting(3);
 conf[4]=cfg_lock_setting(4);conf[5]=cfg_lock_setting(5);conf[6]=cfg_motion()&&cfg_lock_setting(6);conf[7]=conf[6]?cfg_lock_setting(7):0;
 conf[9]=cfg_lock_setting(9);conf[10]=cfg_lock_setting(10);conf[11]=cfg_lock_setting(11);conf[12]=cfg_lock_setting(12);conf[13]=cfg_lock_setting(13);primary_output=cfg_panel_primary();
 wall=cfg_wallpaper_path();pulse_lock_profile_open();
}
void pulse_lock_config_close(void){background_clear();pulse_lock_profile_close();g_clear_pointer(&wall,g_free);g_clear_pointer(&primary_output,g_free);wallpaper_clear();cfg_close();}
int pulse_lock_setting(int i){return i>=0&&i<14?conf[i]:0;}
const char *pulse_lock_primary_output(void){return primary_output?primary_output:"";}
uint32_t pulse_lock_color(int i){return i>=0&&i<10?cfg_color(i):0;}
int pulse_lock_samples(uint32_t *p,uint64_t n){return cfg_auto_palette()?wallpaper_samples(wall,p,n):0;}
void pulse_lock_set_palette(const uint32_t*p,uint64_t n){if(n==8){background_clear();cfg_set_palette(p,8); }}
static void rgb(cairo_t*c,uint32_t color){cairo_set_source_rgb(c,((color>>16)&255)/255.,((color>>8)&255)/255.,(color&255)/255.);}
static void rounded(cairo_t*c,double x,double y,double w,double h,double r){r=fmin(r,fmin(w,h)/2);cairo_new_sub_path(c);cairo_arc(c,x+w-r,y+r,r,-M_PI/2,0);cairo_arc(c,x+w-r,y+h-r,r,0,M_PI/2);cairo_arc(c,x+r,y+h-r,r,M_PI/2,M_PI);cairo_arc(c,x+r,y+r,r,M_PI,3*M_PI/2);cairo_close_path(c);}
static Canvas *canvas(uint64_t h){return (Canvas *)(uintptr_t)h;}
static uint64_t canvas_open(int w,int h,int scale,unsigned char*memory,int stride){
 if(!pulse_lock_preview_valid(w,h,scale))return 0;
 Canvas *p=calloc(1,sizeof *p);if(!p)return 0;p->w=w;p->h=h;p->s=scale;
 p->image=memory?cairo_image_surface_create_for_data(memory,CAIRO_FORMAT_RGB24,w*scale,h*scale,stride):cairo_image_surface_create(CAIRO_FORMAT_RGB24,w*scale,h*scale);if(cairo_surface_status(p->image)!=CAIRO_STATUS_SUCCESS){cairo_surface_destroy(p->image);free(p);return 0;}
 p->cr=cairo_create(p->image);if(cairo_status(p->cr)!=CAIRO_STATUS_SUCCESS){cairo_destroy(p->cr);cairo_surface_destroy(p->image);free(p);return 0;}cairo_scale(p->cr,scale,scale);return (uint64_t)(uintptr_t)p;
}
uint64_t pulse_lock_preview(int w,int h,int scale){return canvas_open(w,h,scale,NULL,0);}
uint64_t pulse_lock_mapped_canvas(int w,int h,int scale,unsigned char*memory,int stride){if(!memory)return 0;return canvas_open(w,h,scale,memory,stride);}
void pulse_lock_close(uint64_t handle){Canvas*p=canvas(handle);if(p){cairo_destroy(p->cr);cairo_surface_destroy(p->image);free(p);}}
int pulse_lock_width(uint64_t h){return canvas(h)->w;}int pulse_lock_height(uint64_t h){return canvas(h)->h;}
int pulse_lock_save(uint64_t h,const uint8_t*p,uint64_t n){if(!n||n>=PATH_MAX||memchr(p,0,n))return -1;char path[PATH_MAX];memcpy(path,p,n);path[n]=0;return cairo_surface_write_to_png(canvas(h)->image,path)==CAIRO_STATUS_SUCCESS?0:-1;}
// Only blur the selected wallpaper rendered into a low resolution CPU image, never desktop pixels.
static int soft_wallpaper(Canvas*p){
 int radius=conf[5];if(!radius){cairo_save(p->cr);cairo_scale(p->cr,1.0/p->s,1.0/p->s);int ok=wallpaper_draw(p->cr,wall,0,0,p->w*p->s,p->h*p->s,1);cairo_restore(p->cr);return ok;}
 int w=pulse_lock_blur_size(p->w,radius),h=pulse_lock_blur_size(p->h,radius);
 cairo_surface_t*s=cairo_image_surface_create(CAIRO_FORMAT_RGB24,w,h);if(cairo_surface_status(s)!=CAIRO_STATUS_SUCCESS){cairo_surface_destroy(s);return 0;}
 cairo_t*c=cairo_create(s);rgb(c,cfg_color(C_BG));cairo_paint(c);int ok=wallpaper_draw(c,wall,0,0,w,h,0);cairo_destroy(c);
 // A small 3x3 box filter at reduced resolution, repeated once: bounded cost, no GPU.
 if(ok){cairo_surface_flush(s);uint8_t *d=cairo_image_surface_get_data(s);int stride=cairo_image_surface_get_stride(s);size_t bytes=(size_t)stride*h;uint8_t*tmp=malloc(bytes);
   if(tmp){pulse_lock_blur_rgb24((uint32_t*)d,bytes/4,(uint32_t*)tmp,bytes/4,w,h,stride/4);free(tmp);cairo_surface_mark_dirty(s);}
   cairo_save(p->cr);cairo_scale(p->cr,(double)p->w/w,(double)p->h/h);cairo_set_source_surface(p->cr,s,0,0);cairo_pattern_set_filter(cairo_get_source(p->cr),CAIRO_FILTER_BILINEAR);cairo_paint(p->cr);cairo_restore(p->cr);
 }cairo_surface_destroy(s);return ok;
}
void pulse_lock_foreground(uint64_t h,int x,int y,int w,int ht){Canvas*p=canvas(h);int left=MAX(0,MIN(p->w,x)),top=MAX(0,MIN(p->h,y));int right=MAX(left,MIN(p->w,x+MAX(0,w))),bottom=MAX(top,MIN(p->h,y+MAX(0,ht)));p->foreground=(LockRect){left,top,right-left,bottom-top};}
static int draw_background(Canvas*p){rgb(p->cr,cfg_color(C_BG));cairo_paint(p->cr);if(!conf[3]||!wall||!soft_wallpaper(p))return 0;cairo_set_source_rgba(p->cr,0,0,0,conf[4]/100.);cairo_paint(p->cr);return 1;}
int pulse_lock_background(uint64_t h){
 Canvas*p=canvas(h);
 // No wallpaper means a solid fill is already cheap, and needs no cache.
 if(!conf[3]||!wall){
   cairo_save(p->cr);if(p->generation==background_generation&&!p->photo){LockRect r=p->previous;cairo_rectangle(p->cr,r.x,r.y,r.w,r.h);cairo_clip(p->cr);}
   int photo=draw_background(p);cairo_restore(p->cr);p->generation=background_generation;p->photo=photo;return photo;
 }
 for(size_t i=0;i<4;i++){struct background_cache *b=&backgrounds[i];if(b->image&&b->w==p->w&&b->h==p->h&&b->s==p->s){
   b->used=++background_clock;cairo_save(p->cr);
   // This released slot already contains the exact opaque background from
   // this configuration, outside the previous frame's conservative UI bounds.
   // Fresh, reconfigured or otherwise unmatched slots always paint fully.
   if(p->generation==background_generation&&p->photo==b->photo){LockRect r=p->previous;cairo_rectangle(p->cr,r.x,r.y,r.w,r.h);cairo_clip(p->cr);}
   cairo_scale(p->cr,1.0/p->s,1.0/p->s);cairo_set_operator(p->cr,CAIRO_OPERATOR_SOURCE);cairo_set_source_surface(p->cr,b->image,0,0);cairo_paint(p->cr);cairo_restore(p->cr);p->generation=background_generation;p->photo=b->photo;return b->photo;
 }}
 int photo=draw_background(p);p->generation=background_generation;p->photo=photo;if(!photo)return photo;
 size_t bytes=(size_t)cairo_image_surface_get_stride(p->image)*(size_t)p->h*(size_t)p->s;
 if(bytes>BACKGROUND_LIMIT)return photo;
 struct background_cache *slot=NULL;
 for(;;){struct background_cache*oldest=NULL;slot=NULL;for(size_t i=0;i<4;i++){struct background_cache*b=&backgrounds[i];if(!b->image){slot=b;continue;}if(!oldest||b->used<oldest->used)oldest=b;}
   if(slot&&bytes<=BACKGROUND_LIMIT-background_bytes)break;
   if(!oldest)return photo;
   background_drop(oldest);
 }
 cairo_surface_t*image=cairo_image_surface_create(CAIRO_FORMAT_RGB24,p->w*p->s,p->h*p->s);
 if(cairo_surface_status(image)!=CAIRO_STATUS_SUCCESS){cairo_surface_destroy(image);return photo;}
 cairo_surface_flush(p->image);cairo_surface_flush(image);
 memcpy(cairo_image_surface_get_data(image),cairo_image_surface_get_data(p->image),bytes);cairo_surface_mark_dirty(image);
 *slot=(struct background_cache){.image=image,.w=p->w,.h=p->h,.s=p->s,.photo=photo,.used=++background_clock,.bytes=bytes};background_bytes+=bytes;return photo;
}
void pulse_lock_text(uint64_t h,const uint8_t*t,uint64_t n,int x,int y,int w,int ht,int sz,int bold,uint32_t color,int align){
 if(!n||n>512||memchr(t,0,n)||w<=0||ht<=0)return;char b[513];memcpy(b,t,n);b[n]=0;if(!g_utf8_validate(b,n,NULL))return;
 cairo_t*c=canvas(h)->cr;cairo_save(c);cairo_rectangle(c,x,y,w,ht);cairo_clip(c);rgb(c,color);cairo_select_font_face(c,"sans-serif",CAIRO_FONT_SLANT_NORMAL,bold?CAIRO_FONT_WEIGHT_BOLD:CAIRO_FONT_WEIGHT_NORMAL);cairo_set_font_size(c,sz);cairo_text_extents_t e;cairo_text_extents(c,b,&e);
 double xx=align==1?x-e.x_bearing:align==2?x+w-e.width-e.x_bearing:x+(w-e.width)/2-e.x_bearing;
 cairo_move_to(c,xx,y+(ht-e.height)/2-e.y_bearing);cairo_show_text(c,b);cairo_restore(c);
}
void pulse_lock_field_box(uint64_t h,int x,int y,int w,int ht,uint32_t fill,uint32_t edge){
 cairo_t*c=canvas(h)->cr;rounded(c,x+.5,y+.5,w-1,ht-1,10);rgb(c,fill);cairo_fill_preserve(c);rgb(c,edge);cairo_set_line_width(c,1);cairo_stroke(c);
}
void pulse_lock_field_clip(uint64_t h,int x,int y,int w,int ht,uint32_t ink){cairo_t*c=canvas(h)->cr;cairo_save(c);cairo_rectangle(c,x,y,w,ht);cairo_clip(c);rgb(c,ink);}
void pulse_lock_field_dot(uint64_t h,int x,double y){cairo_t*c=canvas(h)->cr;cairo_arc(c,x,y,3.,0,2*M_PI);cairo_fill(c);}
void pulse_lock_field_unclip(uint64_t h){cairo_restore(canvas(h)->cr);}
void pulse_lock_field_arrow(uint64_t h,int xx,double yy,uint32_t ink){
 cairo_t*c=canvas(h)->cr;rgb(c,ink);cairo_set_line_width(c,1.5);cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);cairo_set_line_join(c,CAIRO_LINE_JOIN_ROUND);cairo_move_to(c,xx-6,yy);cairo_line_to(c,xx+5,yy);cairo_move_to(c,xx+1,yy-4);cairo_line_to(c,xx+5,yy);cairo_line_to(c,xx+1,yy+4);cairo_stroke(c);
}

void pulse_lock_group_begin(uint64_t h,int x,int y,int w,int ht){cairo_t*cr=canvas(h)->cr;cairo_save(cr);cairo_rectangle(cr,x,y,w,ht);cairo_clip(cr);cairo_push_group(cr);}
void pulse_lock_group_end(uint64_t h,int32_t opacity){cairo_t *cr=canvas(h)->cr;cairo_pop_group_to_source(cr);cairo_paint_with_alpha(cr,fmax(0,fmin(1000,opacity))/1000.);cairo_restore(cr);}
