#ifndef SANGUI_HOST_POLICY_ABI_H
#define SANGUI_HOST_POLICY_ABI_H
#include <stdint.h>
int32_t sangui_shm_host_settings_origin(int32_t);
void sangui_shm_host_search_rect(int32_t,int32_t*,uint64_t);
int32_t sangui_shm_host_search_visible(int32_t);
int32_t sangui_shm_host_wallpaper_height(int32_t);
int32_t sangui_shm_host_settings_nav(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,const int32_t*,uint64_t,int32_t,int32_t);
int32_t sangui_shm_host_settings_body(int32_t,int32_t,int32_t);
int32_t sangui_shm_host_settings_advanced(int32_t,int32_t);
int32_t sangui_shm_host_settings_rows(int32_t,int32_t);
int32_t sangui_shm_host_settings_total(int32_t,int32_t,int32_t,int32_t);
int32_t sangui_shm_host_settings_fallback(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t);
int32_t sangui_shm_host_settings_scroll(int32_t,int32_t,int32_t,int32_t,int32_t);
int32_t sangui_shm_host_places_visible(int32_t);
int32_t sangui_shm_host_places_hit(int32_t,int32_t,int32_t,int32_t,uint32_t,int32_t,int32_t);
void sangui_shm_host_context_rect(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t*,uint64_t);
int32_t sangui_shm_host_context_row(int32_t,int32_t);
int32_t sangui_shm_host_context_pick(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t);
void sangui_shm_host_context_field(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t*,uint64_t);
int32_t sangui_shm_host_context_browse(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t);
double sangui_shm_host_motion_sample(double,double,uint64_t,int32_t);
int32_t sangui_shm_host_drag_sample(int32_t,int32_t,uint64_t,int32_t);
uint32_t sangui_shm_host_blend(uint32_t,uint32_t,double);
int32_t sangui_shm_host_open_component(int32_t);
int32_t sangui_shm_host_nav_key(int32_t,uint32_t);
int32_t sangui_shm_host_text_action(uint32_t,int32_t);
int32_t sangui_shm_host_paste_key(uint32_t,int32_t,int32_t,int32_t);
int32_t sangui_shm_host_picker_key(uint32_t,int32_t,int32_t);
int32_t sangui_shm_host_paint_settings(uint64_t,int32_t,const int32_t*,uint64_t);
int32_t sangui_shm_settings_nav_motion_frame(int32_t,int32_t,uint64_t,int32_t,int32_t,int32_t,int32_t,int32_t,const int32_t*,uint64_t,double*,uint64_t,uint64_t*,uint64_t,int32_t*,uint64_t);
void sangui_shm_host_paint_nav(uint64_t,const int32_t*,uint64_t,const int32_t*,uint64_t,const int32_t*,uint64_t);
int32_t sangui_shm_host_context_button(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t);
void sangui_shm_host_paint_context(uint64_t,const int32_t*,uint64_t);
enum {HOST_SETTINGS_NONE,HOST_SETTINGS_ROW,HOST_SETTINGS_SELECT_ROW,HOST_SETTINGS_THEME,HOST_SETTINGS_LANGUAGE,HOST_SETTINGS_VIDEO_SWITCH,HOST_SETTINGS_TRAY,HOST_SETTINGS_EXPORT_TOGGLE,HOST_SETTINGS_WALLPAPER_TOGGLE,HOST_SETTINGS_EXPORT,HOST_SETTINGS_VIDEO_BACK,HOST_SETTINGS_VIDEO_OPEN,HOST_SETTINGS_SELECT_ONLY,HOST_SETTINGS_GALLERY};
void sangui_shm_host_selection_move(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t*,uint64_t);
int32_t sangui_shm_host_advanced_selection(int32_t,int32_t,int32_t);
void sangui_shm_host_settings_selection(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t*,uint64_t);
int32_t sangui_shm_host_places_key(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t*,uint64_t);
int32_t sangui_shm_host_settings_click(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t*,uint64_t);
int32_t sangui_shm_host_settings_enter(int32_t,int32_t,int32_t,int32_t*,uint64_t);
void sangui_shm_host_paint_dynamic(uint64_t,int32_t,const int32_t*,uint64_t);
int32_t sangui_shm_host_designer_target(const int32_t*,uint64_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t*,uint64_t);
int32_t sangui_shm_host_designer_drop(const int32_t*,uint64_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t*,uint64_t);
void sangui_shm_host_paint_designer(uint64_t,int32_t,const int32_t*,uint64_t);
void sangui_shm_host_paint_updates(uint64_t,int32_t);
int32_t sangui_shm_host_update_action(int32_t,int32_t);
int32_t sangui_shm_host_update_target(int32_t,int32_t);
#endif
