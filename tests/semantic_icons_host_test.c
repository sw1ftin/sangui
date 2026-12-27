#include "../native/host.c"
#include <assert.h>
#include <glib/gstdio.h>
static void click(struct host*s,int x,int y){s->click_x=x;s->click_y=y;s->click_button=0x110;assert(sangui_shm_settings_event((uintptr_t)s,CLICK)==1);}
static void draw_page(uint64_t h){assert(sangui_shm_begin(h)==1);sangui_shm_fill(h,cfg_color(C_BG));sangui_shm_settings(h);assert(sangui_shm_present(h)==0);}
int main(void){
 char *root=g_dir_make_tmp("sangui-icon-host-XXXXXX",NULL);assert(root);g_setenv("XDG_CONFIG_HOME",root,TRUE);g_setenv("HOME",root,TRUE);sangui_shm_cfg_open();assert(cfg_set_file_picker_provider(1)==0);
 uint64_t h=sangui_shm_preview(900,680);assert(h);struct host*s=host(h);sangui_shm_mode(h,3);settings_navigate(s,SG_ICONS,0);draw_page(h);int ox=settings_origin(s);
 click(s,ox+320,155);assert(!strcmp(semantic_live_pack(),"gear"));draw_page(h);int r=semantic_icons_role_index("settings");assert(r>=0);semantic_settings_scroll(&s->settings_icons,r);draw_page(h);int y=222+(r-s->settings_icons.scroll)*44+20;
 click(s,ox+240,y);assert(s->settings_icons.drop_open);draw_page(h);click(s,ox+s->settings_icons.drop_x+20,s->settings_icons.drop_y+5+36*2+10);assert(!strcmp(semantic_live_override("settings"),"tile:settings"));
 char*png=g_build_filename(root,"mask.png",NULL);cairo_surface_t *im=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,32,32);cairo_t*cr=cairo_create(im);cairo_rectangle(cr,4,4,20,20);cairo_fill(cr);assert(cairo_surface_write_to_png(im,png)==CAIRO_STATUS_SUCCESS);cairo_destroy(cr);cairo_surface_destroy(im);
 draw_page(h);click(s,ox+448,y);assert(s->settings_chooser&&settings_picker_native(s)&&s->settings_chooser_code==200+r);draw_page(h);
 assert(file_chooser_native_click(s->settings_chooser,300,175));assert(settings_native_text(s));settings_native_input(s,FILE_PICK_SELECT_ALL,NULL);settings_native_input(s,FILE_PICK_TEXT,png);settings_native_input(s,FILE_PICK_ENTER,NULL);
 assert(sangui_shm_settings_event(h,0)==1&&!s->settings_chooser);assert(!strcmp(semantic_live_override("settings"),"local:settings"));
 draw_page(h);click(s,ox+448,y);assert(s->settings_chooser);settings_native_input(s,FILE_PICK_ESCAPE,NULL);assert(sangui_shm_settings_event(h,0)==1);assert(!strcmp(semantic_live_override("settings"),"local:settings"));
 draw_page(h);click(s,ox+530,y);assert(!*semantic_live_override("settings"));sangui_shm_close(h);sangui_shm_cfg_close();
 g_remove(png);g_free(png);const char*names[]={"sangui/config.ini","sangui/semantic-icons.tsv","sangui/semantic-icon-assets/settings.png"};for(int i=0;i<3;i++){char*p=g_build_filename(root,names[i],NULL);g_remove(p);g_free(p);}char*p=g_build_filename(root,"sangui/semantic-icon-assets",NULL);g_rmdir(p);g_free(p);p=g_build_filename(root,"sangui",NULL);g_rmdir(p);g_free(p);g_rmdir(root);g_free(root);
 puts("actual Settings host: SG_ICONS pack, per-role dropdown, native PNG chooser selection/cancel and reset passed");
}
