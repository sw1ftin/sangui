#include "../native/host.c"
#include <assert.h>
#include <glib/gstdio.h>
static void paint(uint64_t h){
 assert(sangui_shm_begin(h)==1);sangui_shm_fill(h,cfg_color(C_BG));sangui_shm_settings(h);assert(sangui_shm_present(h)==0);
}
static void click(uint64_t h,int x,int y){
 struct host*s=host(h);s->inside=true;s->px=x;s->py=y;s->pending=0;
 pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_PRESSED);
 pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_RELEASED);
 assert(s->pending&CLICK);sangui_shm_settings_event(h,CLICK);
}
int main(void){
 char*root=g_dir_make_tmp("sangui-app-prefs-ui-XXXXXX",NULL);assert(root);
 char*cfg=g_build_filename(root,"config",NULL),*sys=g_build_filename(root,"system",NULL),*data=g_build_filename(root,"data",NULL),*apps=g_build_filename(data,"applications",NULL);
 assert(g_mkdir_with_parents(cfg,0700)==0&&g_mkdir_with_parents(sys,0700)==0&&g_mkdir_with_parents(apps,0700)==0);
 g_setenv("HOME",root,1);g_setenv("XDG_CONFIG_HOME",cfg,1);g_setenv("XDG_CONFIG_DIRS",sys,1);g_setenv("XDG_DATA_HOME",data,1);g_setenv("XDG_DATA_DIRS",data,1);g_setenv("XDG_CURRENT_DESKTOP","Hyprland",1);
 char*desktop=g_build_filename(apps,"browser.desktop",NULL),*cache=g_build_filename(apps,"mimeinfo.cache",NULL);
 assert(g_file_set_contents(desktop,"[Desktop Entry]\nType=Application\nName=Fixture Browser\nExec=/bin/true\nMimeType=x-scheme-handler/http;x-scheme-handler/https;text/html;\n",-1,NULL));
 assert(g_file_set_contents(cache,"[MIME Cache]\nx-scheme-handler/http=browser.desktop;\nx-scheme-handler/https=browser.desktop;\ntext/html=browser.desktop;\n",-1,NULL));
 for(int i=0;i<30;i++){char*id=g_strdup_printf("fixture-%02d.desktop",i),*file=g_build_filename(apps,id,NULL),*body=g_strdup_printf("[Desktop Entry]\nType=Application\nName=Fixture %02d\nExec=/bin/true\n",i);assert(g_file_set_contents(file,body,-1,NULL));g_free(id);g_free(file);g_free(body);}
 cfg_load();uint64_t h=sangui_shm_preview(900,600);assert(h);struct host*s=host(h);sangui_shm_mode(h,3);
 sangui_shm_preview_settings_tab(h,25,0);assert(s->settings_tab==25);
 paint(h);int ox=settings_origin(s);click(h,ox+500,146);assert(s->setting_edit==190);paint(h);
 char*startup=g_build_filename(cfg,"autostart","browser.desktop",NULL);
 strcpy(s->edit_value,"no match yet");s->keycode=1;sangui_shm_settings_event(h,KEY);assert(access(startup,F_OK)!=0);
 strcpy(s->edit_value,"Fixture Browser");paint(h);click(h,ox+300,198);assert(access(startup,F_OK)==0&&!s->setting_edit);
 paint(h);click(h,ox+544,198);assert(access(startup,F_OK)!=0);
 for(int i=0;i<30;i++){char*id=g_strdup_printf("fixture-%02d.desktop",i),*file=g_build_filename(cfg,"autostart",id,NULL),*body=g_strdup_printf("[Desktop Entry]\nType=Application\nName=Fixture %02d\nExec=/bin/true\nX-Sangui-Managed=true\nX-Sangui-DesktopId=%s\n",i,id);assert(g_file_set_contents(file,body,-1,NULL)&&!chmod(file,0600));g_free(id);g_free(file);g_free(body);}
 app_pref_view_clear(&s->prefs);paint(h);assert(app_pref_view_count(&s->prefs)==30);prefs_select(s,0);paint(h);prefs_select(s,1);s->keycode=1;sangui_shm_settings_event(h,KEY);assert(app_pref_view_count(&s->prefs)==30&&!settings_prefs_presented(s,true));paint(h);prefs_scroll(s,400.5,true);paint(h);assert(s->prefs_scroll_painted==401);s->prefs.selected=10;
 char*retained=g_strdup(app_pref_view_text(&s->prefs,10,2));int hit=prefs_hit(s,ox+540,201);assert(hit>=100&&hit-100!=10);click(h,ox+540,201);paint(h);
 assert(app_pref_view_count(&s->prefs)==29&&s->prefs_scroll_painted==401&&!strcmp(retained,app_pref_view_text(&s->prefs,s->prefs.selected,2)));g_free(retained);
 prefs_scroll(s,480.,true);prefs_scroll(s,480.,true);paint(h);int old_end=s->prefs_scroll_painted;hit=prefs_hit(s,ox+540,205);assert(hit>=100);click(h,ox+540,205);paint(h);assert(app_pref_view_count(&s->prefs)==28&&s->prefs_scroll_painted==old_end-46&&s->prefs_scroll_painted==prefs_content(s)-prefs_viewport(s));
 for(int i=0;i<30;i++){char*id=g_strdup_printf("fixture-%02d.desktop",i),*file=g_build_filename(apps,id,NULL),*start=g_build_filename(cfg,"autostart",id,NULL);g_remove(start);g_remove(file);g_free(id);g_free(file);g_free(start);}
 sangui_shm_preview_settings_tab(h,26,0);assert(s->settings_tab==26);paint(h);
 s->prefs_axis_delta=17.5;pointer_axis_source(s,NULL,WL_POINTER_AXIS_SOURCE_FINGER);pointer_axis_frame(s,NULL);assert(!s->prefs_axis_delta);paint(h);assert(s->prefs_scroll_painted==18&&!s->prefs_scroll_active);prefs_select(s,0);paint(h);assert(s->prefs_scroll_painted==0);
 click(h,ox+350,198);assert(s->setting_edit==190);strcpy(s->edit_value,"Fixture Browser");paint(h);click(h,ox+300,198);
 char*mime=g_build_filename(cfg,"mimeapps.list",NULL);char*text=NULL;assert(g_file_get_contents(mime,&text,NULL,NULL));
 assert(strstr(text,"x-scheme-handler/http=browser.desktop;")&&strstr(text,"x-scheme-handler/https=browser.desktop;")&&strstr(text,"text/html=browser.desktop;"));g_free(text);
 sangui_shm_close(h);cfg_close();
 char*sc=g_build_filename(cfg,"sangui","config.ini",NULL),*sd=g_build_filename(cfg,"sangui",NULL),*ua=g_build_filename(cfg,"autostart",NULL);
 g_remove(sc);g_rmdir(sd);g_rmdir(ua);g_remove(mime);g_remove(desktop);g_remove(cache);g_rmdir(apps);g_rmdir(data);g_rmdir(sys);g_rmdir(cfg);g_rmdir(root);
 g_free(root);g_free(cfg);g_free(sys);g_free(data);g_free(apps);g_free(desktop);g_free(cache);g_free(startup);g_free(mime);g_free(sc);g_free(sd);g_free(ua);
 puts("PASS: real native Settings pointer Add/toggle/default role picker, stale query rejection and isolated config transaction");
}
