#include "../native/host.c"
#include <assert.h>
#include <glib/gstdio.h>
#include <cairo/cairo-ft.h>
static void click(struct host*s,int x,int y){s->click_button=0x110;s->click_x=x;s->click_y=y;}
static void paint(uint64_t h){
 assert(sangui_shm_begin(h)==1);sangui_shm_fill(h,cfg_color(C_BG));sangui_shm_setting_begin(h);
 sangui_shm_setting_register(h,SET_FONT_FAMILY,SETTING_SELECT,22,544,248,260,32);
 sangui_shm_setting_register(h,SET_FONT_SCALE,SETTING_NUMBER,23,658,304,146,32);
 assert(sangui_shm_present(h)==0);
}
int main(void){
 char*root=g_dir_make_tmp("sangui-typeface-ui-XXXXXX",NULL);assert(root);
 g_setenv("XDG_CONFIG_HOME",root,1);sangui_shm_cfg_open();
 uint64_t h=sangui_shm_preview(900,620);assert(h);struct host*s=host(h);
 sangui_shm_mode(h,3);s->settings_tab=SG_STYLE;s->inside=true;paint(h);
 click(s,650,264);assert(sangui_shm_settings_event(h,CLICK)==0&&s->setting_dropdown==SET_FONT_FAMILY);
 strcpy(s->icon_theme_query,"system");icon_theme_filter(s);
 assert(setting_popup_count(s)==1&&setting_popup_option(s,0)==1);
 s->setting_dropdown_selected=0;s->keycode=1;assert(sangui_shm_settings_event(h,KEY)==1);
 char*f=cfg_font_family();assert(!strcmp(f,"System"));g_free(f);
 paint(h);click(s,795,319);assert(sangui_shm_settings_event(h,CLICK)==1&&cfg_font_scale()==105);
 assert(setting_apply(s,SET_FONT_SCALE,115,1)&&cfg_font_scale()==115);
 cairo_surface_t*image=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,100,100);cairo_t*cr=cairo_create(image);ui_font(cr,20,0,0);cairo_matrix_t scale;cairo_get_font_matrix(cr,&scale);assert(fabs(scale.xx-23)<.01);
 assert(!setting_apply(s,SET_FONT_SCALE,120,1)&&cfg_font_scale()==115);
 assert(setting_apply(s,SET_FONT_FAMILY,0,1));ui_font(cr,20,0,0);assert(!strcmp(typeface_effective(0),"Geist"));cairo_destroy(cr);cairo_surface_destroy(image);
 settings_navigate(s,SG_STYLE,20);assert(s->settings_advanced&&sangui_shm_setting_tab(h)==112);
 settings_navigate(s,SG_STYLE,23);assert(!s->settings_advanced&&sangui_shm_setting_tab(h)==12);
 sangui_shm_close(h);sangui_shm_cfg_close();
 char*dir=g_build_filename(root,"sangui",NULL);char*file=g_build_filename(dir,"config.ini",NULL);g_remove(file);g_rmdir(dir);g_rmdir(root);g_free(file);g_free(dir);g_free(root);
 g_print("PASS: native font Settings dropdown search, size control, persistence and animation navigation\n");
}
