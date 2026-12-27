#include "editor.h"
#include "ui.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

cairo_surface_t *editor_load(const char*path){
 unsigned char h[24];FILE*f=fopen(path,"rb");if(!f)return NULL;
 size_t n=fread(h,1,sizeof h,f);fclose(f);
 if(n!=sizeof h||h[0]!=137||h[1]!='P'||h[2]!='N'||h[3]!='G'||h[12]!='I'||h[13]!='H'||h[14]!='D'||h[15]!='R')return NULL;
 uint32_t w=0,t=0;for(int i=16;i<20;i++)w=(w<<8)|h[i];for(int i=20;i<24;i++)t=(t<<8)|h[i];
 if(!w||!t||w>16384||t>16384||(uint64_t)w*t>67108864)return NULL;
 cairo_surface_t*image=cairo_image_surface_create_from_png(path);
 if(cairo_surface_status(image)!=CAIRO_STATUS_SUCCESS){cairo_surface_destroy(image);return NULL;}
 return image;
}
void editor_image(cairo_t*cr,cairo_surface_t*image,int x,int y,int w,int h){
 cairo_save(cr);cairo_translate(cr,x,y);cairo_scale(cr,(double)w/cairo_image_surface_get_width(image),(double)h/cairo_image_surface_get_height(image));
 cairo_set_source_surface(cr,image,0,0);cairo_paint(cr);cairo_restore(cr);
}
void editor_shape(cairo_t*cr,int tool,int x,int y,int x2,int y2,int width,uint32_t rgb,const char*text){
 cairo_set_source_rgb(cr,((rgb>>16)&255)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.);
 cairo_set_line_width(cr,width);cairo_set_line_cap(cr,CAIRO_LINE_CAP_ROUND);cairo_set_line_join(cr,CAIRO_LINE_JOIN_ROUND);
 double dx=x2-x,dy=y2-y;
 if(tool==2||tool==4){cairo_rectangle(cr,x< x2?x:x2,y<y2?y:y2,abs(x2-x),abs(y2-y));if(tool==4){cairo_set_source_rgb(cr,0,0,0);cairo_fill(cr);}else cairo_stroke(cr);}
 else if(tool==5){ui_font(cr,width*4+10,1,0);cairo_move_to(cr,x,y);cairo_show_text(cr,text);}
 else {cairo_move_to(cr,x,y);cairo_line_to(cr,x2,y2);if(tool==3){double len=sqrt(dx*dx+dy*dy);if(len>1){double a=dx/len,b=dy/len,k=width*3+12;cairo_line_to(cr,x2-k*a+k*.5*b,y2-k*b-k*.5*a);cairo_move_to(cr,x2,y2);cairo_line_to(cr,x2-k*a-k*.5*b,y2-k*b+k*.5*a);}}cairo_stroke(cr);}
}

void editor_capture_view(cairo_t*cr,cairo_surface_t*src,int x,int y,int w,int h,int dw,int dh){
 cairo_save(cr);cairo_rectangle(cr,0,0,dw,dh);cairo_clip(cr);cairo_scale(cr,(double)dw/w,(double)dh/h);
 cairo_set_source_surface(cr,src,-x,-y);cairo_pattern_set_filter(cairo_get_source(cr),CAIRO_FILTER_NEAREST);cairo_paint(cr);cairo_restore(cr);
}
