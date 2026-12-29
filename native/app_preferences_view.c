#include "app_preferences.h"
#include <string.h>
extern int32_t sangui_shm_app_pref_selection(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t*,uint64_t);
static bool picker(const AppPrefView*v){return v->mode==1||v->mode==3;}
void app_pref_view_clear(AppPrefView*v){
 if(v->rows)g_ptr_array_unref(v->rows);v->rows=NULL;
 for(int i=0;i<9;i++)g_clear_pointer(&v->current[i],g_free);
 v->query[0]=0;v->revision++;
}
void app_pref_view_reset(AppPrefView*v,bool defaults){
 app_pref_view_clear(v);v->mode=defaults?2:0;v->role=0;v->scroll=v->selected=0;
}
static void open_picker(AppPrefView*v,int role){
 bool defaults=v->mode==2;app_pref_view_clear(v);v->mode=defaults?3:1;v->role=role;v->scroll=v->selected=0;
}
int app_pref_view_count(const AppPrefView*v){return v->mode==2?(v->current[0]?9:0):(v->rows?(int)v->rows->len:0);}
static AppPrefRow*row_at(const AppPrefView*v,int i){return v->rows&&i>=0&&(guint)i<v->rows->len?g_ptr_array_index(v->rows,i):NULL;}
void app_pref_view_prepare(AppPrefView*v,const char*query){
 if(v->mode==2){if(!v->current[0]){for(int i=0;i<9;i++)v->current[i]=app_pref_current(i);v->revision++;}return;}
 if(v->mode==0){if(!v->rows){v->rows=app_pref_startup_list();v->revision++;}return;}
 if(!query||strlen(query)>256||!g_utf8_validate(query,-1,NULL)){if(v->rows)g_ptr_array_unref(v->rows);v->rows=g_ptr_array_new();v->query[0]=0;v->revision++;return;}
 if(v->rows&&!strcmp(v->query,query))return;
 if(v->rows)g_ptr_array_unref(v->rows);
 v->rows=app_pref_catalog(v->mode==1?-1:v->role,query);g_strlcpy(v->query,query,sizeof v->query);v->scroll=v->selected=0;v->revision++;
}
int app_pref_view_flags(const AppPrefView*v,int i){
 if(v->mode==2){if(i<0||i>=9||!v->current[i])return 0;return i==8&&(!strcmp(v->current[i],"xdg-terminal-exec unavailable")||!strcmp(v->current[i],"Desktop-specific preference"))?0:2;}
 AppPrefRow*r=row_at(v,i);return r?((r->active?1:0)|(r->editable?2:0)|(r->remove_only?4:0)):0;
}
GIcon*app_pref_view_icon(const AppPrefView*v,int i){AppPrefRow*r=row_at(v,i);return r?r->icon:NULL;}
const char*app_pref_view_text(const AppPrefView*v,int i,int field){
 if(v->mode==2)return i>=0&&i<9&&v->current[i]?v->current[i]:"";
 AppPrefRow*r=row_at(v,i);return r?(field==0?r->label:field==1?r->detail:r->id):"";
}
int app_pref_view_action(AppPrefView*v,int hit,const char*query){
 if(hit==1&&v->mode==0){open_picker(v,0);return 1;}
 if(hit==2&&picker(v)){app_pref_view_reset(v,v->mode==3);return 1;}
 if(hit<100)return 0;
 int i=hit-100;if(i>=app_pref_view_count(v)||!(app_pref_view_flags(v,i)&2))return 0;
 if(v->mode==2){open_picker(v,i);return 1;}
 if(picker(v)&&(!query||strcmp(query,v->query)))return 0;
 AppPrefRow*r=row_at(v,i);if(!r)return 0;int mode=v->mode;
 int rc=mode==3?app_pref_default_set(v->role,r->id,true):app_pref_autostart_set(r->id,mode==1||(!r->active&&!r->remove_only),true);
 if(rc)return -1;
 if(mode==0){app_pref_view_clear(v);return 2;}
 app_pref_view_reset(v,mode==3);return 2;
}
void app_pref_view_move(AppPrefView*v,int visible,int delta){
 int32_t out[2]={0};if(sangui_shm_app_pref_selection(v->selected,v->scroll,app_pref_view_count(v),visible,delta,out,2)){if(v->scroll!=out[1])v->revision++;v->selected=out[0];v->scroll=out[1];}
}
