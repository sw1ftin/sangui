/* Weather search uses the same native text buffer/edit queue as the agenda. */
void sangui_shm_weather_entry_active(uint64_t h,int32_t active){
 struct host*s=host(h);if(!s||s->mode!=77)return;
 paste_cancel(s);s->editor_entry_active=active!=0;s->edit_field=0;s->input_shift=0;
 memset(s->query,0,sizeof s->query);s->cursor[0]=s->anchor[0]=0;s->edit_head=s->edit_tail=0;caret_reset(s);
}
void sangui_shm_weather_entry(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t height){
 struct host*s=host(h);if(!s||s->mode!=77||!s->cr||!s->editor_entry_active||w<20||height<20)return;
 ui_fill(s->cr,x,y,w,height,7,cfg_color(C_CARD));ui_outline(s->cr,x+.5,y+.5,w-1,height-1,7,1,cfg_color(C_FOCUS));
 draw_input(s,0,0,x+8,y,w-16,height,13,false,"City name",true);
}

/* The attribution is a fixed, explicit user-facing hyperlink, never a provider
 * request, never opened during startup, fixtures or disabled network state. */
int32_t sangui_shm_weather_attribution(uint64_t h,int32_t picker){
 struct host*s=host(h);if(!s||!s->display||s->mode!=77||!cfg_weather_installed()||!cfg_weather_flag(0)||(picker!=0&&picker!=1))return 0;
 const char*url=picker?"https://open-meteo.com/en/docs/geocoding-api":"https://open-meteo.com/";
 return g_app_info_launch_default_for_uri(url,NULL,NULL)?1:0;
}
