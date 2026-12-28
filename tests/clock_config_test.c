#include "config.h"
#include <assert.h>
#include <glib.h>
#include <glib/gstdio.h>
#include <string.h>
static void expect(int id,int field,const char*want){char*s=cfg_clock_text(id,field);assert(s&&!strcmp(s,want));g_free(s);}
int main(void){
 char*root=g_dir_make_tmp("sangui-clock-config-XXXXXX",NULL);assert(root);
 g_setenv("XDG_CONFIG_HOME",root,1);cfg_load();
 assert(cfg_clock_default_mode()==4);
 assert(cfg_clock_target_count()==2&&cfg_clock_target_id(0)==0);
 int first=cfg_clock_target_id(1);assert(first>=10000&&cfg_instance_kind(first)==M_CLOCK&&cfg_instance_option(first)==4);
 assert(cfg_clock_target_index(first)==1&&cfg_clock_target_id(2)<0);
 expect(first,0,"en");expect(first,1,"%d.%m.%Y");
 assert(cfg_clock_flag(first,0)==0&&cfg_clock_flag(first,1)==0);
 assert(cfg_set_clock_text(0,0,"ru")==0);expect(first,0,"ru");
 assert(cfg_set_clock_text(first,0,"C.UTF-8")==0);expect(first,0,"C.UTF-8");
 assert(cfg_set_clock_text(first,0,"../locale")!=0);expect(first,0,"C.UTF-8");
 assert(cfg_set_clock_text(first,1,"%n")!=0);expect(first,1,"%d.%m.%Y");
 assert(cfg_set_clock_text(first,1,"дата %A %Y")==0);expect(first,1,"дата %A %Y");
 assert(cfg_set_clock_flag(first,0,1)==0&&cfg_set_clock_flag(first,1,1)==0);
 assert(cfg_clock_flag(first,0)==1&&cfg_clock_flag(first,1)==1);
 assert(cfg_set_clock_default_mode(7)==0&&cfg_set_clock_default_mode(12)!=0);
 int other=cfg_add_instance(M_CLOCK,2,0);assert(other>=10000&&other!=first&&cfg_instance_option(other)==7);
 expect(other,0,"ru");assert(cfg_clock_flag(other,0)==0);
 assert(cfg_set_instance_option(first,11)==0&&cfg_set_instance_option(first,12)!=0);
 cfg_close();cfg_load();assert(cfg_instance_option(first)==11&&cfg_instance_option(other)==7);
 expect(first,0,"C.UTF-8");expect(first,1,"дата %A %Y");assert(cfg_clock_flag(first,1)==1);
 assert(cfg_clear_clock_overrides(first)==0);expect(first,0,"ru");expect(first,1,"%d.%m.%Y");assert(cfg_clock_flag(first,0)==0&&cfg_clock_flag(first,1)==0);
 assert(cfg_set_clock_text(99999,0,"en")!=0);assert(cfg_clear_clock_overrides(0)!=0);
 cfg_close();
 char*dir=g_build_filename(root,"sangui",NULL);char*path=g_build_filename(dir,"config.ini",NULL);
 g_remove(path);g_rmdir(dir);g_rmdir(root);g_free(path);g_free(dir);g_free(root);
 g_print("PASS: real clock instance locale/time/custom persistence, inheritance, legacy modes and invalid inputs\n");
}
