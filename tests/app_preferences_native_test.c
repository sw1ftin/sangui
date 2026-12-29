#define _GNU_SOURCE
#include "../native/app_preferences.h"
#include <assert.h>
#include <glib.h>
#include <glib/gstdio.h>
#include <gio/gio.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static void file(const char*path,const char*data){assert(g_file_set_contents(path,data,-1,NULL));}
static void same(const char*path,const char*want){char*s=NULL;assert(g_file_get_contents(path,&s,NULL,NULL));assert(!strcmp(s,want));g_free(s);}
static void contains(const char*path,const char*want){char*s=NULL;assert(g_file_get_contents(path,&s,NULL,NULL));assert(strstr(s,want));g_free(s);}
int main(int argc,char**argv){
 if(argc==2&&!strcmp(argv[1],"--query")){
  const char*types[]={"x-scheme-handler/http","x-scheme-handler/https","text/html"};
  for(size_t i=0;i<G_N_ELEMENTS(types);i++){GAppInfo*a=g_app_info_get_default_for_type(types[i],false);assert(a&&!strcmp(g_app_info_get_id(a),"browser.desktop"));g_object_unref(a);}return 0;
 }
 char*root=g_dir_make_tmp("sangui-app-prefs-XXXXXX",NULL);assert(root);
 char*cfg=g_build_filename(root,"config",NULL),*sys=g_build_filename(root,"system",NULL),*data=g_build_filename(root,"data",NULL),*apps=g_build_filename(data,"applications",NULL);
 char*ua=g_build_filename(cfg,"autostart",NULL),*sa=g_build_filename(sys,"autostart",NULL);
 assert(g_mkdir_with_parents(ua,0700)==0&&g_mkdir_with_parents(sa,0700)==0&&g_mkdir_with_parents(apps,0700)==0);
 g_setenv("HOME",root,1);g_setenv("XDG_CONFIG_HOME",cfg,1);g_setenv("XDG_CONFIG_DIRS",sys,1);g_setenv("XDG_DATA_HOME",data,1);g_setenv("XDG_DATA_DIRS",data,1);g_setenv("XDG_CURRENT_DESKTOP","Hyprland",1);
 const char*desktop="[Desktop Entry]\nType=Application\nName=Inert Fixture Browser\nExec=/bin/true\nMimeType=x-scheme-handler/http;x-scheme-handler/https;text/html;\n";
 char*browser=g_build_filename(apps,"browser.desktop",NULL),*system=g_build_filename(sa,"browser.desktop",NULL),*startup=g_build_filename(ua,"browser.desktop",NULL),*ext=g_build_filename(ua,"external.desktop",NULL),*sentinel=g_build_filename(root,"untouched",NULL);
 char*cache=g_build_filename(apps,"mimeinfo.cache",NULL);file(cache,"[MIME Cache]\nx-scheme-handler/http=browser.desktop;\nx-scheme-handler/https=browser.desktop;\ntext/html=browser.desktop;\n");
 file(browser,desktop);file(system,desktop);file(ext,desktop);file(sentinel,"untouched\n");
 char*terminal=g_build_filename(apps,"terminal.desktop",NULL);
 file(terminal,"[Desktop Entry]\nType=Application\nName=Inert Terminal\nExec=/bin/true\nCategories=TerminalEmulator;\n");
 int32_t state[3];assert(app_pref_autostart_fact("browser.desktop",state)==0&&state[0]==0&&state[1]==1&&state[2]==1);
 GPtrArray*rows=app_pref_startup_list();assert(rows&&rows->len==2);
 bool saw_system=false,saw_external=false;for(guint i=0;i<rows->len;i++){AppPrefRow*r=g_ptr_array_index(rows,i);if(!strcmp(r->id,"browser.desktop")){assert(r->active&&r->editable);saw_system=true;}if(!strcmp(r->id,"external.desktop")){assert(r->active&&!r->editable);saw_external=true;}}
 assert(saw_system&&saw_external);g_ptr_array_unref(rows);
 AppPrefView view={0};app_pref_view_reset(&view,false);app_pref_view_prepare(&view,"");assert(app_pref_view_count(&view)==2);
 assert(app_pref_view_action(&view,1,"")==1&&view.mode==1);app_pref_view_prepare(&view,"no matches");assert(app_pref_view_count(&view)==0);
 assert(app_pref_view_action(&view,100,"changed after paint")==0);assert(app_pref_view_action(&view,2,"no matches")==1&&view.mode==0);
 app_pref_view_reset(&view,true);app_pref_view_prepare(&view,"");assert(app_pref_view_count(&view)==9);
 assert(app_pref_view_action(&view,100,"")==1&&view.mode==3&&view.role==0);app_pref_view_prepare(&view,"Fixture Browser");
 assert(app_pref_view_count(&view)==1);assert(app_pref_view_action(&view,100,"different query")==0&&view.mode==3);app_pref_view_clear(&view);
 rows=app_pref_catalog(0,"Fixture Browser");assert(rows&&rows->len==1&&!strcmp(((AppPrefRow*)g_ptr_array_index(rows,0))->id,"browser.desktop"));g_ptr_array_unref(rows);
 rows=app_pref_catalog(1,"");assert(rows&&rows->len==0);g_ptr_array_unref(rows);
 assert(app_pref_autostart_set("browser.desktop",false,false)!=0&&access(startup,F_OK)!=0);
 assert(app_pref_autostart_set("browser.desktop",false,true)==0);contains(startup,"Hidden=true");contains(startup,"X-Sangui-Managed=true");same(system,desktop);
 assert(app_pref_autostart_fact("browser.desktop",state)==0&&state[0]==2&&state[1]==1);
 assert(app_pref_autostart_set("browser.desktop",true,true)==0&&access(startup,F_OK)!=0);same(system,desktop);
 assert(g_unlink(system)==0);
 assert(app_pref_autostart_set("browser.desktop",true,true)==0);contains(startup,"Exec=/bin/true");contains(startup,"X-Sangui-Managed=true");
 assert(app_pref_autostart_set("browser.desktop",false,true)==0&&access(startup,F_OK)!=0);
 assert(app_pref_autostart_set("external.desktop",false,true)!=0);same(ext,desktop);
 assert(app_pref_autostart_set("../untouched.desktop",true,true)!=0);
 assert(symlink(sentinel,startup)==0);
 assert(app_pref_autostart_set("browser.desktop",true,true)!=0);same(sentinel,"untouched\n");assert(g_unlink(startup)==0);
 char*mime=g_build_filename(cfg,"mimeapps.list",NULL),*specific=g_build_filename(cfg,"hyprland-mimeapps.list",NULL);
 const char*original="# keep comment\n[Default Applications]\ntext/plain=editor.desktop;\nx-scheme-handler/http=old.desktop;\n[Added Associations]\ntext/plain=editor.desktop;\n";
 file(mime,original);
 assert(app_pref_default_set(0,"browser.desktop",false)!=0);same(mime,original);
 assert(app_pref_default_set(1,"browser.desktop",true)!=0);same(mime,original);
 assert(app_pref_default_set(0,"../browser.desktop",true)!=0);same(mime,original);
 file(specific,"[Default Applications]\nx-scheme-handler/https=old.desktop;\n");
 assert(app_pref_default_set(0,"browser.desktop",true)!=0);same(mime,original);assert(g_unlink(specific)==0);
 assert(app_pref_default_set(0,"browser.desktop",true)==0);
 contains(mime,"x-scheme-handler/http=browser.desktop;old.desktop;");contains(mime,"x-scheme-handler/https=browser.desktop;");contains(mime,"text/html=browser.desktop;");contains(mime,"text/plain=editor.desktop;");contains(mime,"# keep comment");char*current=app_pref_current(0);assert(!strcmp(current,"Inert Fixture Browser"));g_free(current);
 char*self=g_file_read_link("/proc/self/exe",NULL);assert(self);char*query[]={self,"--query",NULL};int status=0;
 assert(g_spawn_sync(NULL,query,NULL,0,NULL,NULL,NULL,NULL,&status,NULL)&&g_spawn_check_wait_status(status,NULL));g_free(self);
 char*bin=g_build_filename(root,"bin",NULL),*xte=g_build_filename(bin,"xdg-terminal-exec",NULL),*term_list=g_build_filename(cfg,"xdg-terminals.list",NULL),*term_specific=g_build_filename(cfg,"hyprland-xdg-terminals.list",NULL);
 assert(g_mkdir(bin,0700)==0);const char*oldpath=g_getenv("PATH");char*saved=g_strdup(oldpath?oldpath:"");g_setenv("PATH",bin,1);
 assert(app_pref_default_set(8,"terminal.desktop",true)!=0&&access(term_list,F_OK)!=0);
 file(xte,"");assert(g_chmod(xte,0700)==0);file(term_list,"# keep terminal choices\nold.desktop\n");
 file(term_specific,"old.desktop\n");assert(app_pref_default_set(8,"terminal.desktop",true)!=0);same(term_list,"# keep terminal choices\nold.desktop\n");assert(g_unlink(term_specific)==0);
 assert(app_pref_default_set(8,"terminal.desktop",true)==0);same(term_list,"terminal.desktop\n# keep terminal choices\nold.desktop\n");
 assert(app_pref_default_set(8,"terminal.desktop",true)==0);same(term_list,"terminal.desktop\n# keep terminal choices\nold.desktop\n");
 g_setenv("PATH",saved,1);g_free(saved);assert(g_unlink(terminal)==0&&g_unlink(xte)==0&&g_unlink(term_list)==0&&g_rmdir(bin)==0);
 g_free(terminal);g_free(bin);g_free(xte);g_free(term_list);g_free(term_specific);
 assert(g_unlink(mime)==0);assert(symlink(sentinel,mime)==0);
 assert(app_pref_default_set(0,"browser.desktop",true)!=0);same(sentinel,"untouched\n");assert(g_unlink(mime)==0);
 assert(g_unlink(ext)==0&&g_unlink(browser)==0&&g_unlink(cache)==0&&g_unlink(sentinel)==0);g_free(cache);
 assert(g_rmdir(ua)==0&&g_rmdir(sa)==0&&g_rmdir(apps)==0&&g_rmdir(cfg)==0&&g_rmdir(sys)==0&&g_rmdir(data)==0&&g_rmdir(root)==0);
 g_free(root);g_free(cfg);g_free(sys);g_free(data);g_free(apps);g_free(ua);g_free(sa);g_free(browser);g_free(system);g_free(startup);g_free(ext);g_free(sentinel);g_free(mime);g_free(specific);
 puts("PASS: real isolated XDG autostart precedence, owned mutations, transactional MIME defaults and unmanaged/symlink preservation");
}
