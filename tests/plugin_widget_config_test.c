#define _GNU_SOURCE
#include "../native/config.h"
#include <assert.h>
#include <glib.h>
#include <glib/gstdio.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(void){
    char root[]="/tmp/sangui-plugin-config-XXXXXX";assert(mkdtemp(root));assert(!setenv("XDG_CONFIG_HOME",root,1));
    cfg_load();int before=cfg_nmodules();assert(cfg_plugin_count()==0);
    assert(!cfg_sdk_plugin_pin("../bad","hello","hello"));
    assert(!cfg_sdk_plugin_pin("hello","hello","\033evil"));
    int instance=cfg_sdk_plugin_pin("hello","Hello panel","Sample widget");
    assert(instance>=10000&&cfg_nmodules()==before+1);
    int kind=cfg_instance_kind(instance);assert(kind>=M_PLUGIN&&!strcmp(cfg_sdk_plugin_text(kind),"Sample widget"));
    assert(cfg_sdk_plugin_update("hello","Clicked: Sample widget"));
    assert(!strcmp(cfg_sdk_plugin_text(kind),"Clicked: Sample widget"));
    cfg_sdk_plugin_revoke("hello");assert(cfg_plugin_count()==0&&cfg_instance_kind(instance)==0);
    cfg_close();cfg_load();assert(cfg_plugin_count()==0&&cfg_instance_kind(instance)==0);
    assert(cfg_sdk_plugin_pin("hello","Hello panel","Sample widget")==instance);
    assert(!cfg_remove_widget(instance));assert(!cfg_sdk_plugin_update("hello","late click"));
    int collision=cfg_sdk_plugin_pin("clock","Plugin clock","Own text");assert(collision>=10000&&cfg_instance_kind(collision)>=M_PLUGIN);
    cfg_close();
    char *config=g_build_filename(root,"sangui","config.ini",NULL),*dir=g_path_get_dirname(config);g_remove(config);g_rmdir(dir);g_rmdir(root);g_free(config);g_free(dir);
    puts("Native widget config: stable plugin instance, default hidden on restart, revoke and invalid text passed");
}
