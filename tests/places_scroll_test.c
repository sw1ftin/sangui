#include "../native/host.c"
#include <assert.h>
#include <glib/gstdio.h>
static void paint(uint64_t h){assert(sangui_shm_begin(h)==1);sangui_shm_fill(h,cfg_color(C_BG));sangui_shm_settings(h);assert(sangui_shm_present(h)==0);}
int main(int argc,char**argv){
 char*root=g_dir_make_tmp("sangui-places-scroll-XXXXXX",NULL);assert(root);g_setenv("XDG_CONFIG_HOME",root,1);g_setenv("HOME",root,1);cfg_load();
 for(int i=0;i<9;i++){char id[32],label[48];g_snprintf(id,sizeof id,"custom-project-%02d",i);g_snprintf(label,sizeof label,"Project %02d",i);assert(!cfg_start_place_set(id,label,"/tmp","folder"));}
 uint64_t h=sangui_shm_preview(900,620);assert(h);struct host*s=host(h);sangui_shm_mode(h,3);settings_navigate(s,SG_PLACES,0);paint(h);
 assert(s->settings_place_count==12&&s->settings_place_painted==0);int ox=settings_origin(s);s->inside=true;
 s->px=ox+550;s->py=220;s->pending=0;pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_PRESSED);assert(s->settings_press_active);settings_places_delta(s,1.,true);pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_RELEASED);assert(!(s->pending&CLICK)&&s->settings_place_count==12);settings_places_delta(s,-1.,true);paint(h);
 s->selected=6;paint(h);s->selected=7;s->keycode=1;assert(sangui_shm_settings_event(h,KEY));assert(!s->settings_place_form&&!settings_places_presented(s,true));paint(h);assert(sangui_shm_settings_event(h,KEY)&&s->settings_place_form);assert(settings_place_change(s,24004));s->selected=0;paint(h);
 s->settings_place_axis=17.5;pointer_axis_source(s,NULL,WL_POINTER_AXIS_SOURCE_FINGER);pointer_axis_frame(s,NULL);paint(h);assert(s->settings_place_painted==18&&!s->settings_place_active);
 assert(settings_place_hit(s,ox+550,205)==24103);assert(settings_place_hit(s,ox+550,234)==-1);assert(settings_place_hit(s,ox+550,245)==24107);assert(settings_place_hit(s,ox+550,554)==-1);
 s->py=100;pointer_axis(s,NULL,0,WL_POINTER_AXIS_VERTICAL_SCROLL,wl_fixed_from_int(9));assert(s->settings_place_painted==18);
 s->settings_place_axis=12.;pointer_axis_source(s,NULL,WL_POINTER_AXIS_SOURCE_WHEEL);pointer_axis_frame(s,NULL);
 if(cfg_animation_scheme()<2&&cfg_animation_enabled(MOTION_HOVER)){assert(s->settings_place_active);s->settings_place_at-=cfg_animation_effective_ms(MOTION_HOVER)+1;settings_places_tick(s);assert(!s->settings_place_active);}
 paint(h);assert(s->settings_place_painted==54);s->selected=3+6;s->keycode=3;assert(sangui_shm_settings_event(h,KEY));paint(h);assert(s->selected==3+7&&settings_places_selected_visible(s));
 s->selected=3+8;settings_places_reveal(s);paint(h);assert(settings_places_selected_visible(s));char retained[49];g_strlcpy(retained,s->settings_place_ids[8],sizeof retained);
 assert(settings_place_change(s,24100+8*4+1)==1);paint(h);assert(s->selected==3+7&&!strcmp(retained,s->settings_place_ids[7])&&settings_places_selected_visible(s));
 int before=s->settings_place_painted;assert(settings_place_change(s,24100+7*4)==1&&s->settings_place_form);assert(settings_place_change(s,24004)==1&&!s->settings_place_form);paint(h);assert(s->settings_place_painted==before&&s->selected==3+7);
 settings_places_delta(s,480,true);paint(h);int last=s->settings_place_painted;assert(last==settings_places_content(s)-settings_places_viewport(s));
 assert(settings_place_change(s,24100+11*4+3)==1);paint(h);assert(s->settings_place_count==11&&s->settings_place_painted==last-50);
 if(argc==2){assert(sangui_shm_save(h,(const uint8_t*)argv[1],strlen(argv[1]))==0);}
 sangui_shm_close(h);cfg_close();char*config=g_build_filename(root,"sangui","config.ini",NULL),*dir=g_build_filename(root,"sangui",NULL);g_remove(config);g_rmdir(dir);g_rmdir(root);g_free(config);g_free(dir);g_free(root);
 puts("PASS: Places direct finger pixels, wheel settle, clipped hit map, reorder identity, form return and end deletion clamp");
}
