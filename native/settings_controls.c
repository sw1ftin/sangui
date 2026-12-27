#include "settings_controls.h"
#include "config.h"

int setting_value(int code,int widget){
 switch(code){
 case SET_WIDGET_MIN:return cfg_instance_min_width(widget);case SET_WIDGET_GAP:return cfg_instance_gap(widget);case SET_WIDGET_ALIGN:return cfg_instance_align(widget);case SET_WIDGET_CLOCK:case SET_WIDGET_LANGUAGE:case SET_WIDGET_METRIC:case SET_WIDGET_MEDIA:return cfg_instance_option(widget);
 case SET_CLOCK_DATE:return cfg_clock_date();case SET_CLOCK_DATE_FORMAT:return cfg_clock_date_format();
 case SET_CLIPBOARD_ENABLED:return cfg_clipboard_enabled();
 case SET_NOTIFICATIONS:return cfg_notifications_enabled();
 case SET_CONTROL_OSD:return cfg_cc_osd();
 case SET_BG:return cfg_bg_index();case SET_LABELS:return cfg_labels();case SET_MOTION:return cfg_motion();
 case SET_DOCK:return cfg_dock_zone();case SET_RUNNER:return cfg_runner_position();
 case SET_PADDING:return cfg_padding();case SET_GAP:return cfg_gap();case SET_DELAY:return cfg_preview_delay();case SET_PRESET:return cfg_effect_preset();
 case SET_WALLPAPER:return cfg_wallpaper_index();case SET_WIDGET_ZONE:return cfg_zone(widget);case SET_WIDGET_WIDTH:return cfg_widget_width(widget);
 case SET_LOCK_KEYBOARD:return cfg_lock_setting(9);case SET_COLOR_SOURCE:return cfg_auto_palette();case SET_CAPTURE_CURSOR:return cfg_screenshot_option(0);case SET_CAPTURE_BEHAVIOR:return cfg_screenshot_option(1);case SET_CAPTURE_COPY:return cfg_screenshot_option(2);
 default:if(code>=SET_OPACITY_PANEL&&code<=SET_OPACITY_TRAY)return cfg_surface_opacity(code-SET_OPACITY_PANEL);
 if(code>=SET_LOCK_CLOCK&&code<=SET_LOCK_ACTION)return cfg_lock_setting(code-SET_LOCK_CLOCK);
 }return 0;
}
int setting_options(int code){
 switch(code){
 case SET_BG:return cfg_bg_count();case SET_WALLPAPER:return cfg_wallpaper_count();
 case SET_WIDGET_CLOCK:return 6;case SET_WIDGET_MEDIA:return 4;case SET_WIDGET_METRIC:return 2;case SET_WIDGET_LANGUAGE:case SET_WIDGET_ALIGN:return 3;
 case SET_DOCK:case SET_RUNNER:case SET_LOCK_ALIGN:case SET_WIDGET_ZONE:case SET_CLOCK_DATE_FORMAT:return 3;
 case SET_PRESET:case SET_LOCK_BACKGROUND:case SET_LOCK_KEYBOARD:case SET_COLOR_SOURCE:case SET_CAPTURE_BEHAVIOR:return 2;
 default:return 0;
 }
}
char *setting_option_label(int code,int option){
 if(option<0||option>=setting_options(code))return g_strdup("");
 static const char*zones[]={"Left","Center","Right"},*positions[]={"Center","Bottom","Top"},*presets[]={"Soft","Opaque"},*align[]={"Center","Left","Right"},*lockbg[]={"Wallpaper","Solid"},*sources[]={"Theme","Wallpaper"},*capture[]={"Editor","Direct save"},*keyboard[]={"English if available","Last used"};
 switch(code){
 case SET_WIDGET_ALIGN:return g_strdup(zones[option]);case SET_WIDGET_CLOCK:{const char *v[]={"HH:MM","HH:MM:SS","HH:MM + DD.MM","DD.MM.YYYY","HH:MM + DD Mon","HH:MM + MM/DD"};return g_strdup(v[option]);}
 case SET_WIDGET_LANGUAGE:{const char*v[]={"Full name","EN / RU","Flag"};return g_strdup(v[option]);}
 case SET_WIDGET_METRIC:return g_strdup(option?"Value only":"Label and value");case SET_WIDGET_MEDIA:{const char*v[]={"Title","Artist and title","Controls only","Status only"};return g_strdup(v[option]);}
 case SET_CLOCK_DATE_FORMAT:{const char *formats[]={"27 Dec","27.12","12/27"};return g_strdup(formats[option]);}
 case SET_BG:return cfg_bg_label(option);case SET_DOCK:case SET_WIDGET_ZONE:return g_strdup(zones[option]);case SET_RUNNER:return g_strdup(positions[option]);case SET_PRESET:return g_strdup(presets[option]);
 case SET_LOCK_ALIGN:return g_strdup(align[option]);case SET_LOCK_BACKGROUND:return g_strdup(lockbg[option]);case SET_COLOR_SOURCE:return g_strdup(sources[option]);case SET_CAPTURE_BEHAVIOR:return g_strdup(capture[option]);case SET_LOCK_KEYBOARD:return g_strdup(keyboard[option]);
 case SET_WALLPAPER:{const char*n=cfg_wallpaper_at(option);return g_path_is_absolute(n)?g_path_get_basename(n):g_strdup(n);}
 }return g_strdup("");
}
int setting_write(int code,int widget,int value,int persist){
 if(code>=SET_OPACITY_PANEL&&code<=SET_OPACITY_TRAY)return cfg_set_surface_opacity(code-SET_OPACITY_PANEL,value,persist);
 if(code>=SET_LOCK_CLOCK&&code<SET_LOCK_ACTION)return cfg_set_lock_setting(code-SET_LOCK_CLOCK,value);
 switch(code){
 case SET_CLOCK_DATE:return widget==M_CLOCK?cfg_set_clock_date(value):-1;
 case SET_CLOCK_DATE_FORMAT:return widget==M_CLOCK?cfg_set_clock_date_format(value):-1;
 case SET_CLIPBOARD_ENABLED:return cfg_set_clipboard_enabled(value);
 case SET_NOTIFICATIONS:return cfg_notifications_set(value);
 case SET_CONTROL_OSD:return cfg_set_cc_osd(value);
 case SET_BG:return cfg_set_background(value);
 case SET_LABELS:if(cfg_labels()!=!!value)cfg_toggle_labels();return 0;
 case SET_MOTION:if(cfg_motion()!=!!value)cfg_toggle_motion();return 0;
 case SET_DOCK:return cfg_set_dock_zone(value);case SET_RUNNER:return cfg_set_runner_position(value);
 case SET_PADDING:return cfg_set_padding(value);case SET_GAP:return cfg_set_gap(value);case SET_DELAY:return cfg_set_preview_delay(value);
 case SET_PRESET:return cfg_set_effect_preset(value);case SET_WALLPAPER:return cfg_set_wallpaper(value);
 case SET_WIDGET_ZONE:return cfg_set_zone(widget,value);case SET_WIDGET_WIDTH:return cfg_set_widget_width(widget,value);case SET_WIDGET_MIN:return cfg_set_instance_min_width(widget,value);case SET_WIDGET_GAP:return cfg_set_instance_gap(widget,value);case SET_WIDGET_ALIGN:return cfg_set_instance_align(widget,value);case SET_WIDGET_CLOCK:case SET_WIDGET_LANGUAGE:case SET_WIDGET_METRIC:case SET_WIDGET_MEDIA:return cfg_set_instance_option(widget,value);
 case SET_LOCK_KEYBOARD:return cfg_set_lock_setting(9,value);case SET_COLOR_SOURCE:return cfg_set_color_source(value);case SET_CAPTURE_CURSOR:return cfg_set_screenshot_option(0,value);case SET_CAPTURE_BEHAVIOR:return cfg_set_screenshot_option(1,value);case SET_CAPTURE_COPY:return cfg_set_screenshot_option(2,value);
 }return -1;
}
int setting_step(int code,int value,int direction){
 switch(code){
 case SET_DELAY:return value+50*direction;case SET_LOCK_DIM:case SET_LOCK_BLUR:return value+direction;
 case SET_LOCK_DURATION:return value+5*direction;case SET_WIDGET_WIDTH:if(direction<0&&value<=32)return 0;return value+8*direction;
 default:return value+direction;
 }
}
const char*setting_unit(int code){
 switch(code){case SET_DELAY:case SET_LOCK_DURATION:return "ms";case SET_LOCK_DIM:return "%";
 case SET_PADDING:case SET_GAP:case SET_LOCK_BLUR:case SET_WIDGET_WIDTH:case SET_WIDGET_MIN:case SET_WIDGET_GAP:return "px";default:return "";}
}
