#include "../native/config.h"
#include <assert.h>
#include <glib/gstdio.h>
#include <string.h>
static void expect_output(const char*path,const char*setting,const char*expected,int explicit){
 char*content=g_strdup_printf("[panel]\nprimary-output=DP-2\n[desktop-widgets]\n%s",setting);assert(g_file_set_contents(path,content,-1,NULL));g_free(content);cfg_load();
 char*output=cfg_desktop_output();assert(!strcmp(output,expected)&&cfg_desktop_explicit_output()==explicit);g_free(output);
}
int main(void){
 char*root=g_dir_make_tmp("sangui-desktop-widgets-XXXXXX",NULL);assert(root);
 g_setenv("XDG_CONFIG_HOME",root,1);cfg_load();
 assert(!cfg_desktop_flag(0)&&cfg_desktop_flag(1)&&cfg_desktop_flag(2)&&cfg_desktop_flag(3));
 assert(!cfg_desktop_flag(4)&&!cfg_desktop_flag(5)&&!cfg_desktop_edit());
 assert(cfg_desktop_set_edit(1)==-1);
 assert(cfg_desktop_set_flag(0,1)==0&&cfg_desktop_flag(0));
 assert(cfg_desktop_set_flag(2,0)==0&&!cfg_desktop_flag(2));
 assert(cfg_desktop_set_flag(4,1)==0&&cfg_desktop_flag(4));
 assert(cfg_desktop_set_edit(1)==0&&cfg_desktop_edit());
 int x=0,y=0;assert(cfg_desktop_position("eDP-1",160,&x,&y)==0&&x==24&&y==24);
 assert(cfg_desktop_set_position("eDP-1",160,444,120)==0);
 assert(cfg_desktop_position("eDP-1",160,&x,&y)==0&&x==444&&y==120);
 assert(cfg_desktop_position("DP-1",160,&x,&y)==0&&x==24&&y==24);
 assert(cfg_desktop_set_position("bad\nname",160,1,1)==-1);
 assert(cfg_desktop_set_position("eDP-1",999,1,1)==-1);
 assert(cfg_desktop_set_position("eDP-1",160,-1,1)==-1);
 assert(!cfg_desktop_kind_enabled("eDP-1",161)&&!cfg_desktop_kind_enabled("DP-1",161));
 assert(cfg_desktop_set_kind_enabled("eDP-1",161,1)==0);
 assert(cfg_desktop_kind_enabled("eDP-1",161)&&!cfg_desktop_kind_enabled("DP-1",161));
 assert(cfg_desktop_set_kind_enabled("eDP-1",160,0)==0);
 assert(!cfg_desktop_kind_enabled("eDP-1",160)&&cfg_desktop_kind_enabled("DP-1",160));
 assert(cfg_desktop_set_kind_enabled("bad\nname",160,1)==-1);
 assert(cfg_desktop_set_output("HDMI-A-1")==0);
 char*selected=cfg_desktop_output();assert(!strcmp(selected,"HDMI-A-1"));g_free(selected);
 assert(cfg_desktop_set_output("../invalid")==-1);
 cfg_load();assert(cfg_desktop_kind_enabled("eDP-1",161)&&!cfg_desktop_kind_enabled("eDP-1",160));
 assert(cfg_desktop_flag(0)&&!cfg_desktop_flag(2)&&cfg_desktop_flag(4)&&!cfg_desktop_edit());
 assert(cfg_desktop_position("eDP-1",160,&x,&y)==0&&x==444&&y==120);
 assert(cfg_desktop_set_flag(0,0)==0&&!cfg_desktop_flag(0)&&!cfg_desktop_edit());
 char*config=g_build_filename(root,"sangui","config.ini",NULL);
 expect_output(config,"", "DP-2",0);
 expect_output(config,"output=\n", "DP-2",0);
 expect_output(config,"output=../invalid\n", "DP-2",0);
 expect_output(config,"output=eDP-1\n", "eDP-1",1);
 cfg_close();g_remove(config);g_free(config);
 char*folder=g_build_filename(root,"sangui",NULL);g_rmdir(folder);g_free(folder);g_rmdir(root);g_free(root);
 g_print("PASS: desktop widgets opt-in, independent per-output position and transient editing\n");
}
