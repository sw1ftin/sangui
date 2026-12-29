#include "../native/host.c"
#include <assert.h>
#include <glib/gstdio.h>
int main(void){
 char*root=g_dir_make_tmp("sangui-resources-XXXXXX",NULL);assert(root);g_setenv("XDG_CONFIG_HOME",root,TRUE);cfg_load();
 for(int i=0;i<cfg_nmodules();i++)assert(cfg_module(i)!=M_RESOURCES);
 int a=cfg_add_instance(M_RESOURCES,2,0),b=cfg_add_instance(M_RESOURCES,2,0);assert(a>=10000&&b>=10000&&a!=b);
 assert(cfg_instance_kind(a)==M_RESOURCES&&!strcmp(cfg_module_name(M_RESOURCES),"resources"));
 assert(setting_options(SET_WIDGET_RESOURCES)==4&&!strcmp(module_title(M_RESOURCES),"Resources"));
 assert(!setting_write(SET_WIDGET_RESOURCES,a,1,1)&&!setting_write(SET_WIDGET_RESOURCES,b,3,1));assert(setting_write(SET_WIDGET_RESOURCES,a,4,1)<0);cfg_close();cfg_load();
 assert(cfg_instance_option(a)==1&&cfg_instance_option(b)==3&&sangui_shm_designer_library_count()>=20&&sangui_shm_designer_library_id(19)==M_RESOURCES);
 uint64_t h=sangui_shm_preview(480,40);assert(h);struct host*s=host(h);s->mode=0;
 s->module_count=2;s->module_id[0]=s->module_id[1]=M_RESOURCES;s->module_instance[0]=a;s->module_instance[1]=b;
 s->module_x[0]=12;s->module_w[0]=72;s->module_x[1]=240;s->module_w[1]=40;
 s->click_y=20;s->click_button=0x110;s->click_x=30;assert(sangui_shm_panel_click(h)==75&&s->popup_x==48);
 s->click_x=250;assert(sangui_shm_panel_click(h)==75&&s->popup_x==260);
 s->click_button=0x111;assert(!sangui_shm_panel_click(h));sangui_shm_close(h);cfg_close();
 char*dir=g_build_filename(root,"sangui",NULL),*path=g_build_filename(dir,"config.ini",NULL);g_remove(path);g_rmdir(dir);g_rmdir(root);g_free(path);g_free(dir);g_free(root);
 g_print("PASS: optional repeatable resource widgets, four persisted modes and exact detail popup anchor\n");
}
