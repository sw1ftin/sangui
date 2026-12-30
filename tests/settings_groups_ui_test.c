#include "../native/host.c"
#include <assert.h>
#include <glib/gstdio.h>
extern int32_t sangui_shm_update_hint(int32_t,int32_t,int32_t,int32_t,uint8_t*,uint64_t);
static void click(struct host*s,int x,int y){s->click_x=x;s->click_y=y;s->click_button=0x110;sangui_shm_settings_event((uintptr_t)s,CLICK);}
static void updates_paint(struct host*s){uint64_t h=(uintptr_t)s;assert(sangui_shm_begin(h)==1);sangui_shm_settings(h);assert(sangui_shm_present(h)==0);}
static void updates_click(struct host*s,int x,int y){s->inside=true;s->px=x;s->py=y;s->pending=0;pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_PRESSED);pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_RELEASED);if(s->pending&CLICK)sangui_shm_settings_event((uintptr_t)s,CLICK);}

int main(int argc,char**argv){
 char*root=g_dir_make_tmp("sangui-settings-ui-XXXXXX",NULL); assert(root);g_setenv("XDG_CONFIG_HOME",root,1);cfg_load();
 uint64_t handle=sangui_shm_preview(900,680);assert(handle);struct host*s=host(handle);sangui_shm_mode(handle,3);s->inside=true;
 if(argc==3&&settings_places_available()){
   assert(cfg_start_place_set("custom-projects","Projects","/tmp","folder")==0);
   settings_navigate(s,SG_PLACES,0);if(!strcmp(argv[1],"form"))settings_place_edit(s,"custom-projects");
   s->inside=false;assert(sangui_shm_begin(handle)==1);sangui_shm_fill(handle,cfg_color(C_BG));sangui_shm_settings(handle);assert(sangui_shm_present(handle)==0);
   assert(sangui_shm_save(handle,(const uint8_t*)argv[2],strlen(argv[2]))==0);sangui_shm_close(handle);icons_clear();cfg_close();return 0;
 }
 assert(!settings_picker_kind(SET_INPUT_INSPECT)&&!settings_picker_kind(SET_DISPLAY_INSPECT));
 assert(settings_group_for_page(SG_PHYSICAL_DISPLAYS)==SG_DISPLAY_GROUP&&settings_group_first_page(SG_DISPLAY_GROUP)==SG_PHYSICAL_DISPLAYS);
 assert(settings_search_page(104)==SG_INPUT&&settings_search_page(105)==SG_PHYSICAL_DISPLAYS);
 assert(settings_group_page_count(SG_TOOLS_GROUP)==7&&settings_group_page(SG_TOOLS_GROUP,5)==SG_GOOGLE_CALENDAR&&settings_group_page(SG_TOOLS_GROUP,6)==SG_WEATHER);
 settings_navigate(s,SG_GOOGLE_CALENDAR,0);assert(settings_nav_hit(s,settings_origin(s)+20+6*80+20,80)==20200+SG_WEATHER);
 settings_navigate(s,SG_WEATHER,0);assert(settings_nav_hit(s,settings_origin(s)+20+5*80+20,80)==20200+SG_GOOGLE_CALENDAR);
 assert(settings_group_page_count(SG_DEVICES_GROUP)==7&&settings_group_page(SG_DEVICES_GROUP,6)==SG_GAMING);
 settings_navigate(s,SG_GAMING,0);s->games_preview=1;updates_paint(s);
 assert(s->games_draw_state==GAMES_ABSENT&&s->games_present_state==GAMES_ABSENT);
 struct setting_hit fake_game={.code=SET_GAMES_ENABLE,.kind=SETTING_ACTION,.row=0};
 assert(!setting_activate(s,&fake_game,0,true)); /* Preview never writes. */
 char *game_root=g_build_filename(root,"sangui",NULL);assert(games_export_status(game_root)==GAMES_ABSENT);
 /* The only external effect here is the owned synthetic XDG file. The fake
  * display is never dereferenced; no Hyprland socket or commands are used. */
 g_setenv("HYPRLAND_INSTANCE_SIGNATURE","synthetic",TRUE);g_unsetenv("NIRI_SOCKET");g_unsetenv("MANGO_INSTANCE_SIGNATURE");g_unsetenv("WAYLAND_SOCKET");
 /* Actual geometry paths erase old intents even when geometry returns to the
  * previous dimensions or scale before the next presentation. */
 uint64_t prior=s->games_generation;s->games_pressed_generation=s->games_key_generation=prior;s->settings_press_active=true;s->pending|=CLICK|KEY;
 sangui_shm_preview_resize(handle,600,460);sangui_shm_preview_resize(handle,900,680);
 assert(!s->settings_present_valid&&!s->games_pressed_generation&&!s->games_key_generation&&!(s->pending&(CLICK|KEY))&&!s->settings_press_active&&s->settings_press_cancelled&&s->games_generation!=prior);
 updates_paint(s);assert(s->settings_present_valid);prior=s->games_generation;s->games_pressed_generation=s->games_key_generation=prior;s->settings_press_active=true;s->pending|=CLICK|KEY;
 s->outputs[0].entered=true;s->outputs[0].scale=2;recompute_scale(s);s->outputs[0].entered=false;recompute_scale(s);
 assert(s->scale==1&&!s->settings_present_valid&&!s->games_pressed_generation&&!s->games_key_generation&&!(s->pending&(CLICK|KEY))&&!s->settings_press_active&&s->games_generation!=prior);
 updates_paint(s);assert(s->settings_present_valid);s->settings_press_cancelled=false;
 s->display=(struct wl_display*)(uintptr_t)1;s->settings_nav_frames=false;
 s->games_present_selected=1;s->games_key_generation=s->games_generation;assert(!setting_activate(s,&fake_game,0,true)&&games_export_status(game_root)==GAMES_ABSENT);
 s->games_present_selected=0;s->games_key_generation=s->games_generation;s->settings_present_scale=s->scale+1;assert(!setting_activate(s,&fake_game,0,true)&&games_export_status(game_root)==GAMES_ABSENT);
 s->settings_present_scale=s->scale;s->settings_pressed_page=SG_GAMING;s->settings_pressed=22000+SET_GAMES_ENABLE;s->games_press_state=GAMES_DISABLED;s->games_pressed_generation=s->games_generation;
 assert(!setting_activate(s,&fake_game,0,false)&&games_export_status(game_root)==GAMES_ABSENT);
 s->games_press_state=GAMES_ABSENT;s->games_pressed_generation=s->games_generation+1;assert(!setting_activate(s,&fake_game,0,false)&&games_export_status(game_root)==GAMES_ABSENT);
 s->games_pressed_generation=s->games_generation;assert(!setting_activate(s,&fake_game,0,false)&&games_export_status(game_root)==GAMES_ENABLED&&!s->settings_present_valid);
 s->display=NULL;g_unsetenv("HYPRLAND_INSTANCE_SIGNATURE");
 char *game_file=g_build_filename(game_root,"generated","games.lua",NULL),*game_dir=g_build_filename(game_root,"generated",NULL);assert(!g_remove(game_file)&&!g_rmdir(game_dir));g_free(game_file);g_free(game_dir);g_free(game_root);
 s->games_preview=0;settings_navigate(s,SG_PROFILE,0);
 assert(settings_group_page_count(SG_PROFILE_GROUP)==2&&settings_group_page(SG_PROFILE_GROUP,1)==SG_WORKSPACE_PROFILES);
 assert(settings_nav_hit(s,20,84+6*48+5)==20100+SG_DISPLAY_GROUP);click(s,20,84+6*48+5);assert(s->settings_tab==SG_PHYSICAL_DISPLAYS);
 assert(!setting_apply(s,SET_DISPLAY_INSPECT,1,1));
 // The actual Settings instance owns the draft and linked advertised dropdowns.
 int display_origin=settings_origin(s);assert(s->embedded_display[0]==1&&s->embedded_display[1]==0&&s->embedded_display[2]==0);
 click(s,display_origin+350,384);assert(s->embedded_display[3]==2);
 s->keycode=3;assert(sangui_shm_settings_event(handle,KEY)==1);s->keycode=1;
 assert(sangui_shm_settings_event(handle,KEY)==1&&s->embedded_display[2]==2&&s->embedded_display[3]==0);
 click(s,display_origin+350,438);assert(s->embedded_display[3]==3);
 s->keycode=3;sangui_shm_settings_event(handle,KEY);s->keycode=1;
 assert(sangui_shm_settings_event(handle,KEY)==1&&s->embedded_display[2]==2);
 click(s,display_origin+350,336);assert(s->embedded_display[3]==0); /* never discard a staged mode to select another output */
 click(s,display_origin+510,s->height-68);assert(!s->embedded_guard_owner&&s->embedded_display[19]==0); /* fixture Apply unavailable */
 click(s,display_origin+380,s->height-68);assert(s->embedded_display[2]==0);
 click(s,display_origin+350,336);assert(s->embedded_display[3]==1);
 s->keycode=3;sangui_shm_settings_event(handle,KEY);s->keycode=1;
 assert(sangui_shm_settings_event(handle,KEY)==1&&s->embedded_display[1]==1&&s->embedded_display[2]==0);
 click(s,display_origin+350,438);s->keycode=3;sangui_shm_settings_event(handle,KEY);s->keycode=1;
 assert(sangui_shm_settings_event(handle,KEY)==1&&s->embedded_display[2]==1);
 click(s,display_origin+350,475);assert(s->embedded_display[3]==4&&s->embedded_display[5]==2);
 s->keycode=3;sangui_shm_settings_event(handle,KEY);s->keycode=1;assert(sangui_shm_settings_event(handle,KEY)==1&&s->embedded_display[9]==320);
 click(s,display_origin+350,520);assert(s->embedded_display[3]==5&&s->embedded_display[5]==0);
 s->keycode=3;sangui_shm_settings_event(handle,KEY);s->keycode=1;assert(sangui_shm_settings_event(handle,KEY)==1&&s->embedded_display[10]==1);
 extern int32_t sangui_shm_display_number(int32_t,int32_t);assert(sangui_shm_display_number(1,5)==0); // draft does not mutate the snapshot
 embedded_display_refresh(s,4);click(s,display_origin+350,384);assert(s->embedded_display[3]==2);
 embedded_display_scroll_to(s,83.,100,false);assert(s->embedded_scroll_active&&s->embedded_display[4]==0);
 embedded_display_scroll_tick(s,115);assert(s->embedded_display[4]>0&&s->embedded_display[4]<83);
 embedded_display_scroll_to(s,56.,115,false);embedded_display_scroll_tick(s,10000);assert(!s->embedded_scroll_active&&s->embedded_display[4]==139);
 embedded_display_scroll_to(s,-1000.,10001,true);assert(!s->embedded_scroll_active&&s->embedded_display[4]==0);
 s->scroll_axis_y=17.5;pointer_axis_source(s,NULL,WL_POINTER_AXIS_SOURCE_FINGER);pointer_axis_frame(s,NULL);assert(s->embedded_display[4]==18&&!s->embedded_scroll_active&&!s->scroll_axis_y);embedded_display_scroll_to(s,-1000.,10002,true);
 s->settings_press_active=true;s->pointer_pressed=true;pointer_axis(s,NULL,0,WL_POINTER_AXIS_VERTICAL_SCROLL,wl_fixed_from_int(9));assert(s->settings_press_cancelled);pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_RELEASED);assert(!s->settings_press_cancelled&&s->embedded_display[3]==2);
 embedded_display_refresh(s,4);click(s,display_origin+350,384);assert(s->embedded_display[3]==2);
 s->display=(struct wl_display*)(uintptr_t)1;assert(!embedded_display_target(s,display_origin+350,200));embedded_display_mark_painted(s);
 int hit_x=0,hit_y=0,hit=0;for(int y=130;y<s->height-40&&!hit;y+=4)for(int x=display_origin+300;x<display_origin+570;x+=4){int t=embedded_display_target(s,x,y);if(t>=1000&&t<1004){hit=t;hit_x=x;hit_y=y;break;}}
 assert(hit);s->embedded_display[4]=72;assert(embedded_display_target(s,hit_x,hit_y)==hit);embedded_display_mark_painted(s);assert(embedded_display_target(s,hit_x,hit_y)==hit+2);
 s->embedded_display[3]=0;assert(!embedded_display_target(s,hit_x,hit_y));s->display=NULL;
 embedded_display_refresh(s,0);
 s->embedded_display[19]=ED_CONFIRM;s->embedded_display[20]=5;
 assert(!sangui_shm_embedded_display_action(11,s->height,s->embedded_display,G_N_ELEMENTS(s->embedded_display)));
 s->embedded_display[21]=1;assert(sangui_shm_embedded_display_action(11,s->height,s->embedded_display,G_N_ELEMENTS(s->embedded_display))==5);
 s->embedded_display[20]=0;assert(!sangui_shm_embedded_display_action(11,s->height,s->embedded_display,G_N_ELEMENTS(s->embedded_display)));
 assert(sangui_shm_embedded_display_action(10,s->height,s->embedded_display,G_N_ELEMENTS(s->embedded_display))==4);
 embedded_display_refresh(s,0);
 int32_t initial_x=s->embedded_display[7],initial_y=s->embedded_display[8];
 assert(sangui_shm_embedded_display_drag_begin(100,s->height,s->embedded_display,G_N_ELEMENTS(s->embedded_display)));
 assert(sangui_shm_embedded_display_drag_move(25,18,s->height,s->embedded_display,G_N_ELEMENTS(s->embedded_display)));
 s->embedded_display[18]=1;assert(!sangui_shm_embedded_display_action(11,s->height,s->embedded_display,G_N_ELEMENTS(s->embedded_display)));s->embedded_display[18]=0;
 assert(s->embedded_display[7]!=initial_x||s->embedded_display[8]!=initial_y);
 assert(sangui_shm_embedded_display_drag_end(0,s->embedded_display,G_N_ELEMENTS(s->embedded_display)));
 assert(s->embedded_display[7]==initial_x&&s->embedded_display[8]==initial_y);
 assert(sangui_shm_embedded_display_drag_begin(100,s->height,s->embedded_display,G_N_ELEMENTS(s->embedded_display)));
 assert(sangui_shm_embedded_display_drag_move(25,18,s->height,s->embedded_display,G_N_ELEMENTS(s->embedded_display)));
 assert(sangui_shm_embedded_display_drag_end(1,s->embedded_display,G_N_ELEMENTS(s->embedded_display)));
 assert(sangui_shm_display_number(0,1)==initial_x&&sangui_shm_display_number(0,2)==initial_y);
 embedded_display_refresh(s,0);
 int px=0,py=0;for(int y=155;y<310&&!px;y+=4)for(int x=display_origin+30;x<display_origin+570;x+=4)if(embedded_display_target(s,x,y)==100){px=x;py=y;break;}
 assert(px>0);s->px=px;s->py=py;s->inside=true;pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_PRESSED);assert(s->embedded_display[11]);
 pointer_motion(s,NULL,0,wl_fixed_from_int(px+32),wl_fixed_from_int(py+21));assert(s->embedded_drag_moved);
 pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_RELEASED);assert(!s->embedded_display[11]&&(s->embedded_display[7]!=initial_x||s->embedded_display[8]!=initial_y));
 embedded_display_refresh(s,0);


 assert(settings_group_for_page(SG_INPUT)==SG_TOOLS_GROUP);
 uint8_t absent_page[32];assert(!sangui_shm_host_nav_meta(1,999,absent_page,sizeof absent_page));
 for(int page=0;page<(int)G_N_ELEMENTS(sg_pages);page++)if(!sg_pages[page].title){assert(settings_group_for_page(page)==-1);assert(!sangui_shm_host_nav_meta(1,page,absent_page,sizeof absent_page));}
 settings_navigate(s,SG_INPUT,0);int input_origin=settings_origin(s);assert(s->embedded_input[0]==1&&s->embedded_input[1]==0&&s->embedded_input[2]==0);
 click(s,input_origin+350,130);assert(s->embedded_input[1]==2&&s->embedded_input[2]==2);
 click(s,input_origin+350,175);assert(s->embedded_input[3]==1);
 s->keycode=3;assert(sangui_shm_settings_event(handle,KEY)==1);s->keycode=1;assert(sangui_shm_settings_event(handle,KEY)==1&&s->embedded_input[2]==3);
 click(s,input_origin+200,130);assert(s->embedded_input[1]==1&&s->embedded_input[2]==-1);
 embedded_input_refresh(s,4,0);click(s,input_origin+350,175);assert(s->embedded_input[3]==1);
 embedded_input_scroll_to(s,83.,100,false);assert(s->input_scroll_active&&s->embedded_input[5]==0);
 embedded_input_scroll_tick(s,115);assert(s->embedded_input[5]>0&&s->embedded_input[5]<83);
 embedded_input_scroll_to(s,56.,115,false);embedded_input_scroll_tick(s,10000);assert(!s->input_scroll_active&&s->embedded_input[5]==139);
 embedded_input_scroll_to(s,-1000.,10001,true);assert(s->embedded_input[5]==0);
 s->scroll_axis_y=17.5;pointer_axis_source(s,NULL,WL_POINTER_AXIS_SOURCE_FINGER);pointer_axis_frame(s,NULL);assert(s->embedded_input[5]==18&&!s->input_scroll_active&&!s->scroll_axis_y);embedded_input_scroll_to(s,-1000.,10002,true);
 s->display=(struct wl_display*)(uintptr_t)1;assert(!embedded_input_target(s,input_origin+350,220));embedded_input_mark_painted(s);int input_hit=embedded_input_target(s,input_origin+350,216);assert(input_hit>=1000);
 s->embedded_input[5]=72;assert(embedded_input_target(s,input_origin+350,216)==input_hit);embedded_input_mark_painted(s);assert(embedded_input_target(s,input_origin+350,216)==input_hit+2);s->display=NULL;
 click(s,input_origin+20,130);assert(!s->embedded_input[3]);sangui_shm_preview_resize(handle,600,460);embedded_input_scroll_reset(s);embedded_input_scroll_to(s,90.,100,true);assert(s->embedded_input[4]>0);sangui_shm_preview_resize(handle,900,680);
 embedded_input_refresh(s,2,0);assert(s->embedded_input[0]==-1);embedded_input_refresh(s,3,0);assert(s->embedded_input[0]==1);
 assert(!setting_apply(s,SET_INPUT_INSPECT,1,1));
 assert(settings_nav_hit(s,20,90)==20100);assert(settings_nav_hit(s,20,135)==20101);
 click(s,20,90);assert(s->settings_tab==SG_PROFILE);
 assert(sangui_shm_begin(handle)==1);sangui_shm_settings(handle);sangui_shm_setting_begin(handle);
 sangui_shm_setting_register(handle,SET_PROFILE_NAME,SETTING_TEXT,0,544,232,260,32);
 sangui_shm_setting_register(handle,SET_PROFILE_AVATAR,SETTING_TEXT,1,544,288,260,32);
 sangui_shm_setting_register(handle,SET_PROFILE_GREETING,SETTING_TOGGLE,2,544,344,260,32);assert(sangui_shm_present(handle)==0);
 click(s,700,245);assert(s->setting_edit==SET_PROFILE_NAME);strcpy(s->edit_value,"Fixture");
 s->keycode=1;assert(sangui_shm_settings_event(handle,KEY)==1);char*name=cfg_profile_name();assert(!strcmp(name,"Fixture"));g_free(name);s->setting_visual=false;
 sangui_shm_preview_settings_search(handle,(const uint8_t*)"clipboard",9);assert(settings_content_hidden(s));
 /* Explicit Blood result from the frozen fixture verifies native commit/routing only. */
 uint8_t folded[1024];assert(sangui_shm_settings_search_query(handle,folded,sizeof folded)==9);
 int32_t hits[]={48,54};assert(settings_search_page(hits[0])==SG_SERVICES&&settings_search_row(hits[0])==3);
 strcpy(s->query,"other");assert(sangui_shm_settings_search_commit(handle,hits,2)==0&&settings_search_refresh(s)==0);
 strcpy(s->query,"clipboard");assert(sangui_shm_settings_search_query(handle,folded,sizeof folded)==9);
 assert(sangui_shm_settings_search_commit(handle,hits,2)==1);
 s->keycode=1;assert(sangui_shm_settings_event(handle,KEY)==1&&s->settings_tab==SG_SERVICES&&s->selected==3);
 uint8_t hint[128];assert(sangui_shm_update_hint(2,2,0,0,hint,sizeof hint)>0&&strstr((char*)hint,"managed installs"));
 assert(sangui_shm_update_hint(6,2,0,0,hint,sizeof hint)>0&&strstr((char*)hint,"Install manually"));
 assert(sangui_shm_update_hint(8,2,0,1,hint,sizeof hint)>0&&strstr((char*)hint,"Restart safely"));
 // Updates navigation and disabled staging target are handled by the real Settings callback.
 settings_navigate(s,SG_UPDATES,0);updates_paint(s);assert(updates_revision()>0&&settings_update_target(s,settings_origin(s)+40,300)==1);updates_fixture(1);
 assert(sangui_shm_begin(handle)==1);sangui_shm_settings(handle);assert(sangui_shm_present(handle)==0);
 int update_origin=settings_origin(s);s->inside=true;updates_paint(s);
 assert(zone(s,update_origin+40,300)==26001);
 assert(zone(s,update_origin+260,300)<0);
 updates_click(s,update_origin+260,300);assert(updates_status()==UPDATE_READY);
 updates_fixture(3);assert(zone(s,update_origin+260,300)<0);updates_paint(s);assert(zone(s,update_origin+260,300)==26002);
 updates_fixture(2);updates_paint(s);assert(zone(s,update_origin+40,300)<0&&zone(s,update_origin+260,300)<0);
 updates_fixture(8);updates_paint(s);assert(zone(s,update_origin+260,300)==26003);
 updates_click(s,update_origin+260,300);assert(updates_status()==UPDATE_STAGED); /* no real staged digest in UI fixture */
 updates_fixture(10);assert(!settings_update_target(s,update_origin+40,300));s->keycode=1;sangui_shm_settings_event(handle,KEY);assert(!sangui_shm_update_restart_pending());updates_paint(s);assert(zone(s,update_origin+40,300)==26004&&zone(s,update_origin+260,300)<0);
 recording_sessions=1;assert(settings_restart_blocked(s));settings_update_request(s,4);assert(strstr(s->notice,"active operation")&&!sangui_shm_update_restart_pending());recording_sessions=0;s->notice[0]=0;
 sangui_shm_google_write_active(1);assert(settings_restart_blocked(s));settings_update_request(s,4);assert(strstr(s->notice,"Google update")&&!sangui_shm_update_restart_pending());sangui_shm_google_write_active(0);assert(!settings_restart_blocked(s));s->notice[0]=0;
 updates_fixture(12);updates_paint(s);assert(sangui_shm_host_update_content()>update_scroll_viewport(s));
 s->update_axis_delta=17.5;pointer_axis_source(s,NULL,WL_POINTER_AXIS_SOURCE_FINGER);pointer_axis_frame(s,NULL);assert(!s->update_axis_delta);assert(s->update_scroll==17.5&&!s->update_scroll_active);
 if(cfg_animation_scheme()<2&&cfg_animation_enabled(MOTION_HOVER)){s->update_axis_delta=12.;pointer_axis_source(s,NULL,WL_POINTER_AXIS_SOURCE_WHEEL);pointer_axis_frame(s,NULL);assert(s->update_scroll_active);s->update_scroll_at-=cfg_animation_effective_ms(MOTION_HOVER)+1;update_scroll_tick(s);assert(!s->update_scroll_active&&s->update_scroll==53.5);}
 assert(sangui_shm_update_request(4,NULL,0)==0&&!sangui_shm_update_restart_pending());
 // A queued pointer action cannot enter a Plugin review or confirm a different generation.
 settings_navigate(s,SG_PLUGINS,0);updates_paint(s);int plugin_origin=settings_origin(s);s->inside=true;
 s->px=plugin_origin+500;s->py=s->height-130;s->pending=0;pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_PRESSED);assert(s->settings_press_active);
 uint64_t plugin_before=plugin_settings_revision(s->plugin_settings);assert(plugin_settings_move(s->plugin_settings,s->height,1));assert(plugin_settings_revision(s->plugin_settings)!=plugin_before);updates_paint(s);pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_RELEASED);assert(!(s->pending&CLICK));
 updates_click(s,plugin_origin+500,s->height-130);assert(plugin_settings_hit(s->plugin_settings,500,s->height-88,s->height)<0);
 updates_click(s,plugin_origin+500,s->height-88);assert(!plugin_settings_pending(s->plugin_settings));updates_paint(s);assert(plugin_settings_hit(s->plugin_settings,500,s->height-88,s->height)>=0);
 updates_click(s,plugin_origin+40,s->height-88);updates_paint(s);assert(plugin_settings_hit(s->plugin_settings,500,s->height-130,s->height)>=0);

 // The actual theme and motion callbacks preserve the displayed frame until Blood advances it.
 uint32_t old_palette[11],target_palette[11];sangui_shm_palette_target(old_palette,11);sangui_shm_palette_present(old_palette,11);
 settings_navigate(s,SG_THEMES,0);assert(sangui_shm_begin(handle)==1);sangui_shm_settings(handle);assert(sangui_shm_present(handle)==0);
 click(s,settings_origin(s)+40,242);assert(!strcmp(cfg_theme(),"Tundra"));sangui_shm_palette_target(target_palette,11);
 assert(target_palette[C_ACCENT]!=old_palette[C_ACCENT]&&cfg_color(C_ACCENT)==old_palette[C_ACCENT]);
 sangui_shm_palette_present(target_palette,11);assert(cfg_color(C_ACCENT)==target_palette[C_ACCENT]);
 settings_navigate(s,SG_STYLE,20);assert(sangui_shm_begin(handle)==1);sangui_shm_settings(handle);sangui_shm_setting_begin(handle);
 int origin=settings_origin(s);sangui_shm_setting_register(handle,SET_MOTION_SCHEME,SETTING_SELECT,1,origin+304,192,260,32);sangui_shm_setting_register(handle,139,SETTING_SELECT,20,origin+284,547,116,28);
 sangui_shm_setting_register(handle,149,SETTING_NUMBER,21,origin+430,547,134,28);assert(sangui_shm_present(handle)==0);
 click(s,origin+442,560);assert(cfg_animation_ms(MOTION_PALETTE)==210);
 click(s,origin+300,560);assert(s->setting_dropdown==139);s->keycode=2;assert(sangui_shm_settings_event(handle,KEY)==0);s->keycode=1;
 assert(sangui_shm_settings_event(handle,KEY)==1&&!cfg_animation_enabled(MOTION_PALETTE));
 assert(!cfg_set_animation_style(MOTION_PALETTE,1)&&!cfg_set_animation_ms(MOTION_PALETTE,220));
 click(s,origin+320,204);assert(s->setting_dropdown==SET_MOTION_SCHEME);
 s->keycode=3;for(int i=0;i<3;i++)assert(sangui_shm_settings_event(handle,KEY)==0);s->keycode=1;
 assert(sangui_shm_settings_event(handle,KEY)==1&&cfg_animation_scheme()==3&&!cfg_animation_enabled(MOTION_PALETTE));
 assert(!cfg_set_animation_scheme(0)&&cfg_animation_enabled(MOTION_PALETTE));
 assert(!cfg_set_theme(0));sangui_shm_palette_target(old_palette,11);sangui_shm_palette_present(old_palette,11);
 settings_navigate(s,SG_PANEL_BEHAVIOR,0);assert(!s->settings_advanced);
 assert(sangui_shm_begin(handle)==1);sangui_shm_settings(handle);sangui_shm_setting_begin(handle);
 sangui_shm_setting_register(handle,SET_DELAY,SETTING_NUMBER,4,658,408,146,32);assert(!s->setting_hit_count);assert(sangui_shm_present(handle)==0);
 click(s,300,260);assert(s->settings_advanced);
 assert(sangui_shm_begin(handle)==1);sangui_shm_settings(handle);sangui_shm_setting_begin(handle);
 sangui_shm_setting_register(handle,SET_DELAY,SETTING_NUMBER,4,658,408,146,32);assert(s->setting_hit_count==1);assert(sangui_shm_present(handle)==0);
 // A press on an advanced control must not activate an adjacent group.
 s->px=700;s->py=420;pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_PRESSED);
 s->px=20;s->py=90;s->pending=0;pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_RELEASED);
 assert(!(s->pending&CLICK)&&s->settings_tab==SG_PANEL_BEHAVIOR);
 // Native callback routes Night Light controls, not picker or theme actions.
 settings_navigate(s,SG_NIGHT,0);assert(cfg_night_value(0)==0);
 assert(sangui_shm_begin(handle)==1);sangui_shm_settings(handle);sangui_shm_setting_begin(handle);
 origin=settings_origin(s);
 sangui_shm_setting_register(handle,SET_NIGHT_MODE,SETTING_SELECT,0,origin+304,136,260,32);
 sangui_shm_setting_register(handle,SET_NIGHT_TEMP,SETTING_NUMBER,1,origin+418,192,146,32);
 sangui_shm_setting_register(handle,SET_NIGHT_START,SETTING_NUMBER,2,origin+418,248,146,32);
 sangui_shm_setting_register(handle,SET_NIGHT_END,SETTING_NUMBER,3,origin+418,304,146,32);
 assert(!settings_picker_kind(SET_NIGHT_MODE)&&!settings_picker_kind(SET_NIGHT_TEMP)&&!settings_picker_kind(SET_NIGHT_START)&&!settings_picker_kind(SET_NIGHT_END));
 assert(sangui_shm_present(handle)==0);
 click(s,origin+550,202);assert(cfg_night_value(1)==4200);
 click(s,origin+320,148);assert(s->setting_dropdown==SET_NIGHT_MODE);s->keycode=3;assert(sangui_shm_settings_event(handle,KEY)==0);assert(sangui_shm_settings_event(handle,KEY)==0);s->keycode=1;
 assert(sangui_shm_settings_event(handle,KEY)==1&&cfg_night_value(0)==2);
 click(s,origin+550,202);assert(cfg_night_value(1)==4300);
 click(s,origin+490,263);assert(s->setting_edit==SET_NIGHT_START);strcpy(s->edit_value,"21:45");s->keycode=1;assert(sangui_shm_settings_event(handle,KEY)==1&&cfg_night_value(2)==1305);
 assert(sangui_shm_settings_event(handle,0)==4);
 click(s,origin+490,315);assert(s->setting_edit==SET_NIGHT_END);strcpy(s->edit_value,"25:00");s->keycode=1;sangui_shm_settings_event(handle,KEY);assert(cfg_night_value(3)==420&&s->setting_edit==SET_NIGHT_END);
 s->setting_edit=0;assert(!cfg_set_night_value(0,0));
 // Native event routing consumes the Blood ordered selection and fallback action policy.
 settings_navigate(s,SG_LOCK,3);s->keycode=3;assert(sangui_shm_settings_event(handle,KEY)==1&&s->selected==10);
 assert(cfg_lock_setting(10)==1&&cfg_lock_setting(11)==5000);
 assert(sangui_shm_begin(handle)==1);sangui_shm_settings(handle);sangui_shm_setting_begin(handle);
 origin=settings_origin(s);
 sangui_shm_setting_register(handle,SET_LOCK_IDLE_HIDE,SETTING_TOGGLE,10,origin+304,354,260,28);
 sangui_shm_setting_register(handle,SET_LOCK_IDLE_DELAY,SETTING_NUMBER,11,origin+418,388,146,28);
 assert(sangui_shm_present(handle)==0);
 click(s,origin+550,365);assert(!cfg_lock_setting(10));
 click(s,origin+552,401);assert(cfg_lock_setting(11)==5000);
 click(s,origin+550,365);assert(cfg_lock_setting(10));
 click(s,origin+552,401);assert(cfg_lock_setting(11)==6000);
 click(s,origin+490,401);assert(s->setting_edit==SET_LOCK_IDLE_DELAY);strcpy(s->edit_value,"8500");
 s->keycode=1;assert(sangui_shm_settings_event(handle,KEY)==1&&cfg_lock_setting(11)==8500);
 assert(sangui_shm_settings_event(handle,0)==4); /* consume pending visual update */
 s->selected=11;s->settings_advanced=true;s->keycode=3;assert(sangui_shm_settings_event(handle,KEY)==1&&s->selected==4);
 s->keycode=7;assert(sangui_shm_settings_event(handle,KEY)==1&&!s->settings_advanced&&s->selected==0);
 // Both lock presentation selectors and desktop widget controls remain reachable after the compact Displays layout merge.
 settings_navigate(s,SG_DISPLAYS,0);assert(sangui_shm_begin(handle)==1);sangui_shm_settings(handle);sangui_shm_setting_begin(handle);
 origin=settings_origin(s);
 sangui_shm_setting_register(handle,SET_LOCK_OUTPUT_MODE,SETTING_SELECT,8,origin+304,237,260,26);
 sangui_shm_setting_register(handle,SET_LOCK_SECONDARY_OUTPUT,SETTING_SELECT,9,origin+304,273,260,26);
 sangui_shm_setting_register(handle,SET_DESKTOP_ENABLED,SETTING_TOGGLE,2,origin+304,356,260,26);assert(sangui_shm_present(handle)==0);
 assert(settings_body_row(s,240)==8&&settings_body_row(s,276)==9&&settings_body_row(s,361)==2);
 click(s,origin+330,246);assert(s->setting_dropdown==SET_LOCK_OUTPUT_MODE);s->keycode=3;sangui_shm_settings_event(handle,KEY);s->keycode=1;
 assert(sangui_shm_settings_event(handle,KEY)==1&&cfg_lock_setting(12)==1);
 click(s,origin+330,282);assert(s->setting_dropdown==SET_LOCK_SECONDARY_OUTPUT);s->keycode=3;sangui_shm_settings_event(handle,KEY);s->keycode=1;
 assert(sangui_shm_settings_event(handle,KEY)==1&&cfg_lock_setting(13)==1);
 int desktop=cfg_desktop_flag(0);click(s,origin+550,366);assert(cfg_desktop_flag(0)!=desktop);click(s,origin+550,366);assert(cfg_desktop_flag(0)==desktop);
 assert(!cfg_set_lock_setting(12,0)&&cfg_lock_setting(13)==1);assert(!cfg_set_lock_setting(13,0));
 settings_navigate(s,SG_WALLPAPER,0);click(s,settings_origin(s)+450,125);assert(s->video_settings&&s->selected==0);
 s->selected=6;s->keycode=1;assert(sangui_shm_settings_event(handle,KEY)==1&&!s->video_settings&&s->selected==5);
 s->keycode=1;assert(sangui_shm_settings_event(handle,KEY)==1&&s->video_settings&&s->selected==0);
 settings_navigate(s,SG_LANGUAGE,0);click(s,settings_origin(s)+36,238);assert(s->selected==1&&cfg_lang_mode()==1);
 assert(cfg_set_runner_position(RUNNER_TOP)==0);setting_open_dropdown(s,SET_RUNNER);s->keycode=2;assert(sangui_shm_settings_event(handle,KEY)==0&&s->setting_dropdown_selected==RUNNER_BOTTOM);
 s->keycode=1;assert(sangui_shm_settings_event(handle,KEY)==1&&!s->setting_dropdown&&cfg_runner_position()==RUNNER_BOTTOM);
 if(settings_places_available()){
   settings_navigate(s,SG_PLACES,0);settings_places_snapshot(s);int n=s->settings_place_count;
   assert(settings_place_change(s,24001));assert(s->settings_place_form);
   g_strlcpy(s->settings_place_label,"Test directory",sizeof s->settings_place_label);
   g_strlcpy(s->settings_place_path,root,sizeof s->settings_place_path);
   assert(settings_place_change(s,24003));assert(!s->settings_place_form);
   settings_places_snapshot(s);assert(s->settings_place_count==n+1);
   char id[49];g_strlcpy(id,s->settings_place_ids[n],sizeof id);assert(settings_place_change(s,24100+n*4+1));
   settings_places_snapshot(s);assert(!strcmp(id,s->settings_place_ids[n-1]));assert(settings_place_change(s,24100+(n-1)*4+3));
   settings_places_snapshot(s);assert(s->settings_place_count==n);
   int on=cfg_start_places_enabled();assert(settings_place_change(s,24000));assert(cfg_start_places_enabled()!=on);assert(settings_place_change(s,24000));
 }
 sangui_shm_close(handle);
 handle=sangui_shm_preview(600,620);assert(handle);s=host(handle);sangui_shm_mode(handle,3);s->inside=true;
 assert(settings_nav_hit(s,40,20)==20000);click(s,40,20);assert(s->settings_group_menu);
 click(s,40,116+4*46+6);assert(s->settings_tab==SG_SERVICES&&!s->settings_group_menu);
 sangui_shm_close(handle);icons_clear();cfg_close();cfg_load();assert(cfg_lock_setting(10)==1&&cfg_lock_setting(11)==8500);cfg_close();char*config=g_build_filename(root,"sangui","config.ini",NULL);g_remove(config);g_free(config);
 char*dir=g_build_filename(root,"sangui",NULL);g_rmdir(dir);g_free(dir);g_rmdir(root);g_free(root);
 return 0;
}
