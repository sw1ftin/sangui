#define _POSIX_C_SOURCE 200809L
#include "semantic_icons_settings.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
static const uint32_t colors[]={0x17181c,0x22242a,0x353841,0xe9e9ef,0x9ca0ab,0xe36159,0x18191d,0x30333b};
static void draw_motion(SemanticSettingsView*v,const char*path,int scale,int scheme,uint64_t now){
 semantic_live_prepare_preview(scale);cairo_surface_t*im=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,600*scale,650*scale);cairo_t*cr=cairo_create(im);cairo_scale(cr,scale,scale);cairo_set_source_rgb(cr,0.07,0.07,0.08);cairo_paint(cr);
 semantic_settings_draw_motion(v,cr,650,scale,-1,-1,colors,scheme,120,true,now);assert(cairo_status(cr)==CAIRO_STATUS_SUCCESS);cairo_destroy(cr);if(path)assert(cairo_surface_write_to_png(im,path)==CAIRO_STATUS_SUCCESS);cairo_surface_destroy(im);
}
static void draw(SemanticSettingsView*v,const char*path,int scale){draw_motion(v,path,scale,3,0);}
int main(int argc,char**argv){
 assert(semantic_icons_count()==52);for(int i=0;i<semantic_icons_count();i++){int n=semantic_icons_choice_count(semantic_icons_role(i));assert(n>=1&&n<=3);}
 char tmp[]="/tmp/sangui-icon-settings-XXXXXX";assert(mkdtemp(tmp));semantic_live_load(tmp);SemanticSettingsView v;semantic_settings_reset(&v);
 draw(&v,argc>1?argv[1]:NULL,1);assert(semantic_settings_click(&v,320,155)==SEMANTIC_SETTINGS_CHANGED);assert(!strcmp(semantic_live_pack(),"gear"));
 int role=semantic_icons_role_index("settings");assert(role>=0);assert(semantic_settings_scroll(&v,role));draw(&v,NULL,1);int y=222+(role-v.scroll)*44+20;
 assert(semantic_settings_click(&v,240,y)==SEMANTIC_SETTINGS_REDRAW);assert(v.drop_open);draw(&v,argc>2?argv[2]:NULL,2);
 assert(semantic_settings_click(&v,v.drop_x+20,v.drop_y+5+36*2+10)==SEMANTIC_SETTINGS_CHANGED);assert(!strcmp(semantic_live_override("settings"),"tile:settings"));
 draw(&v,NULL,1);assert(semantic_settings_click(&v,35,155)==SEMANTIC_SETTINGS_CHANGED);assert(!strcmp(semantic_live_override("settings"),"tile:settings"));
 assert(semantic_settings_click(&v,445,y)==SEMANTIC_SETTINGS_IMPORT_BASE+role);assert(semantic_settings_click(&v,530,y)==SEMANTIC_SETTINGS_CHANGED);assert(!*semantic_live_override("settings"));
 assert(semantic_settings_click(&v,240,y)==SEMANTIC_SETTINGS_REDRAW);draw_motion(&v,NULL,2,0,0);
 assert(v.drop_motion.active&&v.drop_motion.alpha==0.42);int dx=v.drop_x+20,dy=v.drop_y+20;draw_motion(&v,NULL,2,0,35000);assert(v.drop_motion.alpha>0.42&&v.drop_motion.alpha<1&&dx==v.drop_x+20&&dy==v.drop_y+20);
 draw_motion(&v,NULL,2,0,200000);assert(!v.drop_motion.active&&v.drop_motion.alpha==1);
 assert(semantic_settings_escape(&v)==SEMANTIC_SETTINGS_REDRAW&&!v.drop_open);assert(semantic_settings_target(&v,dx,dy)==0);draw_motion(&v,NULL,2,0,200000);assert(v.drop_motion.active);draw_motion(&v,NULL,2,0,400000);assert(!v.drop_visual_set&&!v.drop_motion.active);
 assert(semantic_settings_click(&v,240,y)==SEMANTIC_SETTINGS_REDRAW);draw_motion(&v,NULL,1,3,400000);assert(v.drop_motion.alpha==1&&!v.drop_motion.active);assert(semantic_settings_escape(&v)==SEMANTIC_SETTINGS_REDRAW);draw_motion(&v,NULL,1,3,400000);assert(!v.drop_visual_set&&!v.drop_motion.active);
 semantic_settings_reset(&v);draw(&v,NULL,1);for(int i=0;i<semantic_icons_count()+1;i++)assert(semantic_settings_key(&v,3)==SEMANTIC_SETTINGS_REDRAW);
 assert(v.row==semantic_icons_count()+1);assert(semantic_settings_key(&v,5)==SEMANTIC_SETTINGS_REDRAW);assert(semantic_settings_key(&v,1)==SEMANTIC_SETTINGS_IMPORT_BASE+semantic_icons_count()-1);
 semantic_live_close();char p[512];snprintf(p,sizeof p,"%s/semantic-icons.tsv",tmp);unlink(p);rmdir(tmp);puts("semantic Settings native: all role navigation, dropdown, preserved override, import target, per-role reset and real 1x/2x preview passed");
}
