#include "../native/config.h"
#include "../native/settings_controls.h"
#include <assert.h>
#include <glib/gstdio.h>
#include <string.h>
int main(void){
    GError *error=NULL;char *dir=g_dir_make_tmp("sangui-widget-config-XXXXXX",&error);
    assert(dir&&!error);g_setenv("XDG_CONFIG_HOME",dir,TRUE);
    cfg_load();assert(cfg_nmodules()==8);
    assert(cfg_clock_date()&&cfg_clock_date_format()==0);
    assert(!strcmp(cfg_module_name(M_CPU),"cpu"));
    assert(!strcmp(cfg_module_name(M_MEMORY),"memory"));
    assert(!strcmp(cfg_module_name(M_GPU),"gpu"));
    assert(!strcmp(cfg_module_name(M_DISK),"disk"));
    assert(!strcmp(cfg_module_name(M_NETWORK),"network"));
    assert(!strcmp(cfg_module_name(M_MEDIA),"media"));
    assert(cfg_place_widget(M_CPU,0,0)==0&&cfg_zone(M_CPU)==0);
    assert(cfg_place_widget(M_MEDIA,1,0)==0&&cfg_zone(M_MEDIA)==1);
    assert(setting_write(SET_CLOCK_DATE,M_CLOCK,0,1)==0);
    assert(setting_write(SET_CLOCK_DATE_FORMAT,M_CLOCK,2,1)==0);
    assert(setting_write(SET_CLOCK_DATE_FORMAT,M_CPU,1,1)==-1);
    assert(cfg_set_clock_date_format(7)==-1);
    cfg_close();cfg_load();
    assert(!cfg_clock_date()&&cfg_clock_date_format()==2);
    int cpu=0,media=0;for(int i=0;i<cfg_nmodules();i++){cpu|=cfg_module(i)==M_CPU;media|=cfg_module(i)==M_MEDIA;}assert(cpu&&media&&cfg_zone(M_CPU)==0&&cfg_zone(M_MEDIA)==1);
    assert(cfg_remove_widget(M_CPU)==0&&cfg_remove_widget(M_MEDIA)==0);
    cfg_close();
    char *base=g_build_filename(dir,"sangui",NULL),*path=g_build_filename(base,"config.ini",NULL);
    g_remove(path);g_rmdir(base);g_rmdir(dir);g_free(path);g_free(base);g_free(dir);
}
