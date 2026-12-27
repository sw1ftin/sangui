#include "ui.h"
#include <glib.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
extern int semantic_live_draw(cairo_t*,const char*,double,double,int,uint32_t) __attribute__((weak));
static void rgb(cairo_t*c,uint32_t v){cairo_set_source_rgb(c,((v>>16)&255)/255.,((v>>8)&255)/255.,(v&255)/255.);}
static void rounded(cairo_t*c,double x,double y,double w,double h,double r){
 if(r<0)r=0;if(r>w/2)r=w/2;if(r>h/2)r=h/2;
 if(r<=0){cairo_rectangle(c,x,y,w,h);return;}
 cairo_new_sub_path(c);cairo_arc(c,x+w-r,y+r,r,-1.57079632679,0);
 cairo_arc(c,x+w-r,y+h-r,r,0,1.57079632679);
 cairo_arc(c,x+r,y+h-r,r,1.57079632679,3.14159265359);
 cairo_arc(c,x+r,y+r,r,3.14159265359,4.71238898038);cairo_close_path(c);
}
void ui_fill(cairo_t*c,double x,double y,double w,double h,double r,uint32_t v){if(w<=0||h<=0)return;rgb(c,v);rounded(c,x,y,w,h,r);cairo_fill(c);}
void ui_outline(cairo_t*c,double x,double y,double w,double h,double r,double line,uint32_t v){if(w<=line||h<=line)return;rgb(c,v);cairo_set_line_width(c,line);rounded(c,x+line/2,y+line/2,w-line,h-line,r);cairo_stroke(c);}
static void choose_face(cairo_t*c,const char*family,int size,int bold){cairo_select_font_face(c,family,CAIRO_FONT_SLANT_NORMAL,bold?CAIRO_FONT_WEIGHT_BOLD:CAIRO_FONT_WEIGHT_NORMAL);cairo_set_font_size(c,size);}
void ui_font(cairo_t*c,int size,int bold,int mono){
 static const char*preferred[2][2];int m=!!mono,b=!!bold;
 if(!preferred[m][b]){
   const char*normal[]={"sans-serif","Noto Sans","DejaVu Sans","Liberation Sans"};
   const char*fixed[]={"monospace","Noto Sans Mono","DejaVu Sans Mono","Liberation Mono"};
   const char*const*choices=m?fixed:normal;preferred[m][b]=choices[0];
   for(int i=0;i<4;i++){choose_face(c,choices[i],size,bold);cairo_glyph_t*g=NULL;int n=0;
     cairo_status_t result=cairo_scaled_font_text_to_glyphs(cairo_get_scaled_font(c),0,0,"AaПриветЁ",-1,&g,&n,NULL,NULL,NULL);
     bool ok=result==CAIRO_STATUS_SUCCESS&&n>0;for(int j=0;j<n;j++)if(!g[j].index)ok=false;cairo_glyph_free(g);
     if(ok){preferred[m][b]=choices[i];break;}
   }
 }
 choose_face(c,preferred[m][b],size,bold);
}
static void draw(cairo_t*c,const char*s,double x,double y,double h,int size,int bold,uint32_t fg,const char*family){
 if(!s||!g_utf8_validate(s,-1,NULL))return;ui_font(c,size,bold,!strcmp(family,"monospace"));cairo_font_extents_t e;cairo_font_extents(c,&e);
 rgb(c,fg);cairo_move_to(c,x,y+(h-e.ascent-e.descent)/2+e.ascent);cairo_show_text(c,s);
}
void ui_text(cairo_t*c,const char*s,double x,double y,double h,int size,int bold,uint32_t fg){draw(c,s,x,y,h,size,bold,fg,"sans-serif");}
void ui_mono(cairo_t*c,const char*s,double x,double y,double h,int size,int bold,uint32_t fg){draw(c,s,x,y,h,size,bold,fg,"monospace");}
double ui_width(cairo_t*c,const char*s,int size,int bold){if(!s||!g_utf8_validate(s,-1,NULL))return 0;ui_font(c,size,bold,0);cairo_text_extents_t e;cairo_text_extents(c,s,&e);return e.x_advance;}
void ui_center(cairo_t*c,const char*s,double x,double y,double w,double h,int size,int bold,uint32_t fg){ui_text(c,s,x+(w-ui_width(c,s,size,bold))/2,y,h,size,bold,fg);}
static char*clipped(cairo_t*c,const char*s,int width,int size,bool ellipsis){
 if(ui_width(c,s,size,0)<=width)return g_strdup(s);
 const char*p=s,*last=s;GString*t=g_string_new(NULL);
 while(*p){const char*q=g_utf8_next_char(p);g_string_append_len(t,p,q-p);if(ellipsis)g_string_append(t,"…");
   if(ui_width(c,t->str,size,0)>width)break;
   if(ellipsis)g_string_truncate(t,t->len-strlen("…"));last=q;p=q;
 }g_string_free(t,TRUE);
 char*head=g_strndup(s,last-s);if(!ellipsis)return head;char*out=g_strconcat(head,"…",NULL);g_free(head);return out;
}
void ui_text_fit(cairo_t*c,const char*s,double x,double y,double w,double h,int size,int bold,uint32_t fg){
 if(w<=0||!s||!g_utf8_validate(s,-1,NULL))return;
 if(ui_width(c,s,size,bold)<=w){ui_text(c,s,x,y,h,size,bold,fg);return;}
 cairo_save(c);cairo_rectangle(c,x,y,w,h);cairo_clip(c);
 char*t=g_strdup(s);char*end=t+strlen(t);const char*tail="...";
 double limit=w-ui_width(c,tail,size,bold);
 while(end>t&&ui_width(c,t,size,bold)>limit){end=g_utf8_find_prev_char(t,end);if(!end)break;*end=0;}
 char*out=g_strconcat(t,tail,NULL);ui_text(c,out,x,y,h,size,bold,fg);g_free(out);g_free(t);cairo_restore(c);
}
void ui_two_lines(cairo_t*c,const char*s,int x,int y,int w,int h,int size,uint32_t fg){
 if(!s||!g_utf8_validate(s,-1,NULL))return;
 if(ui_width(c,s,size,0)<=w){ui_center(c,s,x,y,w,h,size,0,fg);return;}
 char*first=clipped(c,s,w,size,FALSE);size_t n=strlen(first);
 if(!n){g_free(first);return;}
 char*space=strrchr(first,' ');if(space&&space>first){*space=0;n=strlen(first);}
 const char*rest=s+n;while(*rest==' ')rest++;
 if(g_utf8_strlen(rest,-1)<3){g_free(first);char*one=clipped(c,s,w,size,TRUE);ui_center(c,one,x,y,w,h,size,0,fg);g_free(one);return;}
 char*second=clipped(c,rest,w,size,TRUE);ui_center(c,first,x,y,w,h/2,size,0,fg);ui_center(c,second,x,y+h/2,w,h/2,size,0,fg);g_free(first);g_free(second);
}
void ui_mark(cairo_t*c,int x,int y,int n,uint32_t fg){
 cairo_save(c);cairo_translate(c,x,y);cairo_scale(c,n/32.0,n/32.0);rgb(c,fg);
 cairo_move_to(c,15.2,6.8);cairo_line_to(c,8.8,9.4);cairo_curve_to(c,4.4,11.4,1.8,15.3,1.8,20.1);cairo_curve_to(c,1.8,26.4,7.7,31.0,15.2,30.1);cairo_close_path(c);
 cairo_move_to(c,16.8,6.2);cairo_line_to(c,24.7,2.8);cairo_curve_to(c,25.1,2.6,25.4,2.7,25.6,3.2);cairo_line_to(c,30.2,15.7);cairo_line_to(c,16.8,15.7);cairo_close_path(c);
 cairo_move_to(c,16.8,17.3);cairo_line_to(c,30.2,17.3);cairo_curve_to(c,30.1,23.8,24.6,29.4,16.8,30.1);cairo_close_path(c);
 cairo_fill(c);cairo_restore(c);
}
void ui_search(cairo_t*c,int x,int y,uint32_t fg){if(semantic_live_draw&&semantic_live_draw(c,"search",x,y,18,fg))return;rgb(c,fg);cairo_set_line_width(c,1.8);cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);cairo_arc(c,x+7,y+7,5.5,0,6.283185307);cairo_stroke(c);cairo_move_to(c,x+11,y+11);cairo_line_to(c,x+16,y+16);cairo_stroke(c);}
void ui_sliders(cairo_t*c,int x,int y,uint32_t fg){
 if(semantic_live_draw&&semantic_live_draw(c,"settings",x,y,18,fg))return;
 rgb(c,fg);cairo_set_line_width(c,1.6);cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);
 for(int i=0;i<3;i++){double yy=y+3+i*6;cairo_move_to(c,x+1,yy);cairo_line_to(c,x+17,yy);cairo_stroke(c);cairo_arc(c,x+(i==1?12:6),yy,2.4,0,6.283185307);cairo_fill(c);}
}
