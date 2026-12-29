#include "settings_controls.h"
#include "config.h"
#include "typeface.h"
#include "settings_policy_abi.h"

static const char*runner_setting(int code){switch(code){case SET_RUNNER_CALC:return "calculator";case SET_RUNNER_UNITS:return "units";case SET_RUNNER_EMOJI:return "emoji";case SET_RUNNER_WINDOWS:return "windows";case SET_RUNNER_FILES:return "files";default:return NULL;}}
int setting_value(int code,int widget){
 if(code==SET_AGENDA_ENABLED)return cfg_agenda_enabled();
 if(code>=SET_NIGHT_MODE&&code<=SET_NIGHT_END)return cfg_night_value(code-SET_NIGHT_MODE);
 if(code==SET_WEATHER_WIDGET)return cfg_weather_installed();
 if(code==SET_WEATHER_NETWORK)return cfg_weather_flag(0);
 if(code==SET_WEATHER_UNITS)return cfg_weather_flag(1);
 if(code==SET_WEATHER_DAYS)return cfg_weather_flag(2)==5;
 if(code>=SET_DESKTOP_ENABLED&&code<=SET_DESKTOP_ALL)return cfg_desktop_flag(code-SET_DESKTOP_ENABLED);
 if(code==SET_DESKTOP_EDIT)return cfg_desktop_edit();
 const char*provider=runner_setting(code);if(provider)return cfg_runner_provider_enabled(provider);
 if(code>=SET_IDLE_ENABLED&&code<=SET_IDLE_BATTERY_SUSPEND)return cfg_idle_setting(code-SET_IDLE_ENABLED);
 if(code>=SET_MOTION_STYLE_BASE&&code<SET_MOTION_STYLE_BASE+MOTION_COUNT)return cfg_animation_style(code-SET_MOTION_STYLE_BASE);
 if(code>=SET_MOTION_MS_BASE&&code<SET_MOTION_MS_BASE+MOTION_COUNT)return cfg_animation_ms(code-SET_MOTION_MS_BASE);
 switch(code){
 case SET_PANEL_PRIMARY:return cfg_panel_primary_index();case SET_PANEL_ALL:return cfg_panel_all_outputs();
 case SET_WIDGET_MIN:return cfg_instance_min_width(widget);case SET_WIDGET_GAP:return cfg_instance_gap(widget);case SET_WIDGET_ALIGN:return cfg_instance_align(widget);case SET_WIDGET_CLOCK:case SET_WIDGET_LANGUAGE:case SET_WIDGET_METRIC:case SET_WIDGET_MEDIA:case SET_WIDGET_CONTROLS:case SET_WIDGET_RESOURCES:return cfg_instance_option(widget);
 case SET_START_ROWS:return cfg_start_grid_rows()-3;case SET_PROFILE_GREETING:return cfg_profile_greeting();case SET_LAUNCHER_GOOGLE:return cfg_runner_provider_enabled("google");
 case SET_FILE_CHOOSER:return cfg_file_picker_provider();
 case SET_FONT_FAMILY:{char*name=cfg_font_family();int i=typeface_index(name);g_free(name);return i>=0?i:1;}case SET_FONT_SCALE:return cfg_font_scale();
 case SET_APP_ICON_THEME:return cfg_icon_theme_index();case SET_NOTICE_BELL:return !cfg_notification_bell_left();case SET_NOTICE_OUTPUT:return cfg_notification_output_index();case SET_NOTICE_MARGIN_TOP:return cfg_notification_margin(0);case SET_NOTICE_MARGIN_RIGHT:return cfg_notification_margin(1);
 case SET_CLOCK_DATE:return cfg_clock_date();case SET_CLOCK_DATE_FORMAT:return cfg_clock_date_format();
 case SET_CLOCK_TARGET:return cfg_clock_target_index(widget);
 case SET_CLOCK_LOCALE:case SET_CLOCK_CUSTOM:return widget;
 case SET_CLOCK_TIME:return cfg_clock_flag(widget,0);case SET_CLOCK_SECONDS:return sangui_shm_settings_clock_seconds(setting_value(SET_CLOCK_MODE,widget),cfg_clock_flag(widget,1))&1;
 case SET_CLOCK_MODE:return widget?cfg_instance_option(widget):cfg_clock_default_mode();

 case SET_CLIPBOARD_ENABLED:return cfg_clipboard_enabled();
 case SET_NOTIFICATIONS:return cfg_notifications_enabled();
 case SET_CONTROL_OSD:return cfg_cc_osd();case SET_CONTROL_MIXER:return cfg_cc_mixer();case SET_CONTROL_CONNECTIONS:return cfg_cc_connections();case SET_CONTROL_MIXER_LAYOUT:return cfg_cc_mixer_layout();
 case SET_VIDEO_OUTPUT:return cfg_video_selected_index();case SET_VIDEO_MODE:return cfg_video_enabled(cfg_video_selected());case SET_VIDEO_HWDEC:return cfg_video_hwdec(cfg_video_selected());
 case SET_BG:return cfg_bg_index();case SET_LABELS:return cfg_labels();case SET_MOTION:return cfg_motion();case SET_MOTION_SCHEME:return cfg_animation_scheme();
 case SET_DOCK:return cfg_dock_zone();case SET_RUNNER:return cfg_runner_position();
 case SET_PADDING:return cfg_padding();case SET_GAP:return cfg_gap();case SET_DELAY:return cfg_preview_delay();case SET_PRESET:return cfg_effect_choice();
 case SET_WALLPAPER:return cfg_wallpaper_index();case SET_WIDGET_ZONE:return cfg_zone(widget);case SET_WIDGET_WIDTH:return cfg_widget_width(widget);
 case SET_LOCK_KEYBOARD:return cfg_lock_setting(9);case SET_LOCK_IDLE_HIDE:return cfg_lock_setting(10);case SET_LOCK_IDLE_DELAY:return cfg_lock_setting(11);case SET_LOCK_OUTPUT_MODE:return cfg_lock_setting(12);case SET_LOCK_SECONDARY_OUTPUT:return cfg_lock_setting(13);case SET_COLOR_SOURCE:return cfg_auto_palette();case SET_CAPTURE_CURSOR:return cfg_screenshot_option(0);case SET_CAPTURE_BEHAVIOR:return cfg_screenshot_option(1);case SET_CAPTURE_COPY:return cfg_screenshot_option(2);
 default:if(code>=SET_OPACITY_PANEL&&code<=SET_OPACITY_TRAY)return cfg_surface_opacity(code-SET_OPACITY_PANEL);
 if(code>=SET_LOCK_CLOCK&&code<=SET_LOCK_ACTION)return cfg_lock_setting(code-SET_LOCK_CLOCK);
 }return 0;
}
int setting_options(int code){
 if(code==SET_WEATHER_UNITS||code==SET_WEATHER_DAYS)return 2;
 if(code>=SET_MOTION_STYLE_BASE&&code<SET_MOTION_STYLE_BASE+MOTION_COUNT)return cfg_animation_options(code-SET_MOTION_STYLE_BASE);
 switch(code){
 case SET_CLOCK_TARGET:return cfg_clock_target_count();
 case SET_FONT_FAMILY:return typeface_count();case SET_APP_ICON_THEME:return cfg_icon_theme_count();case SET_NOTICE_OUTPUT:return cfg_video_output_count()+1;
 case SET_PANEL_PRIMARY:return cfg_video_output_count()+1;
 case SET_VIDEO_OUTPUT:return cfg_video_output_count();
 case SET_BG:return cfg_bg_count();case SET_WALLPAPER:return cfg_wallpaper_count();
 default:return sangui_shm_settings_policy_options(code);
 }
}
char *setting_option_label(int code,int option){
 if(option<0||option>=setting_options(code))return g_strdup("");
 if(code==SET_WEATHER_UNITS)return g_strdup(option?"Fahrenheit (°F)":"Celsius (°C)");
 if(code==SET_WEATHER_DAYS)return g_strdup(option?"5 days":"3 days");
 if(code>=SET_MOTION_STYLE_BASE&&code<SET_MOTION_STYLE_BASE+MOTION_COUNT)return g_strdup(cfg_animation_style_label(code-SET_MOTION_STYLE_BASE,option));
 switch(code){
 case SET_CLOCK_TARGET:{int id=cfg_clock_target_id(option);return id>0?g_strdup_printf("Clock #%d",id-10000):g_strdup("Defaults / new clocks");}
 case SET_FONT_FAMILY:return g_strdup(typeface_name(option));case SET_APP_ICON_THEME:return cfg_icon_theme_label(option);case SET_NOTICE_OUTPUT:return g_strdup(option?cfg_video_output_name(option-1):"Automatic");
 case SET_PANEL_PRIMARY:return g_strdup(option?cfg_video_output_name(option-1):"Automatic");
 case SET_VIDEO_OUTPUT:return g_strdup(cfg_video_output_name(option));
 case SET_BG:return cfg_bg_label(option);
 case SET_WALLPAPER:{const char*n=cfg_wallpaper_at(option);return g_path_is_absolute(n)?g_path_get_basename(n):g_strdup(n);}
 default:{uint8_t label[64];int n=sangui_shm_settings_policy_label(code,option,label,sizeof label);return n<0?g_strdup(""):g_strndup((const char*)label,n);}
 }
}
int setting_write(int code,int widget,int value,int persist){
 if(code==SET_AGENDA_ENABLED)return cfg_set_agenda_enabled(value);
 if(code>=SET_NIGHT_MODE&&code<=SET_NIGHT_END)return cfg_set_night_value(code-SET_NIGHT_MODE,value);
 if(code==SET_WEATHER_WIDGET)return cfg_set_weather_widget(value);
 if(code==SET_WEATHER_NETWORK)return cfg_set_weather_flag(0,value);
 if(code==SET_WEATHER_UNITS)return cfg_set_weather_flag(1,value);
 if(code==SET_WEATHER_DAYS)return value<0||value>1?-1:cfg_set_weather_flag(2,value?5:3);
 if(code==SET_WEATHER_CLEAR)return value==1?cfg_clear_weather_location():-1;
 if(code>=SET_DESKTOP_ENABLED&&code<=SET_DESKTOP_ALL)return cfg_desktop_set_flag(code-SET_DESKTOP_ENABLED,value);
 if(code==SET_DESKTOP_EDIT)return cfg_desktop_set_edit(value);
 const char*provider=runner_setting(code);if(provider)return value<0||value>1?-1:cfg_set_runner_provider_enabled(provider,value);
 if(code>=SET_IDLE_ENABLED&&code<=SET_IDLE_BATTERY_SUSPEND)return cfg_set_idle_setting(code-SET_IDLE_ENABLED,value);
 if(code>=SET_MOTION_STYLE_BASE&&code<SET_MOTION_STYLE_BASE+MOTION_COUNT)return cfg_set_animation_style(code-SET_MOTION_STYLE_BASE,value);
 if(code>=SET_MOTION_MS_BASE&&code<SET_MOTION_MS_BASE+MOTION_COUNT)return cfg_set_animation_ms(code-SET_MOTION_MS_BASE,value);
 if(code>=SET_OPACITY_PANEL&&code<=SET_OPACITY_TRAY)return cfg_set_surface_opacity(code-SET_OPACITY_PANEL,value,persist);
 if(code>=SET_LOCK_CLOCK&&code<SET_LOCK_ACTION)return cfg_set_lock_setting(code-SET_LOCK_CLOCK,value);
 switch(code){
 case SET_START_ROWS:return cfg_set_start_grid_rows(value+3);case SET_PROFILE_GREETING:return cfg_set_profile_greeting(value);case SET_LAUNCHER_GOOGLE:return cfg_set_runner_provider_enabled("google",value);
 case SET_FILE_CHOOSER:return cfg_set_file_picker_provider(value);
 case SET_FONT_FAMILY:return cfg_set_font_family(typeface_name(value));case SET_FONT_SCALE:return cfg_set_font_scale(value);
 case SET_APP_ICON_THEME:return cfg_set_icon_theme(cfg_icon_theme_at(value));case SET_NOTICE_BELL:return value<0||value>1?-1:cfg_set_notification_bell_left(!value);case SET_NOTICE_OUTPUT:return cfg_set_notification_output(value);case SET_NOTICE_MARGIN_TOP:return cfg_set_notification_margin(0,value);case SET_NOTICE_MARGIN_RIGHT:return cfg_set_notification_margin(1,value);
 case SET_CLOCK_TIME:return cfg_set_clock_flag(widget,0,value);
 case SET_CLOCK_SECONDS:return cfg_set_clock_flag(widget,1,value);
 case SET_CLOCK_MODE:return widget?cfg_set_instance_option(widget,value):cfg_set_clock_default_mode(value);
 case SET_CLOCK_RESET:return cfg_clear_clock_overrides(widget);
 case SET_CLOCK_DATE:return widget==M_CLOCK?cfg_set_clock_date(value):-1;
 case SET_CLOCK_DATE_FORMAT:return widget==M_CLOCK?cfg_set_clock_date_format(value):-1;
 case SET_CLIPBOARD_ENABLED:return cfg_set_clipboard_enabled(value);
 case SET_NOTIFICATIONS:return cfg_notifications_set(value);
 case SET_CONTROL_OSD:return cfg_set_cc_osd(value);case SET_CONTROL_MIXER:return cfg_set_cc_mixer(value);case SET_CONTROL_CONNECTIONS:return cfg_set_cc_connections(value);case SET_CONTROL_MIXER_LAYOUT:return cfg_set_cc_mixer_layout(value);
 case SET_PANEL_PRIMARY:return cfg_panel_set_primary(value);case SET_PANEL_ALL:return cfg_panel_set_all_outputs(value);
 case SET_VIDEO_OUTPUT:return cfg_video_select(value);case SET_VIDEO_MODE:return cfg_video_set_enabled(cfg_video_selected(),value);case SET_VIDEO_HWDEC:return cfg_video_set_hwdec(cfg_video_selected(),value);case SET_VIDEO_RETRY:return cfg_video_retry(cfg_video_selected());
 case SET_BG:return cfg_set_background(value);
 case SET_LABELS:if(cfg_labels()!=!!value)cfg_toggle_labels();return 0;
 case SET_MOTION:if(cfg_motion()!=!!value)cfg_toggle_motion();return 0;
 case SET_MOTION_SCHEME:return cfg_set_animation_scheme(value);
 case SET_DOCK:return cfg_set_dock_zone(value);case SET_RUNNER:return cfg_set_runner_position(value);
 case SET_PADDING:return cfg_set_padding(value);case SET_GAP:return cfg_set_gap(value);case SET_DELAY:return cfg_set_preview_delay(value);
 case SET_PRESET:return cfg_set_effect_choice(value);case SET_WALLPAPER:return cfg_set_wallpaper(value);
 case SET_WIDGET_ZONE:return cfg_set_zone(widget,value);case SET_WIDGET_WIDTH:return cfg_set_widget_width(widget,value);case SET_WIDGET_MIN:return cfg_set_instance_min_width(widget,value);case SET_WIDGET_GAP:return cfg_set_instance_gap(widget,value);case SET_WIDGET_ALIGN:return cfg_set_instance_align(widget,value);case SET_WIDGET_CLOCK:case SET_WIDGET_LANGUAGE:case SET_WIDGET_METRIC:case SET_WIDGET_MEDIA:case SET_WIDGET_CONTROLS:case SET_WIDGET_RESOURCES:return cfg_set_instance_option(widget,value);
 case SET_LOCK_KEYBOARD:return cfg_set_lock_setting(9,value);case SET_LOCK_IDLE_HIDE:return cfg_set_lock_setting(10,value);case SET_LOCK_IDLE_DELAY:return cfg_set_lock_setting(11,value);case SET_LOCK_OUTPUT_MODE:return cfg_set_lock_setting(12,value);case SET_LOCK_SECONDARY_OUTPUT:return cfg_set_lock_setting(13,value);case SET_COLOR_SOURCE:return cfg_set_color_source(value);case SET_CAPTURE_CURSOR:return cfg_set_screenshot_option(0,value);case SET_CAPTURE_BEHAVIOR:return cfg_set_screenshot_option(1,value);case SET_CAPTURE_COPY:return cfg_set_screenshot_option(2,value);
 }return -1;
}
int setting_step(int code,int value,int direction){return sangui_shm_settings_policy_step(code,value,direction);}
const char*setting_unit(int code){
 static const char*units[]={"","ms","%","px","s"};int n=sangui_shm_settings_policy_unit(code);
 return n>=0&&n<5?units[n]:"";
}
