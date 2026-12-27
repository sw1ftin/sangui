#define _POSIX_C_SOURCE 200809L
#include "config.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <glib/gstdio.h>
int main(void){
 char dir[]="/tmp/sangui-notices-cfg-XXXXXX";assert(mkdtemp(dir));assert(g_setenv("XDG_CONFIG_HOME",dir,TRUE));cfg_load();
 assert(!cfg_notifications_enabled());assert(cfg_notification_margin(0)==12&&cfg_notification_margin(1)==12);assert(cfg_notification_output()==NULL);
 assert(cfg_notifications_set(1)==0&&cfg_notifications_enabled());cfg_close();cfg_load();assert(cfg_notifications_enabled());
 assert(cfg_notifications_set(0)==0&&!cfg_notifications_enabled());cfg_close();
 char *file=g_build_filename(dir,"sangui","config.ini",NULL),*root=g_path_get_dirname(file);assert(!g_unlink(file));assert(!g_rmdir(root));assert(!g_rmdir(dir));g_free(root);g_free(file);
 puts("notification daemon config: explicit opt-in persists");
}
