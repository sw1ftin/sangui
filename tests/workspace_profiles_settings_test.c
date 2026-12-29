#include "../native/host.c"
#include <assert.h>
#include <glib/gstdio.h>
static void paint(uint64_t h){assert(sangui_shm_begin(h)>0);sangui_shm_fill(h,cfg_color(C_BG));sangui_shm_settings(h);assert(!sangui_shm_present(h));}
static void click(uint64_t h,int x,int y){struct host*s=host(h);s->click_x=settings_origin(s)+x;s->click_y=y;s->click_button=0x110;s->workspace_click_generation=workspace_painted_current(s)?s->workspace_generation:0;sangui_shm_settings_event(h,CLICK);}
static int execute(uint64_t h,int expected,int dnd,int*id,int*applied){int in[2],out[2];assert(sangui_shm_workspace_intent(h,in,2)==1&&in[0]==expected);int rc=sangui_shm_workspace_execute(h,in[0],in[1],dnd,out,2);*id=out[0];*applied=out[1];return rc;}
int main(int argc,char**argv){
 char*root=g_dir_make_tmp("sangui-workspace-settings-XXXXXX",NULL);assert(root);g_setenv("XDG_CONFIG_HOME",root,1);cfg_load();typography_sync();
 uint64_t h=sangui_shm_preview_scaled(900,680,1);assert(h);sangui_shm_mode(h,3);sangui_shm_preview_settings_tab(h,SG_WORKSPACE_PROFILES,0);paint(h);
 int id,applied,none[2];struct host*s=host(h);
 /* Geometry changed without a new presentation, even if a pending click still names the old position. */
 s->width=860;click(h,30,150);assert(!sangui_shm_workspace_intent(h,none,2));s->width=900;paint(h);
 s->height=410;paint(h);click(h,30,150);assert(!sangui_shm_workspace_intent(h,none,2));s->height=680;paint(h);
 click(h,30,150);s->scale=2;assert(!sangui_shm_workspace_intent(h,none,2));s->scale=1;paint(h);
 click(h,30,150);int stale[2];assert(sangui_shm_workspace_intent(h,stale,2)==1);s->height=640;assert(sangui_shm_workspace_execute(h,stale[0],stale[1],0,none,2)<0);s->height=680;paint(h);
 s->click_x=settings_origin(s)+30;s->click_y=150;s->click_button=0x110;s->workspace_click_generation=s->workspace_generation;workspace_invalidate(s);paint(h);sangui_shm_settings_event(h,CLICK);assert(!sangui_shm_workspace_intent(h,none,2));
 assert(sangui_shm_workspace_execute(h,6,0,0,none,2)<0);paint(h);
 assert(sangui_shm_begin(h)>0);sangui_shm_fill(h,cfg_color(C_BG));sangui_shm_settings(h);click(h,30,150);assert(!sangui_shm_workspace_intent(h,none,2));assert(!sangui_shm_present(h));
 click(h,30,150);assert(execute(h,6,0,&id,&applied)==1&&id==1&&applied==-1);paint(h);
 click(h,172,150);assert(execute(h,7,0,&id,&applied)==1&&id==2&&applied==-1);assert(!strcmp(cfg_wallpaper_name(),"Pulse"));paint(h);
 click(h,400,610);assert(execute(h,1,0,&id,&applied)==2&&id==2&&applied==1);assert(!strcmp(cfg_wallpaper_name(),"Pulse Angular"));paint(h);
 click(h,400,610);assert(!sangui_shm_workspace_intent(h,none,2));
 workspace_key(s,2);assert(!sangui_shm_workspace_intent(h,none,2)&&!strcmp(cfg_wallpaper_name(),"Pulse Angular"));s->keycode=1;s->workspace_key_generation=s->workspace_generation;sangui_shm_settings_event(h,KEY);assert(!sangui_shm_workspace_intent(h,none,2));paint(h);
 click(h,250,610);assert(execute(h,3,1,&id,&applied)==1&&id==3&&applied==-1);paint(h);
 click(h,400,610);assert(execute(h,1,1,&id,&applied)==2&&id==3&&applied==0&&!strcmp(cfg_wallpaper_name(),"Pulse"));paint(h);
 if(argc>1)assert(!sangui_shm_save(h,(const uint8_t*)argv[1],strlen(argv[1])));sangui_shm_close(h);
 h=sangui_shm_preview_scaled(600,480,2);assert(h);sangui_shm_mode(h,3);sangui_shm_preview_settings_tab(h,SG_WORKSPACE_PROFILES,0);paint(h);click(h,30,242);paint(h);
 if(argc>2)assert(!sangui_shm_save(h,(const uint8_t*)argv[2],strlen(argv[2])));sangui_shm_close(h);
 for(int i=0;i<9;i++)assert(cfg_workspace_action(5,0,0,none)==1);
 h=sangui_shm_preview_scaled(600,480,1);assert(h);sangui_shm_mode(h,3);sangui_shm_preview_settings_tab(h,SG_WORKSPACE_PROFILES,0);paint(h);s=host(h);
 s->px=50;s->py=230;s->scroll_axis_y=17;pointer_axis_source(s,NULL,WL_POINTER_AXIS_SOURCE_FINGER);pointer_axis_frame(s,NULL);assert(s->workspace_scroll==17&&!s->workspace_scroll_active&&!workspace_presentation_matches(s));paint(h);
 s->scroll_axis_y=30;pointer_axis_source(s,NULL,WL_POINTER_AXIS_SOURCE_WHEEL);pointer_axis_frame(s,NULL);assert(s->workspace_scroll_active&&s->workspace_scroll==17&&!workspace_presentation_matches(s));
 int duration=workspace_scroll_duration();assert(duration>0);uint64_t started=s->workspace_scroll_started;workspace_scroll_tick(s,s->workspace_meta[0],started+(uint64_t)duration/2);assert(s->workspace_scroll>17&&s->workspace_scroll<107);workspace_scroll_tick(s,s->workspace_meta[0],started+(uint64_t)duration);assert(s->workspace_scroll==107&&!s->workspace_scroll_active);paint(h);
 s->scroll_axis_y=-19;pointer_axis_source(s,NULL,WL_POINTER_AXIS_SOURCE_FINGER);pointer_axis_frame(s,NULL);assert(s->workspace_scroll==88&&!s->workspace_scroll_active);paint(h);sangui_shm_close(h);cfg_close();
 char*dir=g_build_filename(root,"sangui",NULL),*path=g_build_filename(dir,"config.ini",NULL);g_remove(path);g_rmdir(dir);g_rmdir(root);g_free(path);g_free(dir);g_free(root);
 g_print("PASS: actual Settings page manual preset/selection/clone/apply and DND intent, no implicit application; native 1x/2x preview; direct finger/eased wheel pixel motion\n");
}
