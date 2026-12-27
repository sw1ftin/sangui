#include "../native/config.h"
#include <assert.h>
#include <glib/gstdio.h>
#include <string.h>
int main(void){
 char *root=g_dir_make_tmp("sangui-instances-XXXXXX",NULL);assert(root);g_setenv("XDG_CONFIG_HOME",root,TRUE);
 char *d=g_build_filename(root,"sangui",NULL),*f=g_build_filename(d,"config.ini",NULL);assert(g_mkdir(d,0700)==0);
 assert(g_file_set_contents(f,"[panel]\nmodules=clock;language;\ngap=7\nlanguage=2\n[zones]\nclock=0\n[widget-width]\nclock=88\n[clock]\nshow_date=true\ndate_format=2\n",-1,NULL));
 cfg_load();assert(cfg_nmodules()==2);int a=cfg_instance(0),lang=cfg_instance(1);assert(a!=lang&&cfg_zone(a)==0&&cfg_widget_width(a)==0&&cfg_instance_min_width(a)==88&&cfg_instance_gap(a)==7&&cfg_instance_option(a)==5&&cfg_instance_option(lang)==2);
 int b=cfg_add_instance(M_CLOCK,2,0);assert(b>a&&b!=lang);assert(cfg_instance_kind(b)==M_CLOCK&&cfg_instance_option(b)==5);
 assert(cfg_set_instance_option(b,1)==0&&cfg_instance_option(a)==5);assert(cfg_set_instance_gap(b,3)==0);assert(cfg_set_instance_align(b,2)==0);
 assert(cfg_place_widget(a,2,b)==0);assert(cfg_zone(a)==2);cfg_close();cfg_load();assert(cfg_instance_option(a)==5&&cfg_instance_option(b)==1&&cfg_instance_gap(b)==3&&cfg_instance_align(b)==2);assert(cfg_panel_undo()==0&&cfg_zone(a)==0);
 assert(cfg_remove_widget(a)==0);assert(cfg_panel_undo()==0&&cfg_instance_kind(a)==M_CLOCK);assert(cfg_add_instance(M_CLOCK,0,0)>b);
 cfg_close();g_remove(f);g_rmdir(d);g_rmdir(root);g_free(f);g_free(d);g_free(root);
}
