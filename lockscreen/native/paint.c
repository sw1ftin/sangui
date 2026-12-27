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
static GKeyFile *settings;
static char *wall;
static int conf[8]; // clock/date/align/background/dim/blur/motion
static int clamp(int x,int a,int b){return x<a?a:x>b?b:x;}
static bool boolean(GKeyFile *k,const char*name,bool def){GError *e=NULL;bool v=g_key_file_get_boolean(k,"lockscreen",name,&e);if(e){g_error_free(e);return def;}return v;}
static int integer(GKeyFile*k,const char*name,int def,int lo,int hi){GError*e=NULL;int v=g_key_file_get_integer(k,"lockscreen",name,&e);if(e){g_error_free(e);return def;}return clamp(v,lo,hi);}
void pulse_lock_config_open(void){
 cfg_load(); settings=g_key_file_new(); char*path=g_build_filename(g_get_user_config_dir(),"sangui","config.ini",NULL);
 g_key_file_load_from_file(settings,path,G_KEY_FILE_NONE,NULL);g_free(path);
 conf[0]=boolean(settings,"clock",true);conf[1]=boolean(settings,"date",true);
 char *a=g_key_file_get_string(settings,"lockscreen","alignment",NULL);conf[2]=a&&!strcmp(a,"left")?1:a&&!strcmp(a,"right")?2:0;g_free(a);
 char *b=g_key_file_get_string(settings,"lockscreen","background",NULL);conf[3]=!b||strcmp(b,"solid");g_free(b);
 // At least 58% darkening on imagery ensures 4.5:1 white contrast even on white wallpaper.
 conf[4]=integer(settings,"dim",60,58,90);conf[5]=integer(settings,"blur",0,0,16);conf[6]=cfg_motion()&&boolean(settings,"motion",true);conf[7]=conf[6]?integer(settings,"duration",140,120,160):0;
 wall=cfg_wallpaper_path();
}
void pulse_lock_config_close(void){g_clear_pointer(&wall,g_free);g_clear_pointer(&settings,g_key_file_unref);wallpaper_clear();cfg_close();}
int pulse_lock_setting(int i){return i>=0&&i<8?conf[i]:0;}
uint32_t pulse_lock_color(int i){return i>=0&&i<10?cfg_color(i):0;}
int pulse_lock_samples(uint32_t *p,uint64_t n){return cfg_auto_palette()?wallpaper_samples(wall,p,n):0;}
void pulse_lock_set_palette(const uint32_t*p,uint64_t n){if(n==8)cfg_set_palette(p,8);}
int pulse_lock_parse_int(const uint8_t*p,uint64_t n){if(!n||n>6)return -1;int v=0;for(uint64_t i=0;i<n;i++){if(p[i]<'0'||p[i]>'9')return -1;v=v*10+p[i]-'0';}return v;}
static void rgb(cairo_t*c,uint32_t color){cairo_set_source_rgb(c,((color>>16)&255)/255.,((color>>8)&255)/255.,(color&255)/255.);}
static void rounded(cairo_t*c,double x,double y,double w,double h,double r){r=fmin(r,fmin(w,h)/2);cairo_new_sub_path(c);cairo_arc(c,x+w-r,y+r,r,-M_PI/2,0);cairo_arc(c,x+w-r,y+h-r,r,0,M_PI/2);cairo_arc(c,x+r,y+h-r,r,M_PI/2,M_PI);cairo_arc(c,x+r,y+r,r,M_PI,3*M_PI/2);cairo_close_path(c);}
static Canvas *canvas(uint64_t h){return (Canvas *)(uintptr_t)h;}
uint64_t pulse_lock_preview(int w,int h,int scale){
 if(w<120||h<180||w>8192||h>8192||scale<1||scale>3||(uint64_t)w*h*scale*scale>33554432)return 0;
 Canvas *p=calloc(1,sizeof *p);if(!p)return 0;p->w=w;p->h=h;p->s=scale;
 p->image=cairo_image_surface_create(CAIRO_FORMAT_RGB24,w*scale,h*scale);if(cairo_surface_status(p->image)!=CAIRO_STATUS_SUCCESS){cairo_surface_destroy(p->image);free(p);return 0;}
 p->cr=cairo_create(p->image);if(cairo_status(p->cr)!=CAIRO_STATUS_SUCCESS){cairo_destroy(p->cr);cairo_surface_destroy(p->image);free(p);return 0;}cairo_scale(p->cr,scale,scale);return (uint64_t)(uintptr_t)p;
}
void pulse_lock_close(uint64_t handle){Canvas*p=canvas(handle);if(p){cairo_destroy(p->cr);cairo_surface_destroy(p->image);free(p);}}
int pulse_lock_width(uint64_t h){return canvas(h)->w;}int pulse_lock_height(uint64_t h){return canvas(h)->h;}
int pulse_lock_save(uint64_t h,const uint8_t*p,uint64_t n){if(!n||n>=PATH_MAX||memchr(p,0,n))return -1;char path[PATH_MAX];memcpy(path,p,n);path[n]=0;return cairo_surface_write_to_png(canvas(h)->image,path)==CAIRO_STATUS_SUCCESS?0:-1;}
// Only blur the selected wallpaper rendered into a low resolution CPU image, never desktop pixels.
static int soft_wallpaper(Canvas*p){
 int radius=conf[5];if(!radius){cairo_save(p->cr);cairo_scale(p->cr,1.0/p->s,1.0/p->s);int ok=wallpaper_draw(p->cr,wall,0,0,p->w*p->s,p->h*p->s,1);cairo_restore(p->cr);return ok;}
 double factor=1.0/(1+radius/3.0);int w=clamp((int)(p->w*factor),1,4096),h=clamp((int)(p->h*factor),1,4096);
 cairo_surface_t*s=cairo_image_surface_create(CAIRO_FORMAT_RGB24,w,h);if(cairo_surface_status(s)!=CAIRO_STATUS_SUCCESS){cairo_surface_destroy(s);return 0;}
 cairo_t*c=cairo_create(s);rgb(c,cfg_color(C_BG));cairo_paint(c);int ok=wallpaper_draw(c,wall,0,0,w,h,0);cairo_destroy(c);
 // A small 3x3 box filter at reduced resolution, repeated once: bounded cost, no GPU.
 if(ok){cairo_surface_flush(s);uint8_t *d=cairo_image_surface_get_data(s);int stride=cairo_image_surface_get_stride(s);size_t bytes=(size_t)stride*h;uint8_t*tmp=malloc(bytes);
   if(tmp){for(int pass=0;pass<2;pass++){memcpy(tmp,d,bytes);for(int y=1;y<h-1;y++)for(int x=1;x<w-1;x++){unsigned ar=0,ag=0,ab=0;for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){uint32_t q=((uint32_t*)(tmp+(size_t)(y+j)*stride))[x+i];ar+=(q>>16)&255;ag+=(q>>8)&255;ab+=q&255;}((uint32_t*)(d+(size_t)y*stride))[x]=0xff000000|(ar/9<<16)|(ag/9<<8)|(ab/9);} }free(tmp);cairo_surface_mark_dirty(s);}
   cairo_save(p->cr);cairo_scale(p->cr,(double)p->w/w,(double)p->h/h);cairo_set_source_surface(p->cr,s,0,0);cairo_pattern_set_filter(cairo_get_source(p->cr),CAIRO_FILTER_BILINEAR);cairo_paint(p->cr);cairo_restore(p->cr);
 }cairo_surface_destroy(s);return ok;
}
int pulse_lock_background(uint64_t h){Canvas*p=canvas(h);rgb(p->cr,cfg_color(C_BG));cairo_paint(p->cr);if(!conf[3]||!wall||!soft_wallpaper(p))return 0;cairo_set_source_rgba(p->cr,0,0,0,conf[4]/100.);cairo_paint(p->cr);return 1;}
void pulse_lock_text(uint64_t h,const uint8_t*t,uint64_t n,int x,int y,int w,int ht,int sz,int bold,uint32_t color,int align){
 if(!n||n>512||memchr(t,0,n)||w<=0||ht<=0)return;char b[513];memcpy(b,t,n);b[n]=0;if(!g_utf8_validate(b,n,NULL))return;
 cairo_t*c=canvas(h)->cr;cairo_save(c);cairo_rectangle(c,x,y,w,ht);cairo_clip(c);rgb(c,color);cairo_select_font_face(c,"sans-serif",CAIRO_FONT_SLANT_NORMAL,bold?CAIRO_FONT_WEIGHT_BOLD:CAIRO_FONT_WEIGHT_NORMAL);cairo_set_font_size(c,sz);cairo_text_extents_t e;cairo_text_extents(c,b,&e);
 double xx=align==1?x-e.x_bearing:align==2?x+w-e.width-e.x_bearing:x+(w-e.width)/2-e.x_bearing;
 cairo_move_to(c,xx,y+(ht-e.height)/2-e.y_bearing);cairo_show_text(c,b);cairo_restore(c);
}
void pulse_lock_field(uint64_t h,int x,int y,int w,int ht,uint32_t fill,uint32_t edge,uint32_t ink,int count){
 cairo_t*c=canvas(h)->cr;rounded(c,x+.5,y+.5,w-1,ht-1,10);rgb(c,fill);cairo_fill_preserve(c);rgb(c,edge);cairo_set_line_width(c,1);cairo_stroke(c);
 cairo_save(c);cairo_rectangle(c,x+12,y,w-52,ht);cairo_clip(c);rgb(c,ink);for(int i=0;i<count&&i<24;i++){cairo_arc(c,x+18+i*11,y+ht/2.,3.,0,2*M_PI);cairo_fill(c);}cairo_restore(c);
 rgb(c,ink);cairo_set_line_width(c,1.5);cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);cairo_set_line_join(c,CAIRO_LINE_JOIN_ROUND);double xx=x+w-25,yy=y+ht/2.;cairo_move_to(c,xx-6,yy);cairo_line_to(c,xx+5,yy);cairo_move_to(c,xx+1,yy-4);cairo_line_to(c,xx+5,yy);cairo_line_to(c,xx+1,yy+4);cairo_stroke(c);
}
