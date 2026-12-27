#include "../native/config.h"
#include "../native/settings_controls.h"
#include <assert.h>
#include <glib/gstdio.h>
#include <string.h>
int main(void){
    char *tmp=g_dir_make_tmp("sangui-cc-config-XXXXXX",NULL);assert(tmp);
    g_setenv("XDG_CONFIG_HOME",tmp,TRUE);
    cfg_load();
    for(int i=0;i<cfg_nmodules();i++)assert(cfg_module(i)!=M_CONTROLS);
    assert(!cfg_cc_osd());
    assert(!strcmp(cfg_module_name(M_CONTROLS),"controls"));
    assert(cfg_toggle(M_CONTROLS)==0);
    assert(cfg_module(cfg_nmodules()-1)==M_CONTROLS&&cfg_zone(M_CONTROLS)==2);
    assert(setting_write(SET_CONTROL_OSD,M_CONTROLS,2,1)==-1&&!cfg_cc_osd());
    assert(setting_write(SET_CONTROL_OSD,M_CONTROLS,1,1)==0&&setting_value(SET_CONTROL_OSD,M_CONTROLS)==1);
    cfg_close();cfg_load();
    assert(cfg_module(cfg_nmodules()-1)==M_CONTROLS&&cfg_cc_osd());
    assert(cfg_toggle(M_CONTROLS)==0);
    assert(setting_write(SET_CONTROL_OSD,M_CONTROLS,0,1)==0&&!cfg_cc_osd());
    cfg_close();cfg_load();
    assert(!cfg_cc_osd());
    for(int i=0;i<cfg_nmodules();i++)assert(cfg_module(i)!=M_CONTROLS);
    cfg_close();
    char *base=g_build_filename(tmp,"sangui",NULL),*path=g_build_filename(base,"config.ini",NULL);
    g_remove(path);g_rmdir(base);g_rmdir(tmp);g_free(path);g_free(base);g_free(tmp);
}
