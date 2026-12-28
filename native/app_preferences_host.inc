/* Settings view cache and native input transport. Layout/hit policy is Blood. */
extern int32_t sangui_shm_app_pref_hit(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t);
extern int32_t sangui_shm_app_pref_visible(int32_t);
extern int32_t sangui_shm_host_paint_app_preferences(uint64_t,const int32_t*,uint64_t);
static bool prefs_page(struct host*s){return s->settings_tab==SG_AUTOSTART||s->settings_tab==SG_DEFAULT_APPS;}
static bool prefs_picker(struct host*s){return s->prefs.mode==1||s->prefs.mode==3;}
static int prefs_hit(struct host*s,int x,int y){
 int t=sangui_shm_app_pref_hit(s->prefs.mode,s->height,s->prefs.scroll,x-settings_origin(s),y,app_pref_view_count(&s->prefs));
 return t>=100&&!(app_pref_view_flags(&s->prefs,t-100)&2)?0:t;
}
static int prefs_visible(struct host*s){return sangui_shm_app_pref_visible(s->height);}
static void prefs_scroll(struct host*s,int delta){
 AppPrefView*v=&s->prefs;int visible=prefs_visible(s),count=app_pref_view_count(v);
 int before=v->scroll;v->scroll=CLAMP(v->scroll+delta,0,MAX(0,count-visible));
 if(before!=v->scroll){v->revision++;v->selected=CLAMP(v->selected,v->scroll,MAX(v->scroll,MIN(count-1,v->scroll+visible-1)));s->pending|=REDRAW;}
}
static int prefs_activate(struct host*s,int hit){
 bool prior=prefs_picker(s);int result=app_pref_view_action(&s->prefs,hit,prior?s->edit_value:"");
 if(result>0){
   if(prefs_picker(s)){s->setting_edit=SET_PREF_SEARCH;s->edit_value[0]=0;s->cursor[1]=s->anchor[1]=0;s->input_shift=0;caret_reset(s);}
   else if(s->setting_edit==SET_PREF_SEARCH){s->setting_edit=0;s->edit_value[0]=0;paste_cancel(s);}
   if(result==2)snprintf(s->notice,sizeof s->notice,"%s",s->settings_tab==SG_AUTOSTART?"Startup preference saved":"Default application saved");
   else s->notice[0]=0;
 }else if(result<0)snprintf(s->notice,sizeof s->notice,"Not changed · check writable user config and desktop-specific overrides");
 s->pending|=REDRAW;return 0;
}
static void prefs_draw(struct host*s,uint64_t h){
 AppPrefView*v=&s->prefs;
 if(prefs_picker(s)&&strlen(s->edit_value)>256){s->edit_value[256]=0;const char*end=NULL;if(!g_utf8_validate(s->edit_value,-1,&end))s->edit_value[end-s->edit_value]=0;s->cursor[1]=MIN(s->cursor[1],strlen(s->edit_value));s->anchor[1]=MIN(s->anchor[1],strlen(s->edit_value));}
 app_pref_view_prepare(v,prefs_picker(s)?s->edit_value:"");
 int visible=prefs_visible(s),count=app_pref_view_count(v);v->scroll=CLAMP(v->scroll,0,MAX(0,count-visible));v->selected=CLAMP(v->selected,0,MAX(0,count-1));
 int32_t state[]={v->mode,s->height,v->scroll,v->selected,count,s->settings_press_active?s->settings_pressed-27000:0};
 sangui_shm_host_paint_app_preferences(h,state,G_N_ELEMENTS(state));
}
int32_t sangui_shm_app_pref_row_text(uint64_t h,int32_t i,int32_t field,uint8_t*out,uint64_t cap){
 const char*t=app_pref_view_text(&host(h)->prefs,i,field);size_t n=strlen(t);if(n>cap||!g_utf8_validate(t,-1,NULL))return 0;if(n)memcpy(out,t,n);return (int32_t)n;
}
int32_t sangui_shm_app_pref_flags(uint64_t h,int32_t i){return app_pref_view_flags(&host(h)->prefs,i);}
void sangui_shm_app_pref_icon(uint64_t h,int32_t i,int32_t x,int32_t y,int32_t size){
 struct host*s=host(h);GIcon*icon=app_pref_view_icon(&s->prefs,i),*owned=NULL;
 if(s->prefs.mode==2&&i>=0&&i<9){const char*names[]={"web-browser","system-file-manager","accessories-text-editor","image-x-generic","application-pdf","audio-x-generic","video-x-generic","internet-mail","utilities-terminal"};owned=g_themed_icon_new(names[i]);icon=owned;}
 if(!icon){owned=g_themed_icon_new("application-x-executable");icon=owned;}
 if(!icon_draw(s->cr,icon,x,y,size)){
  const char*roles[]={"window","folder","text","rectangle","text","volume","play","text","window"};
  const char*role=s->prefs.mode==2&&i>=0&&i<9?roles[i]:"apps";
  if(!semantic_live_draw(s->cr,role,x,y,size,cfg_color(C_MUTED)))ui_outline(s->cr,x+3,y+3,size-6,size-6,4,1.3,cfg_color(C_MUTED));
 }
 if(owned)g_object_unref(owned);
}
