#include "typeface.h"
#include "ui.h"
#include <assert.h>
#include <math.h>
#include <string.h>
#include <cairo/cairo-ft.h>
static void check_geist(cairo_t*c,int bold){
 typeface_font(c,20,bold,0);assert(!strcmp(typeface_effective(bold),"Geist"));
 FT_Face face=cairo_ft_scaled_font_lock_face(cairo_get_scaled_font(c));assert(face&&face->family_name&&!strcmp(face->family_name,"Geist"));
 assert(!!(face->style_flags&FT_STYLE_FLAG_BOLD)==!!bold);
 for(unsigned cp=32;cp<127;cp++)assert(FT_Get_Char_Index(face,cp));
 for(unsigned cp=0x410;cp<0x450;cp++)assert(FT_Get_Char_Index(face,cp));
 assert(FT_Get_Char_Index(face,0x401)&&FT_Get_Char_Index(face,0x451));cairo_ft_scaled_font_unlock_face(cairo_get_scaled_font(c));
}
int main(void){
 cairo_surface_t*i=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,800,400);cairo_t*c=cairo_create(i);
 typeface_configure("Geist",100);check_geist(c,0);check_geist(c,1);cairo_matrix_t m;cairo_get_font_matrix(c,&m);assert(fabs(m.xx-20)<.01);
 typeface_configure("Geist",115);check_geist(c,0);cairo_get_font_matrix(c,&m);assert(fabs(m.xx-23)<.01);
 typeface_configure("Geist",900);typeface_font(c,20,0,0);cairo_get_font_matrix(c,&m);assert(fabs(m.xx-23)<.01);
 typeface_refresh();assert(typeface_count()>=2&&!strcmp(typeface_name(0),"Geist")&&!strcmp(typeface_name(1),"System"));assert(typeface_matches(0,"geIst")&&!typeface_matches(0,"impossible"));
 int selected=typeface_index("DejaVu Sans");if(selected>=2){typeface_configure(typeface_name(selected),100);typeface_font(c,20,0,0);assert(!strcmp(typeface_effective(0),"DejaVu Sans"));}
 typeface_configure("Sangui missing font for fixture",100);typeface_font(c,20,0,0);assert(!strcmp(typeface_effective(0),"System"));
 typeface_configure("System",100);typeface_font(c,20,1,0);assert(!strcmp(typeface_effective(1),"System"));
 typeface_configure("Geist",100);check_geist(c,0);check_geist(c,1);assert(cairo_status(c)==CAIRO_STATUS_SUCCESS);
 typeface_configure("Geist",115);ui_font(c,20,0,0);cairo_get_font_matrix(c,&m);assert(fabs(m.xx-23)<.01);
 FT_Face actual=cairo_ft_scaled_font_lock_face(cairo_get_scaled_font(c));assert(actual&&actual->family_name&&!strcmp(actual->family_name,"Geist"));cairo_ft_scaled_font_unlock_face(cairo_get_scaled_font(c));
 cairo_destroy(c);cairo_surface_destroy(i);return 0;
}
