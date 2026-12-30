#define _GNU_SOURCE
#include <cairo/cairo.h>
#include <wayland-client.h>
#include "wlr-layer-shell-unstable-v1-client-protocol.h"
#include "xdg-shell-client-protocol.h"
#include "focus_grab.h"
#include "pointer_cursor.h"
#include "lock_bridge.h"
#include "idle_manager.h"
#include "night_gamma.h"
extern int32_t sangui_shm_night_target(int32_t,int32_t,int32_t,int32_t,int32_t);
#include "notifications_bus.h"
#include <errno.h>
#include <math.h>
#include <time.h>
#include <xkbcommon/xkbcommon.h>
#include <gio/gio.h>
#include <gio/gdesktopappinfo.h>
#include "ipc.h"
#include "recording_backend.h"
#include "recording_sources.h"
#include <sys/file.h>
#pragma weak recorder_close
#include "control.h"
#include "config.h"
#include "typeface.h"
#include "weather_fetch.h"
#include "config_policy_abi.h"
#include "clock_locale.h"
#include "app_preferences.h"
#include "list_scroll.h"
#include "media_widget.h"
#include "media_art.h"
#include "control_center.h"
#include "settings_controls.h"
#include "dropdown_motion.h"
#include "list_scroll.h"
#include "settings_policy_abi.h"
#include "settings_groups.h"
#include "games_export.h"
#include "google_calendar_settings_ui.h"
#include "host_policy_abi.h"
#include "display_guardian.h"
#include "input_edit_task.h"
extern int32_t sangui_shm_input_edit_drag_value(int32_t,int32_t);
extern int32_t sangui_shm_input_export_value(int32_t,int32_t,int32_t,int32_t);
extern int32_t sangui_shm_input_controller_step(int32_t,int32_t,int32_t,int32_t,uint64_t,uint64_t,int32_t,int32_t*,uint64_t,uint64_t*,uint64_t);
extern int32_t sangui_shm_display_edit_capable(void),sangui_shm_display_edit_status(void),sangui_shm_display_edit_decide(int32_t),sangui_shm_display_edit_pending(void);
extern uint64_t sangui_shm_display_edit_now(void),sangui_shm_display_edit_deadline(void);
extern int32_t sangui_shm_display_edit_submit_checked(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t);
extern void sangui_shm_display_edit_close(void);
extern int32_t sangui_shm_input_fixture(int32_t),sangui_shm_input_count(void),sangui_shm_input_number(int32_t,int32_t),sangui_shm_input_text(int32_t,int32_t,uint8_t*,uint64_t);
extern uint64_t sangui_shm_input_load_start(void);
extern int32_t sangui_shm_input_load_poll(uint64_t);
extern void sangui_shm_input_load_cancel(uint64_t);
extern void sangui_shm_embedded_input_reset(int32_t,int32_t,int32_t,int32_t*,uint64_t);
extern int32_t sangui_shm_embedded_input_extent(int32_t,const int32_t*,uint64_t,int32_t),sangui_shm_embedded_input_target(const int32_t*,uint64_t,int32_t,int32_t,int32_t);
extern int32_t sangui_shm_embedded_input_action(int32_t,int32_t,int32_t*,uint64_t),sangui_shm_embedded_input_key(int32_t,int32_t,int32_t*,uint64_t);
extern void sangui_shm_embedded_input_paint(uint64_t,int32_t,const int32_t*,uint64_t);
extern int32_t sangui_shm_display_fixture(int32_t), sangui_shm_display_load(void), sangui_shm_display_count(void);
extern int32_t sangui_shm_display_text(int32_t,int32_t,uint8_t*,uint64_t);
extern void sangui_shm_embedded_display_reset(int32_t,int32_t,int32_t*,uint64_t);
extern int32_t sangui_shm_embedded_display_target(const int32_t*,uint64_t,int32_t,int32_t,int32_t);
extern int32_t sangui_shm_embedded_display_action(int32_t,int32_t,int32_t*,uint64_t);
#include "list_scroll.h"
extern int32_t sangui_shm_embedded_display_scroll_extent(int32_t,const int32_t*,uint64_t,int32_t);
extern int32_t sangui_shm_embedded_display_key(int32_t,int32_t,int32_t*,uint64_t);
extern int32_t sangui_shm_embedded_display_drag_begin(int32_t,int32_t,int32_t*,uint64_t);
extern int32_t sangui_shm_embedded_display_drag_move(int32_t,int32_t,int32_t,int32_t*,uint64_t);
extern int32_t sangui_shm_embedded_display_drag_end(int32_t,int32_t*,uint64_t);
extern void sangui_shm_embedded_display_paint(uint64_t,int32_t,const int32_t*,uint64_t);

#include "updates.h"
#include "list_scroll.h"
#include "semantic_icons_settings.h"
#include "plugin_settings.h"
#include "wallpaper_session.h"
#include "wallhaven_fetch.h"
/* Picker backend is provided by the shared chooser feature. Weak declarations
 * keep this scoped settings patch independently testable before integration. */
#if __has_include("file_chooser.h")
#include "file_chooser.h"
#else
typedef struct FileChooser FileChooser;
enum {FILE_CHOOSE_IMAGE=1,FILE_CHOOSE_VIDEO,FILE_CHOOSE_DIRECTORY,FILE_CHOOSE_PNG,
 FILE_CHOOSE_SAVE_PNG,FILE_CHOOSE_ANY,FILE_CHOOSE_AVATAR,FILE_CHOOSE_PLUGIN,FILE_CHOOSE_ICON};
enum {FILE_PICK_UP=1,FILE_PICK_DOWN,FILE_PICK_PAGE_UP,FILE_PICK_PAGE_DOWN,FILE_PICK_ENTER,FILE_PICK_BACK,
 FILE_PICK_ESCAPE,FILE_PICK_TAB,FILE_PICK_HIDDEN,FILE_PICK_SCROLL_UP,FILE_PICK_SCROLL_DOWN,FILE_PICK_TEXT,
 FILE_PICK_HOME,FILE_PICK_OPEN,FILE_PICK_BACKSPACE,FILE_PICK_LEFT,FILE_PICK_RIGHT,FILE_PICK_SELECT_ALL};
extern void file_chooser_native_draw(FileChooser*,cairo_t*,int,int,int,int,const uint32_t[8]) __attribute__((weak));
extern int file_chooser_native_input(FileChooser*,int,const char*) __attribute__((weak));
extern int file_chooser_native_click(FileChooser*,int,int) __attribute__((weak));
extern int file_chooser_native_hit(const FileChooser*,int,int) __attribute__((weak));
extern int file_chooser_native_text_focus(const FileChooser*) __attribute__((weak));
#endif
#pragma weak file_chooser_native_draw
#pragma weak file_chooser_native_input
#pragma weak file_chooser_native_click
#pragma weak file_chooser_native_target
#pragma weak file_chooser_native_hit
#pragma weak file_chooser_native_text_focus
extern FileChooser *file_chooser_begin(int,const char*,const char*,const char*) __attribute__((weak));
extern FileChooser *file_chooser_begin_native(int,const char*,const char*,const char*) __attribute__((weak));
extern int file_chooser_state(const FileChooser*) __attribute__((weak));
extern const char *file_chooser_path(const FileChooser*) __attribute__((weak));
extern void file_chooser_cancel(FileChooser*) __attribute__((weak));
extern void file_chooser_free(FileChooser*) __attribute__((weak));
extern int file_chooser_is_native(const FileChooser*) __attribute__((weak));
#pragma weak file_chooser_pending
#pragma weak file_chooser_dispatch

/* Start owns the Places storage. These are resolved when the matching
 * launcher component is linked; no duplicate configuration implementation. */
extern int cfg_start_places_enabled(void) __attribute__((weak));
extern char **cfg_start_places_ids(void) __attribute__((weak));
extern char *cfg_start_place_label(const char*) __attribute__((weak));
extern char *cfg_start_place_path(const char*) __attribute__((weak));
extern char *cfg_start_place_icon(const char*) __attribute__((weak));
extern int cfg_start_places_set_enabled(int) __attribute__((weak));
extern int cfg_start_places_set_ids(const char *const*,int) __attribute__((weak));
extern int cfg_start_place_set(const char*,const char*,const char*,const char*) __attribute__((weak));
extern int cfg_start_place_remove(const char*) __attribute__((weak));

#include "clipboard_bridge.h"
#include "paste_transport.h"
#include "icons.h"
#include "tray.h"
#include "screenshot.h"
#include "editor.h"
#include "ui.h"
#include "search.h"
#include "start_home_store.h"
#include "start_scroll.h"
#include "start_places_open.h"
#include "taskbar.h"
#include "runner_provider.h"
#include "agent_hub.h"
#include "wallpaper.h"
#include "window_preview.h"
#include <sys/socket.h>
#include <sys/un.h>
#include <fcntl.h>
#include <stdio.h>
#include <poll.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>
#include "profile_media.inc"

/* The protocol and pixel operations live here; Blood owns the panel model,
 * layout, colors, button hit-testing, clock and event loop. No GPU runtime. */
enum { CLOSED = 1, REDRAW = 2, CLICK = 4, KEY = 8, DISMISS = 16, BUFFER_COUNT = 2, OUTPUT_COUNT = 16, TRAY_SLOT=26, TRAY_CELL=32, TRAY_PAD=8 };
struct host;
struct buffer {
    struct host *owner;
    struct wl_buffer *wl;
    cairo_surface_t *image;
    void *pixels;
    size_t bytes;
    int w, h, stride;
    bool busy,alpha;
};
struct output {
    struct host *owner;
    struct wl_output *wl;
    uint32_t name,connector_token,panel_token;
    int scale,mode_w,mode_h,transform,logical_w,logical_h,logical_x,logical_y;
    bool logical_position_known;
    struct wl_proxy *xdg;
    bool entered;
    char connector[128];
};
struct control_rect {int x,y,w,h,role;};
struct control_feedback {struct control_rect rect;double from,to;uint64_t at;int duration;};
struct drag_visual {uint64_t id,at;int fx,fy,tx,ty;bool seen;};
struct wallhaven_thumb {uint64_t key,used;cairo_surface_t*surface;};
struct host {
    double scroll_axis_x,scroll_axis_y;uint32_t scroll_axis_source;bool scroll_axis_source_valid;
    GoogleSettingsUi *google_settings;
    uint64_t google_presented_revision,google_pressed_revision,google_chooser_revision;int google_presented_w,google_presented_h,google_presented_scale,google_presented_selected,google_presented_dropdown,google_presented_option,google_presented_scroll,google_pressed_scroll;bool google_presented_valid;
    uint64_t avatar_due;struct profile_media_job *avatar_job;
    struct night_gamma *night;uint32_t night_revision;
    struct wallhaven_fetch*wallhaven;uint64_t wallhaven_revision,wallhaven_used;
    struct wallhaven_thumb wallhaven_thumbs[24];
    struct wallpaper_session*gallery;
    uint64_t gallery_revision;
    double gallery_axis; unsigned gallery_axis_source; bool gallery_axis_source_known;
    double weather_axis;unsigned weather_axis_source;bool weather_axis_source_known;
    struct wl_display *display;
    struct wl_registry *registry;
    struct wl_compositor *compositor;
    struct wl_shm *shm;
    struct zwlr_layer_shell_v1 *layer_shell;
    struct zwlr_layer_surface_v1 *layer;
    struct xdg_wm_base *wm;
    struct xdg_surface *xdg;
    struct xdg_toplevel *toplevel;
    struct wl_proxy *focus_manager,*focus_grab,*output_manager;
    int next_width,next_height,requested_w,requested_h;
    struct wl_surface *surface;
    struct wl_seat *seat;
    struct wl_pointer *pointer;
    struct pointer_cursor pointer_cursor;
    struct control_rect cursor_hits[96],control_pressed;int cursor_hit_count;
    struct control_feedback feedback[3];bool control_down,feedback_animating;
    struct drag_visual drag_visuals[64];bool drag_visual_frames;
    struct control_rect control_tip_rect;char control_tip[96];uint64_t control_tip_at;bool control_tip_ready,control_tip_seen;
    struct wl_keyboard *keyboard;
    struct xkb_context *xkb;
    struct xkb_keymap *keymap;
    struct xkb_state *keys;
    bool menu;
    bool agent_left,agent_pressed,agent_scroll_frames;int agent_shift,agent_input_shift,agent_scroll_top,agent_scroll_bottom;double agent_axis,agent_axis_remainder;uint64_t agent_render_revision,agent_press_revision;
    int mode;
    int keycode;
    char query[256];
    char provider_id[33],provider_label[129];
    int local_provider_kind,local_provider_count;
    int runner_extra_count;
    struct {int position,kind,setting;char value[128];} runner_extras[7];
    unsigned local_window_revision,local_file_revision,local_window_painted_revision;
    bool local_window_painted_valid,local_window_fixture_guard;
    int local_window_painted_selected;
    char local_window_painted_query[256],local_window_painted_value[7][40];
    char*local_file_root;GPtrArray*local_file_names;
    struct {char *label,*value;} local_provider_rows[7];
    GList *apps;
    int home_view,home_scroll,home_pending,home_focus,home_base_height,home_power_mask,home_profile_width,home_folder_anim_view,home_folder_restore_focus,home_folder_x,home_folder_y;
    bool home_folder_opening;
    int home_scroll_limit;double home_scroll_position,home_scroll_from,home_scroll_target;uint64_t home_scroll_started;bool home_scroll_active;
    struct {int item,x,y,w,h,focus;double dx,dy,from_x,from_y,to_x,to_y;} home_drag_cells[32];
    int home_drag_count,home_drag_source,home_drag_target,home_drag_mode,home_drag_x,home_drag_y; bool home_drag_armed,home_drag_active,home_drag_keyboard,home_drag_suppress;
    unsigned home_drag_revision;uint64_t home_drag_time;int home_drag_width,home_drag_height;
    char **home_place_ids;unsigned home_places_revision;char *home_profile_name;
    unsigned home_painted_revision;uint64_t home_painted_generation,home_pressed_generation,home_activation_generation;
    int home_painted_view,home_painted_scroll,home_painted_pending,home_painted_focus,home_painted_w,home_painted_h;
    uint64_t home_tip_at;bool home_tip_ready;
    unsigned home_revision; bool home_ready;
    GAppInfo *home_apps[1024]; int home_count;
    GHashTable *home_folders;
    char *home_conf,*home_history;
    char home_launched[256];
    GHashTable *catalog_tokens;size_t catalog_token_bytes;
    GAppInfo *results[512],*candidates[2048];
    int candidate_count;
    char *folders[32];
    int folder_count;
    char folder[128];
    int offset;
    double start_scroll,start_scroll_from,start_scroll_target;uint64_t start_scroll_started;
    bool start_scroll_active,start_scroll_drag,start_press_active,start_painted_valid;int start_thumb_anchor,start_press_pick,start_press_pixel,start_scroll_painted,start_painted_selected;
    int module_x[32],module_w[32],module_id[32],module_instance[32],module_count,popup_clock_id;
    int language_press_instance,language_click_instance;
    struct task_hit {int x,w;char key[TASKBAR_KEY];} task_hits[TASKBAR_LIMIT];
    int task_hit_count,task_press_offset;
    int task_visual[TASKBAR_LIMIT],task_visual_count,task_visual_source,task_visual_target;
    bool task_frames;
    char pressed_task[TASKBAR_KEY],context_task[TASKBAR_KEY],context_address[40],context_id[256];
    char hover_task[TASKBAR_KEY],hover_address[40],hover_block[TASKBAR_KEY];
    uint64_t hover_serial,hover_tray,hover_tray_block;
    int hover_task_x,hover_bottom_margin,hover_tray_group;
    bool task_dragged,pointer_pressed,tray_dragged,tray_keyboard,cc_pressed,cc_click_valid;
    uint64_t cc_render_token,cc_press_token;
    bool cc_frames,cc_quick_back,device_pressed;int cc_scroll,cc_clip_top,cc_clip_bottom,cc_clip_left,cc_clip_right;double cc_scroll_pixels,cc_scroll_horizontal;
    uint64_t pressed_tray;
    struct host *popup_parent;
    struct shell_clipboard clipboard;
    struct clip_panel *clip_panel;
    uint64_t clip_render_revision,clip_press_revision;
    bool clip_pressed,clip_click_valid;
    struct clip_target clip_press_target,clip_click_target;

    int popup_left;
    int app_context,context_x,context_y,context_w,context_h,context_anchor_x,context_anchor_y,context_selection,edit_field;
    struct {int x,y,w,h,index;} alias_hits[8];int alias_hit_count;
    int input_context,input_context_x,input_context_y,input_context_w,input_context_h;
    bool focused,caret_on,editor_entry_active,entry_focus,preview_caret_explicit,agenda_repeat_open,agenda_scroll_frames,agenda_tab_allowed;
    int64_t agenda_axis_value;
    int agenda_remote_phase,agenda_remote_width,agenda_remote_height,agenda_remote_scale;uint64_t agenda_remote_generation,agenda_remote_presented,agenda_remote_pressed;
    uint64_t caret_deadline;
    unsigned cursor[2],anchor[2];
    struct paste_transport *paste;
    uint32_t paste_global,paste_version;
    int paste_field;
    bool applying_edit;
    struct edit_packet {uint64_t code;uint8_t text[16];} edit_queue[64];
    unsigned edit_head,edit_tail;
    int input_field,input_x,input_y,input_w,input_h,input_size,input_shift,input_start;
    bool input_mono;
    char input_cache[256];
    int input_n,input_offsets[256];double input_advances[256];

    char edit_value[256];
    bool video_settings;
    uint64_t update_revision,update_frame,update_scroll_at,update_draw_revision,update_presented_revision,update_pressed_revision;
    double update_scroll,update_scroll_from,update_scroll_target,update_axis_delta;bool update_scroll_active;
    int settings_tab,settings_scroll,tray_scroll_painted,tray_scroll_drawn,tray_presented_selected,tray_drawn_selected,tray_presented_w,tray_presented_h,tray_presented_scale,tray_presented_count,tray_drawn_count,tray_press_pick,tray_click_pick;double tray_scroll,tray_scroll_from,tray_scroll_target,tray_axis;uint64_t tray_scroll_started,tray_press_token,tray_drawn_generation,tray_presented_generation,tray_press_generation,tray_click_generation,tray_drawn_tokens[32],tray_presented_tokens[32];uint32_t tray_press_button;bool tray_scroll_active,tray_scroll_valid,tray_menu_pressed,tray_drawn;
    int32_t embedded_display[22];
    int32_t embedded_input[13],input_painted[13];bool input_slider_drag;InputEditTask*input_edit_task;InputEditSeen input_edit_seen;uint64_t input_edit_tokens[2];int input_painted_w,input_painted_h;bool input_painted_valid;
    double input_scroll,input_scroll_from,input_scroll_target;uint64_t input_scroll_started,input_load_task;
    bool input_scroll_active;char input_preferred[256];
    int32_t embedded_painted[22];int embedded_painted_w,embedded_painted_h;bool embedded_painted_valid;
    bool embedded_guard_owner;uint64_t embedded_guard_start,embedded_guard_deadline;
    int embedded_drag_x,embedded_drag_y;bool embedded_drag_moved;
    double embedded_scroll,embedded_scroll_from,embedded_scroll_target;uint64_t embedded_scroll_started;
    bool embedded_scroll_active,settings_press_cancelled;
    bool settings_group_menu,settings_search_focus,settings_advanced,settings_press_active,settings_drawn,settings_present_valid;
    int games_draw_state,games_present_state,games_press_state,games_present_selected,games_preview;
    bool games_draw_capable,games_present_capable;
    uint64_t games_generation,games_pressed_generation,games_key_generation;
    int settings_present_page,settings_present_w,settings_present_h,settings_present_scale,prefs_present_selected,prefs_present_offset,places_present_selected,places_present_offset,settings_pressed_page;
    bool places_present_form;uint64_t prefs_present_revision,places_present_revision,places_pressed_revision,plugin_pressed_revision;
    int settings_search_index,settings_search_scroll,settings_pressed;
    AppPrefView prefs;uint64_t prefs_pressed_revision,prefs_scroll_at;double prefs_scroll_px,prefs_scroll_from,prefs_scroll_target,prefs_axis_delta;int prefs_scroll_painted;bool prefs_scroll_active;
    FileChooser *settings_chooser;int settings_chooser_code,settings_chooser_page;
    SemanticSettingsView settings_icons;
    bool shot_portal_lowered;
    PluginSettings *plugin_settings;double plugin_axis;
    unsigned settings_place_revision,settings_chooser_place_revision;int settings_native_target;bool settings_native_down;
    char settings_chooser_output[128],shortcut_chooser_id[256];bool shortcut_chooser_lowered;
    char settings_search_cache[256],settings_search_pending[256];
    int settings_matches[96],settings_match_count;
    bool settings_place_form;
    char settings_place_id[49],settings_place_label[97],settings_place_path[256],settings_place_icon[128];
    /* Whole-frame snapshot of visible ID targets. Revalidate before mutation. */
    char settings_place_ids[12][49],settings_pressed_place_id[49];int settings_place_count,settings_place_scroll,settings_place_painted,settings_place_form_selection;double settings_place_px,settings_place_from,settings_place_target,settings_place_axis;uint64_t settings_place_at;bool settings_place_active;
    char*workspace_painted;bool workspace_valid,workspace_presented,workspace_drawn,workspace_authorized;int32_t workspace_meta[19];int workspace_selected,workspace_scroll,workspace_painted_scroll,workspace_painted_selected,workspace_action,workspace_target,workspace_w,workspace_h,workspace_scale;uint64_t workspace_generation,workspace_press_generation,workspace_click_generation,workspace_key_generation,workspace_action_generation;double workspace_scroll_position,workspace_scroll_from,workspace_scroll_target;uint64_t workspace_scroll_started;bool workspace_scroll_active;
    struct setting_hit {int code,kind,row,x,y,w,h;} setting_hits[24];
    int setting_hit_count,setting_dropdown,setting_dropdown_selected,setting_edit;
    double setting_dropdown_scroll,setting_dropdown_scroll_from,setting_dropdown_scroll_target;uint64_t setting_dropdown_scroll_at;int setting_dropdown_scroll_painted;bool setting_dropdown_scroll_active,axis_direct;double dropdown_axis_delta;
    int setting_dropdown_visual,setting_dropdown_painted;struct dropdown_motion dropdown_motion;bool dropdown_preview;uint64_t dropdown_preview_age;
    double settings_nav_values[16];uint64_t settings_nav_times[13],settings_nav_preview_us;bool settings_nav_frames,settings_nav_preview;
    char icon_theme_query[128];int icon_theme_hits[512],icon_theme_hit_count;
    int setting_popup_x,setting_popup_y,setting_popup_w,setting_popup_h;
    int opacity_drag,opacity_original;bool setting_visual,weather_picker_requested;
    struct widget_hit {int id,z,x,y,w,h;} widget_hits[128],widget_drag_hits[128];int widget_drag_count;
    int widget_hits_count,widget_selected,pressed_widget,widget_zone,widget_scroll_y,widget_metrics[5];
    double widget_scroll_position,widget_scroll_from,widget_scroll_target;uint64_t widget_scroll_started;bool widget_scroll_active;
    int clock_target;bool clock_target_set;
    bool widget_dragged,widget_cancel_release;

    bool screenshot_copy;
    int result_count, selected;
    uint32_t seat_name;
    struct output outputs[OUTPUT_COUNT];
    struct buffer buffers[BUFFER_COUNT];
    struct buffer *drawing, *shown;
    cairo_t *cr;
    cairo_path_t *material_path;
    int material_w,material_h,material_radius,material_inset,material_y,material_extent;
    bool input_dirty;
    int desktop_x,desktop_y,desktop_controls; bool desktop_edit;
    int width, height, scale, shown_scale, bar_height, opacity,opaque_w,opaque_h;
    int px, py, click_x, click_y, click_button, hover_zone, press_x, press_y, popup_x;
    bool filter_valid;unsigned filter_revision;
    int last_selected;uint64_t animation_start;
    struct wl_callback *frame_callback;
    RecorderSession *recording_process;
    uint64_t recording_frame_at,recording_started_at,recording_arm_epoch,recording_request_epoch,recording_frame_requested_at;
    bool recording_armed,recording_start_confirmed,recording_heartbeat;
    uint32_t recording_target_token;
    int recording_surface_entered;
    RecorderRect recording_bounds;
    int recording_scale,recording_transform,recording_mode_w,recording_mode_h;
    char recording_target[128];
    bool shot_frame_waiting;
    cairo_surface_t *shot_base;uint64_t shot_source;int shot_x,shot_y,shot_w,shot_h,shot_pw,shot_ph;
    bool animating,runner_frames,open_started,open_animating,open_group,open_preview,notice_frames,launcher_closing;
    uint32_t preview_foreign_global,preview_mapping_global,preview_export_global;
    double launcher_values[16];uint64_t launcher_times[11];
    int open_offset,open_style,open_component,open_duration,open_preview_age;uint64_t open_time;double open_alpha;
    int runner_visual,runner_position,runner_hit_count,runner_capacity;
    double runner_scroll,runner_scroll_from,runner_scroll_target;uint64_t runner_scroll_started,runner_generation,runner_painted_gen,runner_pressed_gen,runner_click_gen;
    int runner_scroll_painted,runner_press_index,runner_click_index;bool runner_scroll_active;
    uint64_t runner_presented_gen,runner_keyboard_gen;int runner_presented_selected,runner_presented_offset;
    int runner_output_height;bool runner_prepared;
    struct runner_hit {int index,y,h,kind,setting;char identity[1024];} runner_hits[8];
    char filtered_query[256],filtered_folder[128];
    char notice[192];
    unsigned pending;
    uint64_t editor_events[1024]; unsigned editor_head,editor_tail; bool editor_down;
    double group_scroll,group_scroll_from,group_scroll_target;uint64_t group_scroll_started;int group_scroll_max;bool group_scroll_active;
    // Only focused Start records abstract code symbols, never typed text.
    uint64_t code_events[32]; unsigned code_head,code_tail;
    bool code_down[256];
    bool configured, waiting, inside;
    struct {int kind,x,y;uint64_t time;} notice_events[64];unsigned notice_head,notice_tail;double notice_axis,notice_axis_remainder;
    struct {int x,y,w,h;} notice_regions[3];int notice_region_count;
    bool notice_right_pressed;

};
static struct host *notice_surfaces[2];
static int notice_panel_status,notice_panel_unread,notice_panel_dnd;
static struct host*video_backgrounds[OUTPUT_COUNT];
static struct host*panel_surfaces[OUTPUT_COUNT],*panel_probe_host;
#define DESKTOP_SURFACE_MODE 160
#define DESKTOP_EDITOR_MODE 163
static struct host*desktop_editor_surface;
#define DESKTOP_SURFACES (3*OUTPUT_COUNT)
static struct host*desktop_surfaces[DESKTOP_SURFACES];
static uint32_t connector_serial;
static unsigned config_revision;static cairo_surface_t*hover_image;static uint64_t hover_job_token,hover_result_token;static bool hover_result_tray,export_requested;static int export_status;
static struct host *cc_osd_host;
static unsigned recording_sessions;
static struct host *host(uint64_t h) { return (struct host *)(uintptr_t)h; }
static bool session_owner(struct host*s){return s&&(panel_probe_host?s==panel_probe_host:s->mode==0);}
static struct host*clipboard_owner(struct host*parent){return panel_probe_host?panel_probe_host:parent;}
static const char*surface_connector(struct host*s){
 if(!s)return NULL;
 // Keyboard-launch runner surfaces have no panel parent and own their target.
 if(s->mode==2)for(int i=0;i<OUTPUT_COUNT;i++)if(s->outputs[i].wl&&s->outputs[i].entered&&s->outputs[i].connector[0])return s->outputs[i].connector;
 if(s->mode!=0){if(s->mode==3||s->mode==7||s->mode==9||(s->mode>=70&&s->mode!=72&&s->mode!=82&&s->mode!=83))return NULL;s=s->popup_parent;}
 if(!s)return NULL;
 for(int i=0;i<OUTPUT_COUNT;i++)if(s->outputs[i].wl&&s->outputs[i].entered&&s->outputs[i].connector[0])return s->outputs[i].connector;
 return NULL;
}
static void select_output_view(struct host*s){ipc_view_output(s->mode==85?NULL:surface_connector(s));}
void sangui_shm_panel_context(uint64_t h){select_output_view(host(h));}
static uint64_t millis(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (uint64_t)t.tv_sec*1000+t.tv_nsec/1000000;}
static bool clipboard_sync(struct host*s){
 if(!session_owner(s)||!s->display)return false;
 bool changed=shell_clip_sync(&s->clipboard,s->registry,s->seat,cfg_clipboard_enabled()!=0);
 changed|=shell_clip_tick(&s->clipboard,millis());
 if(changed)s->pending|=REDRAW;
 return changed;
}
void sangui_shm_clip_sync(uint64_t h){clipboard_sync(clipboard_owner(host(h)));}
static bool settings_picker_native(struct host*s);
static bool settings_native_text(struct host*s);
static bool paste_mode(int mode){return mode==1||mode==2||mode==3||mode==7||mode==71||mode==72||mode==150;}
static int focused_paste_field(struct host*s){
 if(settings_picker_native(s))return s->focused&&settings_native_text(s)&&!(s->pending&CLOSED)?0:-1;
 if(s->settings_chooser||(s->mode==72&&!cfg_clipboard_enabled()))return -1;
 if(s->mode==3&&s->settings_search_focus)return s->focused&&!(s->pending&CLOSED)?0:-1;
 return s->pending&CLOSED?-1:paste_focused_field(s->mode,s->focused,s->menu,s->app_context,s->entry_focus,s->setting_edit!=0,s->editor_entry_active);
}
static void paste_cancel(struct host*s){paste_transport_cancel(s->paste);s->paste_field=-1;}
static void paste_close(struct host*s){paste_transport_close(s->paste);s->paste=NULL;s->paste_field=-1;}
static void paste_attach(struct host*s){if(!s->paste&&s->menu&&paste_mode(s->mode)&&s->paste_global&&s->seat)s->paste=paste_transport_open(s->registry,s->seat,s->paste_global,s->paste_version);}
static void paste_step(struct host*s){
 if(!s->paste)return;
 int field=focused_paste_field(s);
 if(field<0||field!=s->paste_field){paste_cancel(s);return;}
 if(paste_transport_tick(s->paste,millis(),true))s->pending|=REDRAW;
}
static int transition_component(struct host*s){return s->mode==1&&s->home_folder_anim_view>=1000?MOTION_FOLDER:MOTION_HOVER;}
static void transition(struct host*s){if(s->mode==1&&s->animating&&s->home_folder_anim_view>=1000)return;if(s->display&&s->mode!=2&&cfg_animation_enabled(MOTION_HOVER)){s->animation_start=millis();s->animating=true;}else s->animating=false;}
static double motion_progress(struct host*s){int c=transition_component(s);return !s->animating||!cfg_animation_enabled(c)?1:sangui_shm_host_motion_sample(0,1,millis()-s->animation_start,cfg_animation_effective_ms(c));}
static int opening_component(struct host*s){return sangui_shm_host_open_component(s->mode);}
extern int32_t sangui_shm_launcher_native_frame(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint64_t,double*,uint64_t,uint64_t*,uint64_t,double*,uint64_t);
static bool launcher_mode(struct host*s){return s->mode==1||s->mode==2;}
static void request_menu_close(struct host*s){if(!s->launcher_closing)s->pending|=launcher_mode(s)?DISMISS:CLOSED;}
static void opening_step(struct host*s){
 int c=opening_component(s);uint64_t now=millis();s->open_alpha=1.0;s->open_group=false;int shift=0;
 if(!s->open_started){s->open_started=true;s->open_component=c;s->open_style=cfg_animation_style(c);s->open_duration=cfg_animation_effective_ms(c);s->open_time=now;s->open_animating=s->display&&c>=0&&cfg_animation_enabled(c);}
 uint64_t age=s->open_preview?(uint64_t)s->open_preview_age:now-s->open_time;
 if(launcher_mode(s)&&(s->display||s->open_preview)){
   double frame[2]={0,1};int style=cfg_animation_style(c);
   uint64_t clock=s->open_preview?age*1000:(uint64_t)g_get_monotonic_time();
   s->open_animating=sangui_shm_launcher_native_frame(s->mode,style,cfg_animation_scheme(),cfg_animation_effective_ms(c),s->launcher_closing,s->open_preview,clock,s->launcher_values,16,s->launcher_times,11,frame,2)!=0;
   shift=(int)round(frame[0]);s->open_alpha=frame[1];
 }else if(s->open_animating&&cfg_animation_enabled(c)&&age<(uint64_t)s->open_duration){
   double p=sangui_shm_host_motion_sample(0,1,age,s->open_duration);
   if(s->open_style==2||c==MOTION_RUNNER_OPEN)s->open_alpha=.35+.65*p;
   else shift=(int)round(10*(1.0-p));
 }else s->open_animating=false;
 if(shift!=s->open_offset){if(s->inside)s->py+=s->open_offset-shift;s->open_offset=shift;s->input_dirty=true;}
 if(s->open_alpha<1){cairo_save(s->cr);cairo_set_operator(s->cr,CAIRO_OPERATOR_SOURCE);cairo_set_source_rgba(s->cr,0,0,0,0);cairo_paint(s->cr);cairo_restore(s->cr);cairo_push_group(s->cr);s->open_group=true;}
 if(shift)cairo_translate(s->cr,0,shift);
}
void sangui_shm_preview_open(uint64_t h,int32_t age){struct host*s=host(h);int c=opening_component(s);s->open_started=true;s->open_preview=true;s->open_preview_age=CLAMP(age,0,1000);memset(s->launcher_times,0,sizeof s->launcher_times);s->open_component=c;s->open_style=cfg_animation_style(c);s->open_duration=cfg_animation_effective_ms(c);s->open_time=millis();s->open_animating=c>=0&&cfg_animation_enabled(c);}
int32_t sangui_shm_animation_enabled(int32_t c){return cfg_animation_enabled(c);}
int32_t sangui_shm_animation_ms(int32_t c){return cfg_animation_effective_ms(c);}
int32_t sangui_shm_animation_scheme(void){return cfg_animation_scheme();}
static uint32_t blend(uint32_t a,uint32_t b,double t){return sangui_shm_host_blend(a,b,t);}
static bool device_settings_active(struct host*s);
static bool cc_input_active(struct host*s){return s&&(s->mode==83||device_settings_active(s));}
static bool feedback_mode(struct host*s){return device_settings_active(s)||s->mode==7||s->mode==71||s->mode==74||s->mode==230||s->mode==76||s->mode==77||s->mode==80||s->mode==81||s->mode==83;}
static bool control_equal(struct control_rect a,struct control_rect b){return a.x==b.x&&a.y==b.y&&a.w==b.w&&a.h==b.h&&a.role==b.role;}
static struct control_rect control_at(struct host*s,int x,int y){
 if(!s->inside||s->settings_chooser)return (struct control_rect){0};
 for(int i=s->cursor_hit_count-1;i>=0;i--){struct control_rect r=s->cursor_hits[i];if(x>=r.x&&x-r.x<r.w&&y>=r.y&&y-r.y<r.h)return r.role==POINTER_HAND?r:(struct control_rect){0};}
 return (struct control_rect){0};
}
static double feedback_sample(struct control_feedback*f,uint64_t now){return sangui_shm_host_motion_sample(f->from,f->to,now-f->at,f->duration);}
static void feedback_target(struct host*s,struct control_feedback*f,double target,uint64_t now){
 if(f->to==target)return;double from=feedback_sample(f,now);f->from=from;f->to=target;f->at=now;
 f->duration=s->display&&cfg_animation_enabled(MOTION_HOVER)?(target>1||from>1?MAX(60,cfg_animation_effective_ms(MOTION_HOVER)*3/4):cfg_animation_effective_ms(MOTION_HOVER)):0;
 if(fabs(from-target)>.001&&f->duration)s->feedback_animating=true;
 s->pending|=REDRAW;
}
static void feedback_update(struct host*s){
 if(!feedback_mode(s))return;struct control_rect r=control_at(s,s->px,s->py);uint64_t now=millis();int slot=-1,space=-1;
 if(s->control_down&&!control_equal(r,s->control_pressed))s->control_down=false;
 if(s->control_tip[0]&&(!control_equal(r,s->control_tip_rect)||s->control_down)){s->control_tip[0]=0;s->control_tip_at=0;s->control_tip_ready=false;s->pending|=REDRAW;}
 for(int i=0;i<3;i++){struct control_feedback*f=&s->feedback[i];if(f->rect.w&&control_equal(f->rect,r)){slot=i;continue;}
   if(f->rect.w)feedback_target(s,f,0,now);
   if(!f->rect.w||feedback_sample(f,now)<.001)space=i;
 }
 if(!r.w)return;
 if(slot<0){slot=space;if(slot<0){slot=0;for(int i=1;i<3;i++)if(s->feedback[i].at<s->feedback[slot].at)slot=i;}s->feedback[slot]=(struct control_feedback){.rect=r};}
 feedback_target(s,&s->feedback[slot],s->control_down?2.:1.,now);
}
static bool feedback_frames(struct host*s){
 if(!s->feedback_animating)return false;if(!cfg_animation_enabled(MOTION_HOVER)){s->feedback_animating=false;return false;}uint64_t now=millis();
 for(int i=0;i<3;i++){struct control_feedback*f=&s->feedback[i];if(f->rect.w&&f->duration&&now-f->at<(uint64_t)f->duration&&f->from!=f->to)return true;}
 s->feedback_animating=false;return false;
}
uint32_t sangui_shm_control_color(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t height,uint32_t base,uint32_t hot,uint32_t down){
 struct host*s=host(h);struct control_rect r={x,y,w,height,POINTER_HAND};double level=0;uint64_t now=millis();
 for(int i=0;i<3;i++)if(control_equal(s->feedback[i].rect,r)){level=cfg_animation_enabled(MOTION_HOVER)?feedback_sample(&s->feedback[i],now):s->feedback[i].to;break;}
 if(!s->display&&s->inside&&s->px>=x&&s->px-x<w&&s->py>=y&&s->py-y<height)level=s->control_down?2:1;
 return level<=1?blend(base,hot,level):blend(hot,down,level-1);
}
int32_t sangui_shm_media_cover(uint64_t h,int32_t x,int32_t y,int32_t size){struct host*s=host(h);return s&&s->cr&&media_art_draw(s->cr,x,y,size);}
int32_t sangui_shm_preview_media_cover(uint64_t h,const uint8_t*uri,uint64_t n){struct host*s=host(h);if(!s||s->display||!uri||!n||n>4095||memchr(uri,0,n))return 0;char*path=g_strndup((const char*)uri,n);media_art_select(path,1);g_free(path);gint64 until=g_get_monotonic_time()+2*G_TIME_SPAN_SECOND;while(media_art_pending()&&g_get_monotonic_time()<until){while(g_main_context_iteration(NULL,FALSE)){}g_usleep(1000);}return !media_art_pending();}
void sangui_shm_control_tip(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t height,const uint8_t*label,uint64_t n){
 struct host*s=host(h);struct control_rect r={x,y,w,height,POINTER_HAND};
 if((cc_input_active(s)||s->mode==80)&&s->cc_clip_bottom>s->cc_clip_top&&(s->py<s->cc_clip_top||s->py>=s->cc_clip_bottom||s->px<s->cc_clip_left||s->px>=s->cc_clip_right))return;
 if(!feedback_mode(s)||s->control_down||s->settings_chooser||!s->inside||s->px<x||s->px-x>=w||s->py<y||s->py-y>=height||!label||!n||n>=sizeof s->control_tip||memchr(label,0,n)||!g_utf8_validate((const char*)label,n,NULL))return;
 if(!control_equal(s->control_tip_rect,r)||strlen(s->control_tip)!=n||memcmp(s->control_tip,label,n)){memcpy(s->control_tip,label,n);s->control_tip[n]=0;s->control_tip_rect=r;s->control_tip_at=millis()+450;s->control_tip_ready=false;}
 s->control_tip_seen=true;
}
static void control_tip_draw(struct host*s){
 if(!s->control_tip_seen||s->settings_chooser){s->control_tip[0]=0;s->control_tip_at=0;s->control_tip_ready=false;return;}
 if(!s->control_tip_ready||!s->control_tip[0])return;
 cairo_text_extents_t ext;ui_font(s->cr,12,0,0);cairo_text_extents(s->cr,s->control_tip,&ext);int w=MIN(s->width-16,MAX(48,(int)ceil(ext.x_advance)+20)),ht=30;if(w<=0)return;
 struct control_rect r=s->control_tip_rect;int x=CLAMP(r.x+(r.w-w)/2,8,MAX(8,s->width-w-8)),y=r.y+r.h+6;if(y+ht+8>s->height)y=MAX(8,r.y-ht-6);
 ui_fill(s->cr,x,y,w,ht,6,cfg_color(C_CARD));ui_outline(s->cr,x,y,w,ht,6,1,cfg_color(C_LINE));ui_text_fit(s->cr,s->control_tip,x+10,y,w-20,ht,12,0,cfg_color(C_TEXT));
}
static int drag_sample(int from,int to,uint64_t at,uint64_t now,int duration){return sangui_shm_host_drag_sample(from,to,now-at,duration);}
static void drag_visual_position(struct host*s,uint64_t id,int bx,int by,int gx,int gy,bool dragging,int*x,int*y){
 *x=gx;*y=gy;if(!id)return;
 int index=-1,empty=-1;for(int i=0;i<64;i++){if(s->drag_visuals[i].id==id){index=i;break;}if(!s->drag_visuals[i].id)empty=i;}
 if(index<0){if(!dragging||empty<0)return;index=empty;s->drag_visuals[index]=(struct drag_visual){id,millis(),bx,by,bx,by,false};}
 struct drag_visual*v=&s->drag_visuals[index];v->seen=true;uint64_t now=millis();int duration=cfg_animation_effective_ms(MOTION_DRAG);
 if(!cfg_animation_enabled(MOTION_DRAG)||!s->display){v->fx=v->tx=gx;v->fy=v->ty=gy;v->at=now;if(!dragging)v->id=0;return;}
 int px=drag_sample(v->fx,v->tx,v->at,now,duration),py=drag_sample(v->fy,v->ty,v->at,now,duration);
 if(v->tx!=gx||v->ty!=gy){v->fx=px;v->fy=py;v->tx=gx;v->ty=gy;v->at=now;}
 *x=drag_sample(v->fx,v->tx,v->at,now,duration);*y=drag_sample(v->fy,v->ty,v->at,now,duration);
 if(*x!=gx||*y!=gy)s->drag_visual_frames=true;else if(!dragging)v->id=0;
}
static bool clipboard_frames(struct host*s){return s->mode==72&&s->clip_panel&&clip_panel_animating(s->clip_panel,millis());}
static void clipboard_thumbnail_step(struct host*s){
 if(session_owner(s))clip_thumb_reap_cancelled();
 if(s->mode==72&&s->clip_panel&&clip_panel_thumbnail_event(s->clip_panel))s->pending|=REDRAW;
}
static bool recording_frame_due(const struct host*s,uint64_t now){
 return s->mode==171&&!s->frame_callback&&(!s->recording_frame_at||
    (s->recording_armed&&!s->recording_start_confirmed)||
    (s->recording_heartbeat&&now-s->recording_frame_requested_at>=400));
}
static bool recording_frame_fresh(const struct host*s,uint64_t now){
 return !s->recording_heartbeat||now-MAX(s->recording_frame_at,s->recording_started_at)<=2200;
}
static void recording_frame_observed_at(struct host*s,uint64_t now){
 if(!s->recording_frame_at)s->pending|=REDRAW;
 s->recording_frame_at=now;
 if(s->recording_armed&&!s->recording_start_confirmed){
   if(s->recording_request_epoch==s->recording_arm_epoch)s->recording_start_confirmed=true;
   s->pending|=REDRAW;
 }
}
static bool settings_content_hidden(struct host*s);
static bool settings_present_matches(struct host*s,int page);
static bool settings_list_frames(struct host*s){return s->mode==3&&!settings_content_hidden(s)&&!s->setting_dropdown&&((s->settings_tab==SG_UPDATES&&s->update_scroll_active)||(s->settings_tab==SG_PLACES&&s->settings_place_active)||((s->settings_tab==SG_AUTOSTART||s->settings_tab==SG_DEFAULT_APPS)&&s->prefs_scroll_active)||(s->settings_tab==SG_INPUT&&s->input_scroll_active)||(s->settings_tab==SG_PHYSICAL_DISPLAYS&&s->embedded_scroll_active)||(s->settings_tab==SG_WORKSPACE_PROFILES&&s->workspace_scroll_active));}
static bool plugin_scroll_frames(struct host*s){return s->mode==3&&s->settings_tab==SG_PLUGINS&&!settings_content_hidden(s)&&!s->setting_dropdown&&plugin_settings_animating(s->plugin_settings);}
static void frame_done(void*d,struct wl_callback*cb,uint32_t time){
 (void)time;struct host*s=d;wl_callback_destroy(cb);s->frame_callback=NULL;
 if(s->mode==171)recording_frame_observed_at(s,millis());
 if(s->mode==7&&s->shot_frame_waiting){s->shot_frame_waiting=false;s->pending|=REDRAW;}
 if(s->animating){if(motion_progress(s)>=1){s->animating=false;s->home_folder_anim_view=0;}s->pending|=REDRAW;}if(s->start_scroll_active||s->agenda_scroll_frames||s->tray_scroll_active||s->widget_scroll_active||settings_list_frames(s)||s->runner_scroll_active||s->home_scroll_active||s->group_scroll_active||s->home_drag_time||s->feedback_animating||s->drag_visual_frames)s->pending|=REDRAW;if(s->open_animating||s->notice_frames||s->runner_frames||s->task_frames||s->agent_shift||s->agent_scroll_frames||s->cc_frames||s->settings_nav_frames||s->setting_dropdown_scroll_active||plugin_scroll_frames(s)||s->dropdown_motion.active||s->settings_icons.drop_motion.active||s->mode==72)s->pending|=REDRAW;
}
static const struct wl_callback_listener frame_listener={.done=frame_done};
static void games_invalidate(struct host*s){
 if(s->mode!=3||s->settings_tab!=SG_GAMING)return;
 s->settings_present_valid=false;s->settings_drawn=false;s->games_pressed_generation=s->games_key_generation=0;
 if(!++s->games_generation)++s->games_generation;
 if(s->settings_press_active){s->settings_press_active=false;s->settings_press_cancelled=true;}
 s->settings_pressed_page=-1;s->pending&=~(KEY|CLICK);
}
static void google_present_invalidate(struct host*s){
 if(s->mode!=3||s->settings_tab!=SG_GOOGLE_CALENDAR)return;
 s->google_presented_valid=false;s->google_pressed_revision=0;
 if(s->settings_press_active){s->settings_press_active=false;s->settings_press_cancelled=true;}
 s->pending&=~(KEY|CLICK);
}
static void agenda_remote_geometry_changed(struct host*s);
static void workspace_scroll_freeze(struct host*s){s->workspace_scroll_active=false;s->workspace_scroll_position=s->workspace_scroll_from=s->workspace_scroll_target=s->workspace_scroll;}
static void workspace_invalidate(struct host*s){s->workspace_presented=false;s->workspace_drawn=false;s->workspace_action=0;s->workspace_authorized=false;s->workspace_click_generation=s->workspace_key_generation=0;s->workspace_generation++;if(!s->workspace_generation)s->workspace_generation++;}
static void recompute_scale(struct host *s) {
    int scale = 1;
    for (int i = 0; i < OUTPUT_COUNT; ++i)
        if (s->outputs[i].entered && s->outputs[i].scale > scale) scale = s->outputs[i].scale;
    if (s->scale != scale) { workspace_scroll_freeze(s);workspace_invalidate(s);google_present_invalidate(s);games_invalidate(s);s->scale = scale;agenda_remote_geometry_changed(s); s->pending |= REDRAW; }
}
// Probe hosts have no entered surface, so scale recomputation alone cannot
// wake the runtime when compositor metadata arrives after connector discovery.
static void output_probe_changed(struct output *out) {
    if (out->owner == panel_probe_host) out->owner->pending |= REDRAW;
}
static void output_geometry(void *d, struct wl_output *o, int32_t x, int32_t y, int32_t pw, int32_t ph, int32_t sp, const char *make, const char *model, int32_t transform) {
    (void)o; (void)x; (void)y; (void)pw; (void)ph; (void)sp; (void)make; (void)model; struct output*out=d;if(out->transform!=transform){out->transform=transform;output_probe_changed(out);}
}
static void output_mode(void *d, struct wl_output *o, uint32_t flags, int32_t w, int32_t h, int32_t refresh) { (void)o;(void)refresh;struct output*out=d;if((flags&WL_OUTPUT_MODE_CURRENT)&&(out->mode_w!=w||out->mode_h!=h)){out->mode_w=w;out->mode_h=h;output_probe_changed(out);} }
static void output_done(void *d, struct wl_output *o) { (void)o; recompute_scale(((struct output *)d)->owner); }
static void output_scale(void *d, struct wl_output *o, int32_t scale) {
    (void)o;
    struct output *out = d;
    int next = scale > 0 && scale <= 8 ? scale : 1;
    if(out->scale!=next){out->scale=next;output_probe_changed(out);}
    recompute_scale(out->owner);
}
static void output_connector(struct output*out,const char*name){
 if(!name||strlen(name)>=sizeof out->connector||!strcmp(out->connector,name))return;
 snprintf(out->connector,sizeof out->connector,"%s",name);if(++connector_serial==0)++connector_serial;out->connector_token=connector_serial;out->owner->pending|=REDRAW;
}
#ifdef WL_OUTPUT_NAME_SINCE_VERSION
static void output_name(void*d,struct wl_output*o,const char*n){(void)o;output_connector(d,n);}
static void output_description(void*d,struct wl_output*o,const char*n){(void)d;(void)o;(void)n;}
#endif
static const struct wl_output_listener output_listener = { .geometry = output_geometry, .mode = output_mode, .done = output_done, .scale = output_scale
#ifdef WL_OUTPUT_NAME_SINCE_VERSION
, .name=output_name,.description=output_description
#endif
};
/* xdg-output protocol copyright 2017 Red Hat Inc.; see THIRD_PARTY_NOTICES.md. */
static const struct wl_interface sangui_xdg_output;
static const struct wl_interface*xdg_output_types[]={&sangui_xdg_output,&wl_output_interface};
static const struct wl_message output_manager_requests[]={{"destroy","",NULL},{"get_xdg_output","no",xdg_output_types}};
static const struct wl_message xdg_output_requests[]={{"destroy","",NULL}};
static const struct wl_message xdg_output_events[]={{"logical_position","ii",NULL},{"logical_size","ii",NULL},{"done","",NULL},{"name","2s",NULL},{"description","2s",NULL}};
static const struct wl_interface sangui_xdg_output_manager={"zxdg_output_manager_v1",2,2,output_manager_requests,0,NULL};
static const struct wl_interface sangui_xdg_output={"zxdg_output_v1",2,1,xdg_output_requests,5,xdg_output_events};
static void xdg_logical_position(void*d,struct wl_proxy*p,int32_t x,int32_t y){(void)p;struct output*o=d;if(!o->logical_position_known||o->logical_x!=x||o->logical_y!=y){o->logical_x=x;o->logical_y=y;o->logical_position_known=true;output_probe_changed(o);}}
static void xdg_logical_size(void*d,struct wl_proxy*p,int32_t w,int32_t h){(void)p;struct output*o=d;if(w>0&&h>0&&(o->logical_w!=w||o->logical_h!=h)){o->logical_w=w;o->logical_h=h;output_probe_changed(o);}}
static void xdg_output_done(void*d,struct wl_proxy*p){(void)d;(void)p;}
static void xdg_output_name(void*d,struct wl_proxy*p,const char*s){(void)p;output_connector(d,s);}
static void xdg_output_string(void*d,struct wl_proxy*p,const char*s){(void)d;(void)p;(void)s;}
static void output_attach(struct host*s,struct output*o){
 if(!s->output_manager||!o->wl||o->xdg)return;uint32_t version=wl_proxy_get_version(s->output_manager);
 o->xdg=wl_proxy_marshal_flags(s->output_manager,1,&sangui_xdg_output,version,0,NULL,o->wl);
 static void(*listener[])(void)={(void(*)(void))xdg_logical_position,(void(*)(void))xdg_logical_size,(void(*)(void))xdg_output_done,(void(*)(void))xdg_output_name,(void(*)(void))xdg_output_string};
 if(o->xdg)wl_proxy_add_listener(o->xdg,listener,o);
}
static void output_detach(struct output*o){if(o->xdg){wl_proxy_marshal_flags(o->xdg,0,NULL,wl_proxy_get_version(o->xdg),WL_MARSHAL_FLAG_DESTROY);o->xdg=NULL;}}
static int logical_height(const struct output*o){
 if(o->logical_h>0)return o->logical_h;
 return ((o->transform&1)?o->mode_w:o->mode_h)/MAX(1,o->scale);
}
static int output_height(struct host*s){
 if(!s)return 0;
 struct output*only=NULL;int count=0;
 for(int i=0;i<OUTPUT_COUNT;i++)if(s->outputs[i].wl){
   if(s->outputs[i].entered)return logical_height(&s->outputs[i]);
   only=&s->outputs[i];count++;
 }
 return count==1?logical_height(only):0;
}
static int runner_bottom(const struct host*s){return s->runner_position==RUNNER_BOTTOM;}
static void surface_output(struct host *s, struct wl_output *wl, bool entered) {
    for (int i = 0; i < OUTPUT_COUNT; ++i)
        if (s->outputs[i].wl == wl) s->outputs[i].entered = entered;
    recompute_scale(s);
}
static void surface_enter(void *d, struct wl_surface *wl, struct wl_output *o) {
 (void)wl;struct host*s=d;surface_output(s,o,true);
 if(s->mode==171)for(int i=0;i<OUTPUT_COUNT;i++)if(s->outputs[i].wl==o&&!strcmp(s->outputs[i].connector,s->recording_target)){s->recording_surface_entered=1;s->pending|=REDRAW;}
}
static void surface_leave(void *d, struct wl_surface *wl, struct wl_output *o) {
 (void)wl;struct host*s=d;surface_output(s,o,false);
 if(s->mode==171)for(int i=0;i<OUTPUT_COUNT;i++)if(s->outputs[i].wl==o&&!strcmp(s->outputs[i].connector,s->recording_target)){s->recording_surface_entered=0;s->pending|=REDRAW;}
}
static const struct wl_surface_listener surface_listener = { .enter = surface_enter, .leave = surface_leave };
static bool agenda_remote_ready(struct host*s,int phase){return s&&s->mode==74&&(phase==2||phase==3)&&phase==s->agenda_remote_phase&&s->agenda_remote_generation&&s->agenda_remote_presented==s->agenda_remote_generation&&s->width>=300&&s->height>=220&&s->agenda_remote_width==s->width&&s->agenda_remote_height==s->height&&s->agenda_remote_scale==s->scale;}
static void agenda_remote_geometry_changed(struct host*s){if(s->mode==74&&s->agenda_remote_phase){s->agenda_remote_presented=s->agenda_remote_pressed=0;s->editor_head=s->editor_tail=0;s->pending&=~CLICK;}}
static void configure(void *d, struct zwlr_layer_surface_v1 *layer, uint32_t serial, uint32_t w, uint32_t h) {
    struct host *s = d;
    zwlr_layer_surface_v1_ack_configure(layer, serial);
    /* Compositor chooses width when both horizontal edges are anchored. */
    if(!w&&s->requested_w>0)w=s->requested_w;
    if (w == 0 || w > 16384 || h > (s->mode==7||s->mode==9||s->mode==71||s->mode==DESKTOP_EDITOR_MODE?16384:1024)) { s->pending |= CLOSED; return; }
    int height=h?(int)h:s->bar_height;
    bool changed=!s->configured||s->width!=(int)w||s->height!=height;
    s->width=(int)w;s->height=height;
    s->configured=true;
    if(changed){workspace_scroll_freeze(s);workspace_invalidate(s);google_present_invalidate(s);games_invalidate(s);agenda_remote_geometry_changed(s);if(s->mode==74){s->control_down=false;s->pending&=~CLICK;s->editor_head=s->editor_tail=0;s->agenda_axis_value=0;}if(s->mode==71){s->agent_pressed=false;s->agent_axis=0;s->editor_head=s->editor_tail=0;s->agent_render_revision++;}if(s->mode==4||s->mode==6){s->tray_scroll_valid=s->tray_menu_pressed=false;s->tray_press_token=s->pressed_tray=0;s->tray_dragged=false;s->pending&=~CLICK;}s->pending|=REDRAW;}
}
static void layer_closed(void *d, struct zwlr_layer_surface_v1 *l) { (void)l; ((struct host *)d)->pending |= CLOSED; }
static const struct zwlr_layer_surface_v1_listener layer_listener = { .configure = configure, .closed = layer_closed };
static void wm_ping(void*d,struct xdg_wm_base*wm,uint32_t serial){(void)d;xdg_wm_base_pong(wm,serial);}
static const struct xdg_wm_base_listener wm_listener={.ping=wm_ping};
static void top_configure(void*d,struct xdg_toplevel*t,int32_t w,int32_t h,struct wl_array*states){
 (void)t;(void)states;struct host*s=d;if(w>0&&w<=8192)s->next_width=w;if(h>0&&h<=8192)s->next_height=h;
}
static void top_close(void*d,struct xdg_toplevel*t){(void)t;((struct host*)d)->pending|=CLOSED;}
static const struct xdg_toplevel_listener top_listener={.configure=top_configure,.close=top_close};
static void xdg_configure(void*d,struct xdg_surface*x,uint32_t serial){
 struct host*s=d;xdg_surface_ack_configure(x,serial);
 if(!s->configured||s->width!=s->next_width||s->height!=s->next_height){workspace_scroll_freeze(s);workspace_invalidate(s);google_present_invalidate(s);games_invalidate(s);s->width=s->next_width;s->height=s->next_height;s->configured=true;s->pending|=REDRAW;}
}
static const struct xdg_surface_listener xdg_listener={.configure=xdg_configure};
static void grab_cleared(void*d,struct wl_proxy*g){(void)g;struct host*s=d;if(!s->settings_chooser)request_menu_close(s);}
static int task_hit_at(struct host*s,int x){
 for(int i=0;i<s->task_hit_count;i++)if(x>=s->task_hits[i].x&&x<s->task_hits[i].x+s->task_hits[i].w)return i;return -1;
}
static int settings_origin(struct host*s){return sangui_shm_host_settings_origin(s->width);}
static void embedded_display_scroll_reset(struct host*s){s->embedded_scroll_active=false;s->embedded_scroll=s->embedded_scroll_from=s->embedded_scroll_target=s->embedded_display[4];}
static void settings_scroll_cancel_press(struct host*s){if(s->settings_press_active){s->settings_press_active=false;s->settings_press_cancelled=true;}}
static void embedded_display_scroll_draw(struct host*s,double offset){int pixel=(int)lround(offset);if(pixel!=s->embedded_display[4]){settings_scroll_cancel_press(s);s->embedded_display[4]=pixel;s->pending|=REDRAW;}s->embedded_scroll=offset;}
static void embedded_display_scroll_sizes(struct host*s,int*content,int*viewport){*content=sangui_shm_embedded_display_scroll_extent(s->height,s->embedded_display,G_N_ELEMENTS(s->embedded_display),0);*viewport=sangui_shm_embedded_display_scroll_extent(s->height,s->embedded_display,G_N_ELEMENTS(s->embedded_display),1);}
static void embedded_display_scroll_tick(struct host*s,uint64_t now){if(!s->embedded_scroll_active)return;int n,v;embedded_display_scroll_sizes(s,&n,&v);int ms=cfg_animation_effective_ms(MOTION_HOVER);if(!cfg_animation_enabled(MOTION_HOVER)||cfg_animation_scheme()==2)ms=0;uint64_t age=now>=s->embedded_scroll_started?now-s->embedded_scroll_started:0;double next=sangui_shm_list_scroll_sample(s->embedded_scroll_from,s->embedded_scroll_target,age,ms,n,v);embedded_display_scroll_draw(s,next);if(ms<=0||age>=(uint64_t)ms||n<=v){s->embedded_scroll_active=false;s->embedded_scroll_target=next;}}
static void embedded_display_scroll_to(struct host*s,double delta,uint64_t now,bool direct){int n,v;embedded_display_scroll_sizes(s,&n,&v);if(!v)return;settings_scroll_cancel_press(s);embedded_display_scroll_tick(s,now);double target=sangui_shm_list_scroll_target(s->embedded_scroll,s->embedded_scroll_target,delta,n,v,direct);s->embedded_scroll_from=s->embedded_scroll;s->embedded_scroll_target=target;s->embedded_scroll_started=now;s->embedded_scroll_active=!direct&&target!=s->embedded_scroll;if(!s->embedded_scroll_active)embedded_display_scroll_draw(s,target);else s->pending|=REDRAW;}
static bool embedded_display_present_matches(struct host*s){
 if(!s->display)return true;
 if(!s->embedded_painted_valid||s->width!=s->embedded_painted_w||s->height!=s->embedded_painted_h)return false;
 const int fields[]={0,1,2,3,7,8,9,10,11,18,19};
 for(size_t i=0;i<G_N_ELEMENTS(fields);i++){int f=fields[i];if(s->embedded_display[f]!=s->embedded_painted[f])return false;}
 return true;
}
enum {ED_IDLE,ED_TESTING,ED_CONFIRM,ED_KEEPING,ED_REVERTING,ED_KEPT,ED_RESTORED,ED_UNCHANGED,ED_UNKNOWN,ED_REJECTED};
static void embedded_display_guard_end(struct host*s,int phase){if(s->embedded_guard_owner)sangui_shm_display_edit_close();s->embedded_guard_owner=false;s->embedded_display[19]=phase;s->embedded_display[20]=0;s->embedded_display[21]=0;s->embedded_display[6]=10;s->pending|=REDRAW;}
static void embedded_display_guard_close(struct host*s){if(s&&s->embedded_guard_owner)embedded_display_guard_end(s,ED_UNKNOWN);}
static void embedded_display_guard_decide(struct host*s,bool keep){if(!s->embedded_guard_owner)return;int phase=s->embedded_display[19];uint64_t now=sangui_shm_display_edit_now();if(phase==ED_TESTING&&!keep){s->embedded_display[19]=ED_REVERTING;s->pending|=REDRAW;return;}if(phase!=ED_CONFIRM)return;if(keep&&(!s->embedded_display[21]||(s->display&&(!embedded_display_present_matches(s)||!s->embedded_painted[21]))))return;keep=keep&&now<s->embedded_guard_deadline;if(sangui_shm_display_edit_decide(keep))embedded_display_guard_end(s,ED_UNKNOWN);else{s->embedded_display[19]=keep?ED_KEEPING:ED_REVERTING;s->embedded_display[21]=0;s->pending|=REDRAW;}}
static void embedded_display_guard_tick(struct host*s){if(!s->embedded_guard_owner)return;uint64_t now=sangui_shm_display_edit_now();int status=sangui_shm_display_edit_status();int phase=s->embedded_display[19];if(status==DISPLAY_GUARD_READY){s->embedded_guard_deadline=sangui_shm_display_edit_deadline();s->embedded_display[21]=0;s->embedded_display[6]=10;if(phase==ED_REVERTING||now>=s->embedded_guard_deadline){if(sangui_shm_display_edit_decide(0))embedded_display_guard_end(s,ED_UNKNOWN);else s->embedded_display[19]=ED_REVERTING;}else if(phase==ED_TESTING){s->embedded_display[19]=ED_CONFIRM;}else{embedded_display_guard_end(s,ED_UNKNOWN);return;}s->pending|=REDRAW;}else if(status!=0){int end=status==DISPLAY_GUARD_KEEP&&phase==ED_KEEPING?ED_KEPT:status==DISPLAY_GUARD_RESTORED?ED_RESTORED:status==DISPLAY_GUARD_UNCHANGED?ED_UNCHANGED:status==DISPLAY_GUARD_REJECTED?ED_REJECTED:ED_UNKNOWN;embedded_display_guard_end(s,end);return;}if(!s->embedded_guard_owner)return;if(now<s->embedded_guard_start||now-s->embedded_guard_start>=22000){embedded_display_guard_end(s,ED_UNKNOWN);return;}if(s->embedded_display[19]==ED_CONFIRM){uint64_t left=now<s->embedded_guard_deadline?s->embedded_guard_deadline-now:0;int remaining=(int)((left+999)/1000);if(remaining!=s->embedded_display[20]){s->embedded_display[20]=remaining;s->pending|=REDRAW;}if(!remaining)embedded_display_guard_decide(s,false);}}
static void embedded_display_refresh(struct host*s,int fixture){
 embedded_display_guard_close(s);s->embedded_painted_valid=false;char name[256]={0};int selected=s->embedded_display[1];
 if(s->embedded_display[0]&&selected>=0&&selected<sangui_shm_display_count())sangui_shm_display_text(selected,0,(uint8_t*)name,sizeof name-1);
 int ok=(s->display?sangui_shm_display_load():sangui_shm_display_fixture(fixture))==0;
 int next=0;for(int i=0;ok&&i<sangui_shm_display_count();i++){
   char candidate[256]={0};sangui_shm_display_text(i,0,(uint8_t*)candidate,sizeof candidate-1);
   if(*name&&!strcmp(name,candidate)){next=i;break;}
 }
 sangui_shm_embedded_display_reset(ok,next,s->embedded_display,G_N_ELEMENTS(s->embedded_display));s->embedded_display[18]=ok&&s->display&&sangui_shm_display_edit_capable();embedded_display_scroll_reset(s);s->pending|=REDRAW;
}
static int embedded_display_target(struct host*s,int x,int y){if(!embedded_display_present_matches(s))return 0;const int32_t*state=s->display?s->embedded_painted:s->embedded_display;return sangui_shm_embedded_display_target(state,G_N_ELEMENTS(s->embedded_display),s->height,x-settings_origin(s),y);}
static int embedded_display_result(struct host*s,int result){if(result==3&&!embedded_display_present_matches(s)){s->pending|=REDRAW;return 0;}if(result==2)embedded_display_refresh(s,0);else if(result==3&&s->display&&!s->embedded_guard_owner&&s->embedded_display[18]){int32_t*a=s->embedded_display;if(sangui_shm_display_edit_submit_checked(a[1],a[2],a[9],a[10],a[7],a[8]))embedded_display_guard_end(s,ED_REJECTED);else{s->embedded_guard_owner=true;s->embedded_guard_start=sangui_shm_display_edit_now();s->embedded_guard_deadline=0;a[19]=ED_TESTING;a[6]=10;a[20]=a[21]=0;}}else if(result==4)embedded_display_guard_decide(s,false);else if(result==5)embedded_display_guard_decide(s,true);else if(result)embedded_display_scroll_reset(s);if(result)s->pending|=REDRAW;return result!=0;}
static int embedded_display_action(struct host*s,int target){return embedded_display_result(s,sangui_shm_embedded_display_action(target,s->height,s->embedded_display,G_N_ELEMENTS(s->embedded_display)));}

static int input_offset_index(struct host*s){return s->embedded_input[3]?5:4;}
static void embedded_input_scroll_reset(struct host*s){s->input_scroll_active=false;s->input_scroll=s->input_scroll_from=s->input_scroll_target=s->embedded_input[input_offset_index(s)];}
static void embedded_input_scroll_draw(struct host*s,double offset){int index=input_offset_index(s),pixel=(int)lround(offset);if(pixel!=s->embedded_input[index]){settings_scroll_cancel_press(s);s->embedded_input[index]=pixel;s->pending|=REDRAW;}s->input_scroll=offset;}
static void embedded_input_scroll_sizes(struct host*s,int*n,int*v){*n=sangui_shm_embedded_input_extent(s->height,s->embedded_input,G_N_ELEMENTS(s->embedded_input),0);*v=sangui_shm_embedded_input_extent(s->height,s->embedded_input,G_N_ELEMENTS(s->embedded_input),1);}
static void embedded_input_scroll_tick(struct host*s,uint64_t now){if(!s->input_scroll_active)return;int n,v;embedded_input_scroll_sizes(s,&n,&v);int ms=cfg_animation_effective_ms(MOTION_HOVER);if(!cfg_animation_enabled(MOTION_HOVER)||cfg_animation_scheme()==2)ms=0;uint64_t age=now>=s->input_scroll_started?now-s->input_scroll_started:0;double next=sangui_shm_list_scroll_sample(s->input_scroll_from,s->input_scroll_target,age,ms,n,v);embedded_input_scroll_draw(s,next);if(ms<=0||age>=(uint64_t)ms||n<=v){s->input_scroll_active=false;s->input_scroll_target=next;}}
static void embedded_input_scroll_to(struct host*s,double delta,uint64_t now,bool direct){int n,v;embedded_input_scroll_sizes(s,&n,&v);if(!v)return;settings_scroll_cancel_press(s);embedded_input_scroll_tick(s,now);double target=sangui_shm_list_scroll_target(s->input_scroll,s->input_scroll_target,delta,n,v,direct);s->input_scroll_from=s->input_scroll;s->input_scroll_target=target;s->input_scroll_started=now;s->input_scroll_active=!direct&&target!=s->input_scroll;if(!s->input_scroll_active)embedded_input_scroll_draw(s,target);else s->pending|=REDRAW;}
static void embedded_input_cancel_load(struct host*s){if(s&&s->input_load_task){sangui_shm_input_load_cancel(s->input_load_task);s->input_load_task=0;}}
static void embedded_input_reset(struct host*s,int available,int tab){int find=-1;if(available==1&&*s->input_preferred){for(int i=0;i<sangui_shm_input_count();i++){char name[256]={0};sangui_shm_input_text(i,0,(uint8_t*)name,sizeof name-1);if(!strcmp(name,s->input_preferred)){find=i;break;}}}s->input_painted_valid=false;sangui_shm_embedded_input_reset(available,tab,find,s->embedded_input,G_N_ELEMENTS(s->embedded_input));embedded_input_scroll_reset(s);s->pending|=REDRAW;}
static void embedded_input_refresh(struct host*s,int fixture,int tab){if(s->input_edit_task||s->embedded_input[8]!=0)return;embedded_input_cancel_load(s);memset(s->input_preferred,0,sizeof s->input_preferred);if(s->embedded_input[0]==1&&s->embedded_input[2]>=0)sangui_shm_input_text(s->embedded_input[2],0,(uint8_t*)s->input_preferred,sizeof s->input_preferred-1);if(s->display){embedded_input_reset(s,0,tab);s->input_load_task=sangui_shm_input_load_start();if(!s->input_load_task)embedded_input_reset(s,-1,tab);}else embedded_input_reset(s,sangui_shm_input_fixture(fixture)==0?1:-1,tab);}
static void embedded_input_load_tick(struct host*s){if(!s->input_load_task)return;int result=sangui_shm_input_load_poll(s->input_load_task);if(result){s->input_load_task=0;embedded_input_reset(s,result==1?1:-1,s->embedded_input[1]);}}
static bool embedded_input_present_matches(struct host*s){if(!s->display)return true;if(!s->input_painted_valid||s->width!=s->input_painted_w||s->height!=s->input_painted_h)return false;for(size_t i=0;i<G_N_ELEMENTS(s->embedded_input);i++)if((i<4||i>=7)&&s->embedded_input[i]!=s->input_painted[i])return false;return true;}
static int embedded_input_target(struct host*s,int x,int y){if(!embedded_input_present_matches(s))return 0;const int32_t*state=s->display?s->input_painted:s->embedded_input;return sangui_shm_embedded_input_target(state,G_N_ELEMENTS(s->embedded_input),s->height,x-settings_origin(s),y);}
static uint64_t input_generation;
static int input_step(struct host*s,int action,int id,int value,int result,uint64_t epoch,uint64_t session,bool painted){
 return sangui_shm_input_controller_step(action,id,value,result,epoch,session,painted,s->embedded_input+8,4,s->input_edit_tokens,2);
}
static void embedded_input_edit_tick(struct host*s){
 if(!s->input_edit_task)return;uint64_t epoch;int result;InputEditSeen seen;
 if(!input_edit_task_poll(s->input_edit_task,&epoch,&result,&seen))return;
 input_edit_task_release(s->input_edit_task);s->input_edit_task=NULL;
 if(epoch!=s->input_edit_tokens[0])return;
 int phase=s->embedded_input[8];
 if(s->embedded_input[12]==1){s->embedded_input[12]=result==EDIT_OBSERVED?2:3;s->pending|=REDRAW;s->input_painted_valid=false;return;}
 if(phase==1){
   if(result==EDIT_READY&&(seen.id!=s->embedded_input[9]||seen.peer.pid<=0||!seen.peer.started))result=EDIT_UNAVAILABLE;
   if(input_step(s,2,0,seen.units,result,epoch,epoch,false)){if(result==EDIT_READY){s->input_edit_seen=seen;s->embedded_input[7]=31;}else s->embedded_input[7]=30;}
 }else if(phase==3||phase==5){input_step(s,5,0,0,result,epoch,0,false);s->embedded_input[7]=s->embedded_input[8]==4?32:30;}
 s->pending|=REDRAW; s->input_painted_valid=false;
}
static void embedded_input_release_edit(struct host*s){s->input_slider_drag=false;if(s->input_edit_task){input_edit_task_release(s->input_edit_task);s->input_edit_task=NULL;}}
static void embedded_input_leave(struct host*s){s->input_slider_drag=false;if(s->embedded_input[12]==1)return;int phase=s->embedded_input[8];if(phase==1||phase==2){if(input_step(s,7,0,0,0,s->input_edit_tokens[0],0,false)){embedded_input_release_edit(s);memset(&s->input_edit_seen,0,sizeof s->input_edit_seen);s->input_painted_valid=false;}}}
static int embedded_input_result(struct host*s,int result){
 if(!result)return 0;
 int32_t*a=s->embedded_input;uint64_t epoch=s->input_edit_tokens[0];bool painted=embedded_input_present_matches(s);
 if(a[12]==1)return 0;
 if(result>=200&&result<=210){
   if(!s->display||!painted||s->input_edit_task||input_generation==UINT64_MAX)return 0;
   epoch=++input_generation;
   if(!input_step(s,1,result-200,0,0,epoch,0,false))return 0;embedded_input_scroll_reset(s);a[7]=30;a[12]=0;
   s->input_edit_task=input_edit_observe_start(result-200,epoch);
   if(!s->input_edit_task)input_step(s,2,0,0,EDIT_UNAVAILABLE,epoch,0,false);
 }else if(result>=2900&&result<=5000){int before=a[11];if(!s->display||!painted||!input_step(s,3,0,result-3000,0,epoch,0,false))return 0;if(a[12]==2&&before!=a[11])a[12]=0;
 }else if(result==305){
   if(!s->display||!painted||s->input_edit_task||s->input_edit_seen.id!=a[9]||!s->input_edit_tokens[1]||a[12]==3||s->height<(a[8]==2?354:284))return 0;
   int value=sangui_shm_input_export_value(a[8],a[9],a[10],a[11]);if(value==-2147483647)return 0;
   InputEditSeen expected=s->input_edit_seen;expected.units=value;a[12]=1;
   s->input_edit_task=input_edit_export_start(&expected,cfg_app_theme_root(),epoch);
   if(!s->input_edit_task)a[12]=3;
 }else if(result==300||result==302){
   if(!s->display||!painted||s->input_edit_task||s->input_edit_seen.id!=a[9]||!s->input_edit_tokens[1])return 0;
   InputEditSeen expected=s->input_edit_seen;
   expected.units=result==300?a[10]:a[11];
   if(!input_step(s,result==300?4:6,0,0,0,epoch,0,painted))return 0;a[12]=0;
   s->input_edit_task=input_edit_apply_start(&expected,result==300?a[11]:a[10],epoch);
   if(!s->input_edit_task)input_step(s,5,0,0,EDIT_UNAVAILABLE,epoch,0,false);
 }else if(result==301){
   if(!painted)return 0;
   if(a[8]==1||a[8]==2){if(!input_step(s,7,0,0,0,epoch,0,false))return 0;embedded_input_release_edit(s);a[7]=4;}
   else {if(!input_step(s,8,0,0,0,epoch,0,false))return 0;embedded_input_refresh(s,0,a[1]);}
   memset(&s->input_edit_seen,0,sizeof s->input_edit_seen);a[12]=0;
 }else if(result==2)embedded_input_refresh(s,0,a[1]);
 else embedded_input_scroll_reset(s);
 s->input_painted_valid=false;s->pending|=REDRAW;return 1;
}
static void embedded_input_drag_cancel(struct host*s){if(s->input_slider_drag){s->input_slider_drag=false;s->settings_press_cancelled=true;s->pending|=REDRAW;}}
static void embedded_input_drag(struct host*s){if(!s->input_slider_drag||s->embedded_input[8]!=2||s->embedded_input[12]==1)return;int v=sangui_shm_input_edit_drag_value(s->embedded_input[9],s->px-settings_origin(s));int before=s->embedded_input[11];if(input_step(s,3,0,v,0,s->input_edit_tokens[0],0,false)){if(s->embedded_input[12]==2&&before!=s->embedded_input[11])s->embedded_input[12]=0;s->input_painted_valid=false;s->pending|=REDRAW;}}
static int embedded_input_action(struct host*s,int target){return embedded_input_result(s,sangui_shm_embedded_input_action(target,s->height,s->embedded_input,G_N_ELEMENTS(s->embedded_input)));}

static bool prefs_page(struct host*s);
static bool prefs_picker(struct host*s);
static int prefs_hit(struct host*s,int x,int y);
static int prefs_activate(struct host*s,int hit);
static int prefs_visible(struct host*s);
static void prefs_scroll(struct host*s,double delta,bool direct);
static void prefs_reset_scroll(struct host*s);
static void prefs_select(struct host*s,int index);
static void prefs_draw(struct host*s,uint64_t h);

static int wallpaper_preview_height(struct host*s);
static int settings_page(struct host*s){return s->settings_tab==SG_WALLPAPER&&s->video_settings?SG_VIDEO:s->settings_tab;}
static bool settings_picker_native(struct host*s){
 return s->settings_chooser&&file_chooser_is_native&&file_chooser_is_native(s->settings_chooser)&&file_chooser_state&&file_chooser_state(s->settings_chooser)==1;
}
static bool settings_native_text(struct host*s){return settings_picker_native(s)&&file_chooser_native_text_focus&&file_chooser_native_text_focus(s->settings_chooser);}
static void settings_native_input(struct host*s,int action,const char*text){
 s->settings_native_down=false;
 if(settings_picker_native(s)&&file_chooser_native_input&&file_chooser_native_input(s->settings_chooser,action,text))s->pending|=REDRAW;
}
static void setting_cancel_dropdown(struct host*s);
static void setting_close_dropdown(struct host*s);
static void settings_picker_cancel(struct host*s){
 if(!s->settings_chooser)return;paste_cancel(s);s->settings_native_down=false;if(file_chooser_cancel)file_chooser_cancel(s->settings_chooser);if(file_chooser_free)file_chooser_free(s->settings_chooser);s->settings_chooser=NULL;
}
static int settings_picker_kind(int code){
 if(code>=200&&code<200+semantic_icons_count())return FILE_CHOOSE_PNG;
 switch(code){case SET_PROFILE_AVATAR:return FILE_CHOOSE_AVATAR;case SET_BG:case SET_WALLPAPER:case SET_VIDEO_POSTER:return FILE_CHOOSE_IMAGE;
 case SET_VIDEO_FILE:return FILE_CHOOSE_VIDEO;case SET_CAPTURE_DIRECTORY:case SET_RUNNER_FILE_ROOT:case 76:return FILE_CHOOSE_DIRECTORY;case 300:return FILE_CHOOSE_PLUGIN;case 392:return FILE_CHOOSE_ANY;case 77:return FILE_CHOOSE_ICON;
 default:return 0;}
}
static int profile_avatar_begin(struct host*s,const char*path){
 profile_media_drop(s->avatar_job);s->avatar_job=NULL;
 if(cfg_set_profile_avatar(path)==0){profile_avatar_clear();return 0;}
 s->avatar_job=profile_media_start(path);return s->avatar_job?0:-1;
}
static bool settings_picker_begin(struct host*s,int code){
 int kind=settings_picker_kind(code);if(!kind)return false;
 semantic_settings_escape(&s->settings_icons);semantic_settings_cancel_motion(&s->settings_icons);
 if(s->settings_chooser){snprintf(s->notice,sizeof s->notice,"A file chooser is already open.");s->pending|=REDRAW;return false;}
 bool native=cfg_file_picker_provider()!=0;
 if(!file_chooser_state||!file_chooser_path||!file_chooser_cancel||!file_chooser_free||(native?(!file_chooser_begin_native||!file_chooser_is_native||!file_chooser_native_draw||!file_chooser_native_input||!file_chooser_native_click):!file_chooser_begin)){
   snprintf(s->notice,sizeof s->notice,"%s",native?"Sangui file picker unavailable in this build. Choose System file dialog or type a path.":"System file dialog unavailable. Choose Sangui file picker or type a path.");s->pending|=REDRAW;return false;
 }
 char*current=NULL;const char*title="Choose local image";
 if(code==SET_PROFILE_AVATAR){current=cfg_profile_avatar_source();title="Choose avatar image or video";}
 else if(code==SET_BG){current=cfg_background_path();title="Choose menu background";}
 else if(code==SET_WALLPAPER){current=cfg_wallpaper_path();title="Choose wallpaper";}
 else if(code==SET_VIDEO_FILE||code==SET_VIDEO_POSTER){current=cfg_video_path(cfg_video_selected(),code==SET_VIDEO_POSTER);title=code==SET_VIDEO_FILE?"Choose video wallpaper":"Choose video poster";}
 else if(code==SET_CAPTURE_DIRECTORY){current=cfg_screenshot_directory();title="Choose screenshots folder";}
 else if(code==SET_RUNNER_FILE_ROOT){current=cfg_runner_file_root();title="Choose Quick Run file search folder";}
 else if(code==76){current=g_strdup(s->settings_place_path);title="Choose local directory";}
 else if(code==77){current=g_strdup(s->settings_place_icon);title="Choose shortcut icon";}
 else if(code>=200&&code<200+semantic_icons_count())title="Choose a custom PNG mask";
 else if(code==300){title="Choose reviewed plugin manifest.json";}
 else if(code==392){title="Choose Google desktop OAuth client JSON";}
 s->settings_chooser=native?file_chooser_begin_native(kind,current&&g_path_is_absolute(current)?current:NULL,title,""):file_chooser_begin(kind,current&&g_path_is_absolute(current)?current:NULL,title,"");g_free(current);
 if(!s->settings_chooser){snprintf(s->notice,sizeof s->notice,"File chooser unavailable. Type the path or change chooser preference.");s->pending|=REDRAW;return false;}
 google_present_invalidate(s);s->google_chooser_revision=code==392?google_settings_ui_revision(s->google_settings):0;s->settings_chooser_code=code;s->settings_chooser_page=settings_page(s);s->settings_chooser_place_revision=s->settings_place_revision;
 g_strlcpy(s->settings_chooser_output,cfg_video_selected(),sizeof s->settings_chooser_output);s->notice[0]=0;s->setting_edit=0;setting_cancel_dropdown(s);s->pending|=REDRAW;return true;
}
static int settings_picker_finish(struct host*s){
 if(!s->settings_chooser||!file_chooser_state)return 0;int state=file_chooser_state(s->settings_chooser);
 if(state==1)return 0;int code=s->settings_chooser_code,rc=-1;
 const char*path=state==2?file_chooser_path(s->settings_chooser):NULL;
 if(state==2&&path&&strlen(path)<=4095&&g_path_is_absolute(path)&&g_utf8_validate(path,-1,NULL)&&settings_page(s)==s->settings_chooser_page){
   if(code==300&&s->settings_tab==SG_PLUGINS&&s->plugin_settings){plugin_settings_selected(s->plugin_settings,path);rc=0;}
   else if(code==392&&s->display&&s->google_chooser_revision==google_settings_ui_revision(s->google_settings))rc=google_settings_ui_choose(s->google_settings,path);
   else if(code==SET_PROFILE_AVATAR){rc=profile_avatar_begin(s,path);}
   else if(code==SET_BG)rc=cfg_set_background_path(path);
   else if(code==SET_WALLPAPER)rc=cfg_set_wallpaper_path(path);
   else if(code>=200&&code<200+semantic_icons_count()&&s->settings_tab==SG_ICONS){rc=semantic_live_import(semantic_icons_role(code-200),path)?0:-1;if(!rc)config_revision++;}
   else if(code==SET_CAPTURE_DIRECTORY&&g_file_test(path,G_FILE_TEST_IS_DIR))rc=cfg_set_screenshot_directory(path);
   else if(code==SET_RUNNER_FILE_ROOT){rc=cfg_set_runner_file_root(path);if(!rc)config_revision++;}
   else if((code==SET_VIDEO_FILE||code==SET_VIDEO_POSTER)&&!strcmp(s->settings_chooser_output,cfg_video_selected()))rc=cfg_video_set_path(s->settings_chooser_output,code==SET_VIDEO_POSTER,path);
   else if((code==76||code==77)&&s->settings_place_form&&s->settings_chooser_place_revision==s->settings_place_revision){
     char*buf=code==76?s->settings_place_path:s->settings_place_icon;
     size_t cap=code==76?sizeof s->settings_place_path:sizeof s->settings_place_icon;
     if(strlen(path)<cap&&(code!=76||g_file_test(path,G_FILE_TEST_IS_DIR))){g_strlcpy(buf,path,cap);rc=0;}
   }
 }
 file_chooser_free(s->settings_chooser);s->settings_chooser=NULL;s->settings_native_down=false;paste_cancel(s);
 if(state==2&&rc)snprintf(s->notice,sizeof s->notice,"%s",code==SET_PROFILE_AVATAR?"Choose local PNG/JPEG/GIF/MP4/WebM (≤8 MiB); animation needs FFmpeg.":"Selection not applied: invalid path, unsupported image, or setting changed.");
 else if(code==SET_PROFILE_AVATAR&&s->avatar_job)snprintf(s->notice,sizeof s->notice,"Importing avatar…");
 else if(state==4||state==5)snprintf(s->notice,sizeof s->notice,"File chooser unavailable or failed. You can type a path or change chooser preference.");
 else s->notice[0]=0;
 s->pending|=REDRAW;return 1;
}
static int settings_icon_action(struct host*s,int action){
 if(action>=SEMANTIC_SETTINGS_IMPORT_BASE){settings_picker_begin(s,200+action-SEMANTIC_SETTINGS_IMPORT_BASE);return 1;}
 if(action==SEMANTIC_SETTINGS_CHANGED){config_revision++;s->notice[0]=0;return 1;}
 if(action==SEMANTIC_SETTINGS_FAILED){snprintf(s->notice,sizeof s->notice,"Could not save icon settings.");return 1;}
 return action==SEMANTIC_SETTINGS_REDRAW;
}
static int settings_group(struct host*s){int g=settings_group_for_page(settings_page(s));return g<0?SG_PANEL_GROUP:g;}
static bool settings_searching(struct host*s){return s->settings_search_focus||s->query[0];}
/* Search policy lives in Blood. Native only exposes casefolded metadata and
 * commits matched stable IDs against the exact query snapshot. */
static int settings_search_refresh(struct host*s){
 return !strcmp(s->settings_search_cache,s->query)?s->settings_match_count:0;
}
int32_t sangui_shm_settings_search_record_count(void){return (int32_t)G_N_ELEMENTS(sg_items);}
int32_t sangui_shm_settings_search_record(int32_t i,uint8_t*out,uint64_t cap){
 if(i<0||i>=(int)G_N_ELEMENTS(sg_items)||!out||!cap)return 0;
 const struct sg_item*e=&sg_items[i];int group=settings_group_for_page(e->page);
 /* Keep the former Panel & Displays search alias: existing stable IDs and queries remain intact. */
 const char*search_group=group==SG_PANEL_GROUP?"Panel & Displays":sg_groups[group].name;
 char*all=g_strdup_printf("%s %s %s %s",e->label,e->keywords,sg_pages[e->page].title,search_group);
 char*fold=g_utf8_casefold(all,-1),*label=g_utf8_casefold(e->label,-1);g_free(all);
 size_t n=strlen(label)+1,m=strlen(fold);
 int result=0;if(n+m<=cap){memcpy(out,label,n);memcpy(out+n,fold,m);result=(int)(n+m);}
 g_free(fold);g_free(label);return result;
}
int32_t sangui_shm_settings_search_query(uint64_t h,uint8_t*out,uint64_t cap){
 struct host*s=host(h);if(!s||s->mode!=3||!out||!cap||!strcmp(s->settings_search_cache,s->query))return -1;
 g_strlcpy(s->settings_search_pending,s->query,sizeof s->settings_search_pending);
 if(!g_utf8_validate(s->query,-1,NULL))return 0;
 char*q=g_utf8_casefold(s->query,-1);g_strstrip(q);size_t n=strlen(q);
 int result=0;if(n<=cap){memcpy(out,q,n);result=(int)n;}g_free(q);return result;
}
int32_t sangui_shm_settings_search_commit(uint64_t h,const int32_t*ids,uint64_t n){
 struct host*s=host(h);if(!s||s->mode!=3||strcmp(s->settings_search_pending,s->query)||n>G_N_ELEMENTS(s->settings_matches)||(n&&!ids))return 0;
 for(size_t i=0;i<n;i++){if(ids[i]<0||ids[i]>=(int)G_N_ELEMENTS(sg_items))return 0;for(size_t j=0;j<i;j++)if(ids[j]==ids[i])return 0;}
 if(n)memcpy(s->settings_matches,ids,n*sizeof *ids);s->settings_match_count=(int)n;
 g_strlcpy(s->settings_search_cache,s->query,sizeof s->settings_search_cache);return 1;
}
int32_t sangui_shm_settings_search_result(uint64_t h,int32_t*out,uint64_t cap){
 struct host*s=host(h);int n=s?settings_search_refresh(s):0;n=MIN(n,(int)cap);
 if(n&&out)memcpy(out,s->settings_matches,n*sizeof *out);return n;
}
static bool settings_places_available(void){
 return cfg_start_places_enabled&&cfg_start_places_ids&&cfg_start_place_label&&cfg_start_place_path&&cfg_start_place_icon&&
    cfg_start_places_set_enabled&&cfg_start_places_set_ids&&cfg_start_place_set&&cfg_start_place_remove;
}
static int settings_places_visible(struct host*s){return sangui_shm_host_places_visible(s->height);}
static int settings_places_viewport(struct host*s){return MAX(0,s->height-270);}
static int settings_places_content(struct host*s){return MAX(0,s->settings_place_count*50-4);}
static void settings_places_tick(struct host*s){
 int content=settings_places_content(s),viewport=settings_places_viewport(s);s->settings_place_target=sangui_shm_list_scroll_clamp(s->settings_place_target,content,viewport);
 if(cfg_animation_scheme()>=2||!cfg_animation_enabled(MOTION_HOVER)){s->settings_place_px=s->settings_place_target;s->settings_place_active=false;}
 else if(s->settings_place_active){s->settings_place_px=sangui_shm_list_scroll_sample(s->settings_place_from,s->settings_place_target,millis()-s->settings_place_at,cfg_animation_effective_ms(MOTION_HOVER),content,viewport);s->settings_place_active=s->settings_place_px!=s->settings_place_target;}
 s->settings_place_px=sangui_shm_list_scroll_clamp(s->settings_place_px,content,viewport);
}
static void settings_places_delta(struct host*s,double delta,bool direct){
 s->pending&=~CLICK;
 if(!delta)return;settings_scroll_cancel_press(s);settings_places_tick(s);direct=direct||cfg_animation_scheme()>=2||!cfg_animation_enabled(MOTION_HOVER);
 s->settings_place_from=s->settings_place_px;s->settings_place_target=sangui_shm_list_scroll_target(s->settings_place_px,s->settings_place_target,CLAMP(delta,-480.,480.),settings_places_content(s),settings_places_viewport(s),direct);s->settings_place_at=millis();s->settings_place_active=!direct&&s->settings_place_px!=s->settings_place_target;
 if(!s->settings_place_active)s->settings_place_px=s->settings_place_target;s->pending|=REDRAW;
}
static void settings_places_reveal(struct host*s){
 int index=s->selected-3;if(index<0){if(s->selected<=2){s->settings_place_px=s->settings_place_from=s->settings_place_target=0;s->settings_place_active=false;s->pending|=REDRAW;}return;}
 double px=sangui_shm_list_scroll_reveal(s->settings_place_px,index*50,index*50+46,settings_places_content(s),settings_places_viewport(s));
 s->settings_place_px=s->settings_place_from=s->settings_place_target=px;s->settings_place_active=false;s->pending|=REDRAW;
}
static bool settings_places_selected_visible(struct host*s){int index=s->selected-3;return index<0||(index*50>=s->settings_place_painted&&index*50+46<=s->settings_place_painted+settings_places_viewport(s));}
static void settings_places_stop(struct host*s){s->settings_place_px=s->settings_place_from=s->settings_place_target=s->settings_place_painted;s->settings_place_active=false;}
static bool settings_place_is_custom(const char*id){return id&&g_str_has_prefix(id,"custom-");}
static void settings_places_snapshot(struct host*s){
 s->settings_place_count=0;if(!settings_places_available())return;
 char**v=cfg_start_places_ids();for(int i=0;v&&v[i]&&i<12;i++){
   g_strlcpy(s->settings_place_ids[i],v[i],sizeof s->settings_place_ids[i]);s->settings_place_count++;
 }g_strfreev(v);s->settings_place_scroll=CLAMP(s->settings_place_scroll,0,MAX(0,s->settings_place_count-settings_places_visible(s)));s->selected=CLAMP(s->selected,0,2+s->settings_place_count);settings_places_tick(s);
}
static int settings_place_hit(struct host*s,int x,int y){
 if(!settings_places_available()||s->settings_tab!=SG_PLACES)return -1;
 uint32_t custom=0;for(int i=0;i<s->settings_place_count&&i<12;i++)if(settings_place_is_custom(s->settings_place_ids[i]))custom|=1u<<i;
 return sangui_shm_host_places_pixel_hit(s->height,s->settings_place_form,s->settings_place_count,s->settings_place_painted,custom,x-settings_origin(s),y);
}
static bool settings_content_hidden(struct host*s){return s->settings_group_menu||settings_searching(s)||settings_picker_native(s);}
static bool settings_present_matches(struct host*s,int page){return s->settings_present_valid&&s->mode==3&&s->settings_tab==page&&s->settings_present_page==page&&s->settings_present_w==s->width&&s->settings_present_h==s->height&&s->settings_present_scale==s->scale&&!settings_content_hidden(s);}
static bool google_page_presented(struct host*s,bool keyboard){
 return s->google_presented_valid&&s->mode==3&&s->settings_tab==SG_GOOGLE_CALENDAR&&!settings_content_hidden(s)&&!s->settings_nav_frames&&s->google_presented_revision==google_settings_ui_revision(s->google_settings)&&s->google_presented_w==s->width&&s->google_presented_h==s->height&&s->google_presented_scale==s->scale&&s->google_presented_dropdown==s->setting_dropdown&&(!keyboard||s->google_presented_selected==s->selected);
}
static bool google_dropdown_presented(struct host*s,int pick,bool keyboard){
 if(!google_page_presented(s,false)||s->setting_dropdown_scroll_active||s->dropdown_motion.active||s->google_presented_scroll!=s->setting_dropdown_scroll_painted||pick<0)return false;
 if(keyboard)return s->google_presented_option==pick&&s->setting_dropdown_selected==pick;
 return s->google_pressed_revision==s->google_presented_revision&&s->google_pressed_scroll==s->google_presented_scroll&&s->settings_pressed_page==SG_GOOGLE_CALENDAR&&s->settings_pressed==21000+pick;
}
static bool games_capable(struct host*s){
 const char *hypr=getenv("HYPRLAND_INSTANCE_SIGNATURE"),*niri=getenv("NIRI_SOCKET"),*mango=getenv("MANGO_INSTANCE_SIGNATURE");
 return s->display&&hypr&&*hypr&&(!niri||!*niri)&&(!mango||!*mango)&&!getenv("WAYLAND_SOCKET");
}
static int games_current(void){char*root=g_build_filename(g_get_user_config_dir(),"sangui",NULL);int state=games_export_status(root);g_free(root);return state;}
static void settings_mark_presented(struct host*s){
 bool same_game=settings_present_matches(s,SG_GAMING)&&s->games_draw_state==s->games_present_state&&s->games_draw_capable==s->games_present_capable&&s->selected==s->games_present_selected;
 s->google_presented_valid=s->mode==3&&s->settings_tab==SG_GOOGLE_CALENDAR&&s->settings_drawn&&!settings_content_hidden(s)&&s->google_settings&&(!s->setting_dropdown||s->setting_dropdown_painted==s->setting_dropdown);
 if(s->google_presented_valid){s->google_presented_revision=google_settings_ui_revision(s->google_settings);s->google_presented_w=s->width;s->google_presented_h=s->height;s->google_presented_scale=s->scale;s->google_presented_selected=s->selected;s->google_presented_dropdown=s->setting_dropdown;s->google_presented_option=s->setting_dropdown_selected;s->google_presented_scroll=s->setting_dropdown_scroll_painted;}

 s->settings_present_valid=s->mode==3&&s->settings_drawn&&!settings_content_hidden(s)&&!s->setting_dropdown;
 if(!s->settings_present_valid){s->games_pressed_generation=s->games_key_generation=0;plugin_settings_invalidate(s->plugin_settings);return;}
 if(s->settings_tab==SG_GAMING&&(!same_game||!s->games_generation)){if(!++s->games_generation)++s->games_generation;}
 s->games_present_state=s->games_draw_state;s->games_present_capable=s->games_draw_capable;s->games_present_selected=s->selected;
 s->settings_present_page=s->settings_tab;s->settings_present_w=s->width;s->settings_present_h=s->height;s->settings_present_scale=s->scale;
 s->prefs_present_revision=s->prefs.revision;s->prefs_present_selected=s->prefs.selected;s->prefs_present_offset=s->prefs_scroll_painted;
 s->places_present_revision=config_revision;s->places_present_selected=s->selected;s->places_present_form=s->settings_place_form;s->places_present_offset=s->settings_place_painted;
 s->update_presented_revision=s->update_draw_revision==updates_revision()?s->update_draw_revision:0;
 if(s->settings_tab==SG_PLUGINS)plugin_settings_present(s->plugin_settings,s->height);else plugin_settings_invalidate(s->plugin_settings);
}
static bool settings_places_presented(struct host*s,bool keyboard){return settings_present_matches(s,SG_PLACES)&&s->places_present_revision==config_revision&&s->places_present_form==s->settings_place_form&&s->places_present_offset==s->settings_place_painted&&(!keyboard||s->places_present_selected==s->selected);}
static bool settings_prefs_presented(struct host*s,bool keyboard){return settings_present_matches(s,s->settings_tab)&&s->prefs_present_revision==s->prefs.revision&&s->prefs_present_offset==s->prefs_scroll_painted&&(!keyboard||s->prefs_present_selected==s->prefs.selected);}
static int settings_update_target(struct host*s,int x,int y){return settings_present_matches(s,SG_UPDATES)&&s->update_presented_revision==updates_revision()?sangui_shm_host_update_target(x-settings_origin(s),y):0;}
static bool google_write_active;
void sangui_shm_google_write_active(int32_t active){google_write_active=active!=0;}
static bool settings_restart_blocked(struct host*s){return google_write_active||s->embedded_guard_owner||sangui_shm_display_edit_pending()||input_edit_apply_pending()||recording_sessions||plugin_settings_pending(s->plugin_settings)||plugin_panel_pending();}
static void settings_update_request(struct host*s,int action){
 if(action==4&&settings_restart_blocked(s)){g_strlcpy(s->notice,google_write_active?"Wait for the Google update to finish before restarting.":"Finish the active operation before restarting.",sizeof s->notice);s->pending|=REDRAW;return;}
 if(sangui_shm_host_update_action(action,s->update_presented_revision))s->settings_present_valid=false;
}

extern int32_t sangui_shm_workspace_ui_target(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t);
extern int32_t sangui_shm_workspace_ui_scroll(int32_t,int32_t,int32_t,int32_t,int32_t);
extern int32_t sangui_shm_cfg_workspace_meta(const uint8_t*,uint64_t,int32_t,int32_t*,uint64_t);
extern void sangui_shm_workspace_ui_paint(uint64_t,const uint8_t*,uint64_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t);
static bool workspace_page(struct host*s){return s->mode==3&&s->settings_tab==SG_WORKSPACE_PROFILES&&!settings_content_hidden(s);}
static bool workspace_geometry_matches(struct host*s){return s->workspace_w==s->width&&s->workspace_h==s->height&&s->workspace_scale==s->scale;}
static bool workspace_presentation_matches(struct host*s){return workspace_page(s)&&s->width>=600&&s->height>=430&&s->workspace_valid&&s->workspace_presented&&workspace_geometry_matches(s)&&s->workspace_scroll==s->workspace_painted_scroll&&s->workspace_selected==s->workspace_painted_selected;}
static bool workspace_painted_current(struct host*s){if(!workspace_presentation_matches(s))return false;char*now=cfg_workspace_state();bool same=s->workspace_painted&&!strcmp(s->workspace_painted,now);g_free(now);return same;}
static int workspace_target_at(struct host*s,int x,int y){if(!workspace_presentation_matches(s))return 0;return sangui_shm_workspace_ui_target(600,s->workspace_h,s->workspace_meta[0],s->workspace_painted_scroll,s->workspace_meta[2],s->workspace_meta[1],x-settings_origin(s),y);}
static bool workspace_scroll_body(struct host*s){int x=s->px-settings_origin(s);return workspace_page(s)&&s->workspace_valid&&workspace_geometry_matches(s)&&x>=20&&x<206&&s->py>=188&&s->py<s->height-86;}
static int workspace_scroll_duration(void){return cfg_animation_scheme()<2&&cfg_animation_enabled(MOTION_HOVER)?cfg_animation_effective_ms(MOTION_HOVER):0;}
static void workspace_scroll_tick(struct host*s,int count,uint64_t now){
 int content=MAX(0,count*44-4),viewport=MAX(0,s->height-188-86);double pixel=sangui_shm_list_scroll_clamp(s->workspace_scroll_position,content,viewport);
 s->workspace_scroll_target=sangui_shm_list_scroll_clamp(s->workspace_scroll_target,content,viewport);
 if(s->workspace_scroll_active){int duration=workspace_scroll_duration();uint64_t age=now>=s->workspace_scroll_started?now-s->workspace_scroll_started:0;pixel=sangui_shm_list_scroll_sample(s->workspace_scroll_from,s->workspace_scroll_target,age,duration,content,viewport);if(!duration||age>=(uint64_t)duration){pixel=s->workspace_scroll_target;s->workspace_scroll_active=false;}}
 s->workspace_scroll_position=pixel;int offset=(int)lround(pixel);if(offset!=s->workspace_scroll){workspace_invalidate(s);s->workspace_scroll=offset;}
}
static void workspace_scroll_to(struct host*s,double axis,uint64_t now,bool direct){
 if(!s->workspace_valid||!workspace_geometry_matches(s)||!axis)return;
 int count=s->workspace_meta[0],content=MAX(0,count*44-4),viewport=MAX(0,s->height-188-86);if(content<=viewport||!viewport)return;
 if(direct&&s->workspace_scroll_active)workspace_scroll_freeze(s);else if(!direct)workspace_scroll_tick(s,count,now);
 double base=s->workspace_scroll_active?s->workspace_scroll_target:s->workspace_scroll_position;double target=sangui_shm_list_scroll_target(s->workspace_scroll_position,base,direct?CLAMP(axis,-2048.,2048.):CLAMP(axis*3.,-144.,144.),content,viewport,direct);
 if(fabs(target-base)<.001)return;
 workspace_invalidate(s);settings_scroll_cancel_press(s);s->workspace_scroll_from=s->workspace_scroll_position;s->workspace_scroll_target=target;s->workspace_scroll_started=now;s->workspace_scroll_active=!direct&&workspace_scroll_duration()>0;
 if(!s->workspace_scroll_active){s->workspace_scroll_position=target;s->workspace_scroll=(int)lround(target);}s->pending|=REDRAW;
}
static void workspace_draw(struct host*s,uint64_t h,int actual_width){
 char*raw=cfg_workspace_state();int32_t meta[19]={0};bool valid=strlen(raw)<=524288&&g_utf8_validate(raw,-1,NULL)&&sangui_shm_cfg_workspace_meta((const uint8_t*)raw,strlen(raw),s->workspace_selected,meta,G_N_ELEMENTS(meta));
 if(!valid){memset(meta,0,sizeof meta);workspace_scroll_freeze(s);}workspace_scroll_tick(s,meta[0],millis());int scroll=sangui_shm_workspace_ui_scroll(600,s->height,meta[0],s->workspace_scroll,0);
 if(g_strcmp0(s->workspace_painted,raw)||scroll!=s->workspace_painted_scroll||s->workspace_painted_selected!=s->workspace_selected||s->workspace_w!=actual_width||s->workspace_h!=s->height||s->workspace_scale!=s->scale||s->workspace_valid!=valid)workspace_invalidate(s);
 s->workspace_valid=valid;s->workspace_presented=false;s->workspace_drawn=true;s->workspace_w=actual_width;s->workspace_h=s->height;s->workspace_scale=s->scale;
 g_free(s->workspace_painted);s->workspace_painted=raw;s->workspace_painted_scroll=s->workspace_scroll=scroll;s->workspace_painted_selected=s->workspace_selected;memcpy(s->workspace_meta,meta,sizeof meta);
 sangui_shm_workspace_ui_paint(h,(const uint8_t*)raw,strlen(raw),600,s->height,scroll,meta[2],s->px,s->py);
}
static void workspace_present(struct host*s){if(s->workspace_drawn&&workspace_page(s)&&s->width>=600&&s->height>=430&&s->workspace_valid&&workspace_geometry_matches(s))s->workspace_presented=true;else {workspace_scroll_freeze(s);if(s->workspace_presented||s->workspace_action||s->workspace_authorized)workspace_invalidate(s);}s->workspace_drawn=false;}
static int workspace_choice(struct host*s,int target){
 if(!workspace_painted_current(s))return 0;
 if(target>=101&&target<101+s->workspace_meta[0]){int selected=s->workspace_meta[target-101+3];if(selected!=s->workspace_selected){workspace_invalidate(s);s->workspace_selected=selected;}s->notice[0]=0;s->pending|=REDRAW;return 0;}
 if(target==1||target==3||target==5||(target>=6&&target<=8)){
   if(s->workspace_action||s->workspace_authorized)return 0;if((target==1||target==3)&&(!s->workspace_meta[2]||s->workspace_selected!=s->workspace_painted_selected))return 0;
   s->workspace_action=target;s->workspace_target=s->workspace_selected;s->workspace_action_generation=s->workspace_generation;s->pending|=REDRAW;
 }return 0;
}
static int workspace_key(struct host*s,int keycode){if(!workspace_painted_current(s))return 0;workspace_scroll_freeze(s);int selected=s->workspace_meta[2];if(keycode==1)return selected&&selected!=s->workspace_meta[1]?workspace_choice(s,1):0;if(keycode==2||keycode==3){int next=CLAMP(selected+(keycode==2?-1:1),1,MAX(1,s->workspace_meta[0]));if(next<=s->workspace_meta[0]&&next!=selected){workspace_invalidate(s);s->workspace_selected=s->workspace_meta[next+2];s->notice[0]=0;int top=(next-1)*44,viewport=MAX(0,s->height-188-86);if(top<s->workspace_scroll)s->workspace_scroll=top;else if(top+40>s->workspace_scroll+viewport)s->workspace_scroll=top+40-viewport;workspace_scroll_freeze(s);s->pending|=REDRAW;}}return 0;}
int32_t sangui_shm_workspace_intent(uint64_t h,int32_t*out,uint64_t n){struct host*s=host(h);if(!s||!out||n<2||!s->workspace_action||s->workspace_authorized)return 0;if(s->workspace_action_generation!=s->workspace_generation||!workspace_painted_current(s)){workspace_invalidate(s);return 0;}out[0]=s->workspace_action;out[1]=s->workspace_target;s->workspace_authorized=true;return 1;}
int32_t sangui_shm_workspace_execute(uint64_t h,int32_t action,int32_t id,int32_t dnd,int32_t*out,uint64_t n){struct host*s=host(h);if(!s||!out||n<2)return -1;bool authorized=s->workspace_authorized&&s->workspace_action==action&&s->workspace_target==id&&s->workspace_action_generation==s->workspace_generation&&workspace_painted_current(s);workspace_scroll_freeze(s);workspace_invalidate(s);if(!authorized){s->pending|=REDRAW;return -1;}int rc=cfg_workspace_action(action,id,dnd,out);if(rc>0){s->workspace_selected=out[0];g_strlcpy(s->notice,rc==2?"Profile applied":"Profile saved or selected",sizeof s->notice);if(rc==2)config_revision++;}else g_strlcpy(s->notice,"Profile not applied · check config, layout or wallpaper",sizeof s->notice);s->pending|=REDRAW;return rc;}


static void embedded_input_mark_painted(struct host*s){s->input_painted_valid=s->mode==3&&s->settings_tab==SG_INPUT&&!settings_content_hidden(s);if(s->input_painted_valid){memcpy(s->input_painted,s->embedded_input,sizeof s->input_painted);s->input_painted_w=s->width;s->input_painted_h=s->height;}}
static int plugin_scroll_duration(struct host*s){return s->display&&cfg_animation_enabled(MOTION_HOVER)&&cfg_animation_scheme()<2?cfg_animation_effective_ms(MOTION_HOVER):0;}
static void plugin_scroll_delta(struct host*s,double delta,bool direct){
 if(!delta)return;settings_scroll_cancel_press(s);s->pending&=~CLICK;
 if(plugin_settings_scroll(s->plugin_settings,s->height,delta,millis(),plugin_scroll_duration(s),direct))s->pending|=REDRAW;
}

static void embedded_display_mark_painted(struct host*s){
 s->embedded_painted_valid=s->mode==3&&s->settings_tab==SG_PHYSICAL_DISPLAYS&&!settings_content_hidden(s);
 if(s->embedded_painted_valid){memcpy(s->embedded_painted,s->embedded_display,sizeof s->embedded_painted);s->embedded_painted_w=s->width;s->embedded_painted_h=s->height;}
}
static bool device_settings_active(struct host*s){return s&&s->mode==3&&s->settings_tab>=SG_NETWORK&&s->settings_tab<=SG_POWER&&!settings_content_hidden(s);}
static bool device_body_at(struct host*s,int x,int y){int origin=settings_origin(s);return device_settings_active(s)&&x>=origin+20&&x<MIN(origin+580,s->width-20)&&y>=128&&y<s->height-48;}

static int settings_search_visible(struct host*s){return sangui_shm_host_search_visible(s->height);}
static int settings_search_rect(struct host*s,int*x,int*y,int*w,int*h){int32_t r[4]={0};sangui_shm_host_search_rect(s->width,r,4);*x=r[0];*y=r[1];*w=r[2];*h=r[3];return *w>0;}
/* 20000 group selector, 20100.. groups, 20200.. pages, 20300 search,
 * 20400.. search results, 20500 close, 20600 advanced switch. */
static int settings_nav_hit(struct host*s,int x,int y){
 int group=settings_group(s);return sangui_shm_host_settings_nav(s->width,s->height,settings_page(s),settings_group_count(),s->settings_group_menu,settings_searching(s),settings_search_refresh(s),s->settings_search_scroll,sg_groups[group].pages,settings_group_page_count(group),x,y);
}
static int settings_body_row(struct host*s,int y){return sangui_shm_host_settings_body(settings_page(s),s->settings_advanced,y);}
static bool setting_advanced_row(struct host*s,int row){return sangui_shm_host_settings_advanced(settings_page(s),row)!=0;}
static int settings_rows(struct host*s){return sangui_shm_host_settings_rows(settings_page(s),s->height);}
static int wallpaper_preview_height(struct host*s){return sangui_shm_host_wallpaper_height(s->height);}
static int settings_total(struct host*s){return sangui_shm_host_settings_total(settings_page(s),s->settings_advanced,cfg_plugin_count(),cfg_theme_count());}
static int widget_hit_at(struct host*s,int x,int y){
 if(x<settings_origin(s)+20||x>=settings_origin(s)+580||y<104||y>=s->height-36)return -1;
 for(int i=0;i<s->widget_hits_count;i++){struct widget_hit*r=&s->widget_hits[i];if(x>=r->x&&x<r->x+r->w&&y>=r->y&&y<r->y+r->h)return i;}return -1;
}
static size_t widget_hits_pack(const struct widget_hit*hits,int count,int32_t*out){
 int n=CLAMP(count,0,128);for(int i=0;i<n;i++){const struct widget_hit*r=&hits[i];int32_t*row=out+i*6;row[0]=r->id;row[1]=r->z;row[2]=r->x;row[3]=r->y;row[4]=r->w;row[5]=r->h;}return n*6;
}
int32_t sangui_shm_designer_library_count(void);
int32_t sangui_shm_designer_library_id(int32_t);
static void widget_metrics_update(struct host*s){int32_t counts[3]={0};for(int i=0;i<cfg_nmodules();i++){int z=cfg_zone(cfg_instance(i));if(z>=0&&z<3)counts[z]++;}sangui_shm_designer_metrics(counts,3,sangui_shm_designer_library_count(),s->height,s->widget_scroll_y,s->widget_metrics,5);s->widget_scroll_y=s->widget_metrics[4];}
static bool widget_visible(struct host*s,int x,int y){return x>=settings_origin(s)+20&&x<settings_origin(s)+580&&y>=104&&y<s->height-36;}
static int widget_zone_at(struct host*s,int x,int y){if(!widget_visible(s,x,y))return -1;x-=settings_origin(s);y+=s->widget_scroll_y;return y>=140&&y<140+s->widget_metrics[0]&&x>=20&&x<584?(x-20)/188:-1;}
static bool widget_heading_at(struct host*s,int x,int y){return widget_zone_at(s,x,y)>=0&&y+s->widget_scroll_y<164;}
static void widget_cancel_drag(struct host*s){if(s->pointer_pressed)s->widget_cancel_release=true;s->pressed_widget=0;s->widget_dragged=false;s->widget_zone=-1;s->pending|=REDRAW;}
static void widget_scroll_apply(struct host*s,double offset,bool request){
 widget_metrics_update(s);offset=CLAMP(offset,0,s->widget_metrics[3]);int previous=s->widget_scroll_y;
 s->widget_scroll_position=offset;s->widget_scroll_y=(int)lround(offset);widget_metrics_update(s);
 if(previous!=s->widget_scroll_y){int repaint=s->pending&REDRAW;widget_cancel_drag(s);s->widget_hits_count=s->widget_drag_count=s->setting_hit_count=0;s->pending&=~CLICK;if(!request&&!repaint)s->pending&=~REDRAW;}
}
static void widget_scroll_freeze(struct host*s){s->widget_scroll_active=false;s->widget_scroll_from=s->widget_scroll_target=s->widget_scroll_position=s->widget_scroll_y;}
static void widget_scroll_set(struct host*s,int y){widget_scroll_apply(s,y,true);s->widget_scroll_active=false;s->widget_scroll_from=s->widget_scroll_target=s->widget_scroll_position;}
static bool widget_scroll_motion(void){return cfg_animation_scheme()<2&&cfg_animation_enabled(MOTION_HOVER);}
static void widget_scroll_tick(struct host*s){
 widget_metrics_update(s);int max=s->widget_metrics[3];s->widget_scroll_position=CLAMP(s->widget_scroll_position,0,max);s->widget_scroll_target=CLAMP(s->widget_scroll_target,0,max);s->widget_scroll_from=CLAMP(s->widget_scroll_from,0,max);
 if(!s->widget_scroll_active)return;
 int duration=widget_scroll_motion()?cfg_animation_effective_ms(MOTION_HOVER):0;uint64_t now=millis(),age=now>=s->widget_scroll_started?now-s->widget_scroll_started:0;
 double offset=sangui_shm_list_scroll_sample(s->widget_scroll_from,s->widget_scroll_target,age,duration,max+MAX(180,s->height),MAX(180,s->height));
 if(!duration||age>=(uint64_t)duration||max==0){offset=s->widget_scroll_target;s->widget_scroll_active=false;}
 widget_scroll_apply(s,offset,false);
}
static void widget_scroll_input(struct host*s,double axis,bool direct){
 widget_metrics_update(s);double base=direct?s->widget_scroll_position:(s->widget_scroll_active?s->widget_scroll_target:s->widget_scroll_position);
 double target=CLAMP(base+(direct?axis:CLAMP(axis*3.,-144.,144.)),0,s->widget_metrics[3]);
 if(fabs(target-base)<.001&&!(direct&&s->widget_scroll_active))return;
 widget_cancel_drag(s);s->widget_hits_count=s->widget_drag_count=s->setting_hit_count=0;s->pending&=~CLICK;
 if(direct||!s->display||!widget_scroll_motion()||fabs(target-s->widget_scroll_position)<.001){
  widget_scroll_apply(s,target,true);s->widget_scroll_active=false;s->widget_scroll_from=s->widget_scroll_target=s->widget_scroll_position;
 }else{s->widget_scroll_from=s->widget_scroll_position;s->widget_scroll_target=target;s->widget_scroll_started=millis();s->widget_scroll_active=true;}
 s->pending|=REDRAW;
}
static void widget_scroll_reveal(struct host*s,int y,int height){widget_metrics_update(s);if(y-s->widget_scroll_y<108)widget_scroll_set(s,y-108);else if(y+height-s->widget_scroll_y>s->height-40)widget_scroll_set(s,y+height-s->height+40);}
static void widget_reveal_id(struct host*s,int id){widget_metrics_update(s);int index=0;if(id>=10000){int z=cfg_zone(id);for(int i=0;i<cfg_nmodules();i++){int candidate=cfg_instance(i);if(cfg_zone(candidate)!=z)continue;if(candidate==id){widget_scroll_reveal(s,164+(index/3)*46,42);return;}index++;}}else {int n=MIN(128,sangui_shm_designer_library_count());for(int i=0;i<n;i++)if(sangui_shm_designer_library_id(i)==id){widget_scroll_reveal(s,s->widget_metrics[1]+(i/5)*56,52);return;}}}


static int tray_panel_slot(struct host*s,int x,int y){
 if(y<0||y>=s->height)return -1;
 for(int i=0;i<s->module_count;i++)if(s->module_id[i]==M_TRAY&&x>=s->module_x[i]&&x<s->module_x[i]+s->module_w[i])
  return (x-s->module_x[i])/TRAY_SLOT;
 return -1;
}
static int overflow_cols(struct host*s){int n=(s->width-2*TRAY_PAD)/TRAY_CELL;return n>0?n:1;}
static int tray_menu_row_height(int i){return tray_menu_separator(i)?8:26;}
static int tray_menu_content(void){int content=0;for(int i=0;i<tray_menu_count();i++)content+=tray_menu_row_height(i);return content;}
static int tray_scroll_content(struct host*s){int cols=overflow_cols(s);return s->mode==4?tray_menu_content():((tray_group_count(1)+cols-1)/cols)*TRAY_CELL;}
static int tray_scroll_viewport(struct host*s){return MAX(0,s->height-(s->mode==4?12:2*TRAY_PAD));}
static int tray_scroll_duration(struct host*s){return s->display&&cfg_animation_enabled(MOTION_HOVER)&&cfg_animation_scheme()<2?cfg_animation_effective_ms(MOTION_HOVER):0;}
static void tray_scroll_reset(struct host*s){s->tray_scroll=s->tray_scroll_from=s->tray_scroll_target=s->tray_axis=0;s->tray_scroll_painted=0;s->tray_scroll_active=s->tray_scroll_valid=s->tray_menu_pressed=s->tray_drawn=false;s->tray_press_token=0;s->tray_click_pick=-1;s->pending&=~CLICK;}
static void tray_scroll_tick(struct host*s,uint64_t now,int duration){
 int content=tray_scroll_content(s),viewport=tray_scroll_viewport(s);s->tray_scroll=sangui_shm_list_scroll_clamp(s->tray_scroll,content,viewport);s->tray_scroll_target=sangui_shm_list_scroll_clamp(s->tray_scroll_target,content,viewport);
 if(s->tray_scroll_active){uint64_t age=now>=s->tray_scroll_started?now-s->tray_scroll_started:0;s->tray_scroll=sangui_shm_list_scroll_sample(s->tray_scroll_from,s->tray_scroll_target,age,duration,content,viewport);if(duration<=0||age>=(uint64_t)duration||s->tray_scroll==s->tray_scroll_target)s->tray_scroll_active=false;}
}
static void tray_scroll_cancel_click(struct host*s){s->tray_menu_pressed=false;s->tray_click_pick=-1;s->tray_press_token=0;s->tray_scroll_valid=false;s->pending&=~CLICK;s->pending|=REDRAW;}
static void tray_scroll_move(struct host*s,double delta,uint64_t now,int duration,bool direct){
 if(!delta)return;tray_scroll_tick(s,now,duration);int content=tray_scroll_content(s),viewport=tray_scroll_viewport(s);
 double next=sangui_shm_list_scroll_target(s->tray_scroll,s->tray_scroll_target,delta,content,viewport,direct||duration<=0);tray_scroll_cancel_click(s);s->tray_keyboard=false;
 if(direct||duration<=0){s->tray_scroll=s->tray_scroll_from=s->tray_scroll_target=next;s->tray_scroll_active=false;}
 else if(next!=s->tray_scroll_target){s->tray_scroll_from=s->tray_scroll;s->tray_scroll_target=next;s->tray_scroll_started=now;s->tray_scroll_active=next!=s->tray_scroll;}
 s->pending|=REDRAW;
}
static void tray_scroll_reveal(struct host*s,int start,int end){
 double next=sangui_shm_list_scroll_reveal(s->tray_scroll,start,end,tray_scroll_content(s),tray_scroll_viewport(s));tray_scroll_cancel_click(s);s->tray_scroll=s->tray_scroll_from=s->tray_scroll_target=next;s->tray_scroll_active=false;s->pending|=REDRAW;
}
static void tray_scroll_paint(struct host*s){
 tray_scroll_tick(s,millis(),tray_scroll_duration(s));s->tray_scroll_drawn=(int)lround(s->tray_scroll);s->tray_drawn_selected=s->selected;
 s->tray_drawn_generation=tray_menu_generation();s->tray_drawn_count=s->mode==4?tray_menu_count():tray_group_count(1);
 if(s->mode==6)for(int i=0;i<s->tray_drawn_count;i++)s->tray_drawn_tokens[i]=tray_token(1,i);s->tray_drawn=true;
}
static void tray_mark_presented(struct host*s){
 if(s->mode!=4&&s->mode!=6)return;
 s->tray_scroll_valid=s->tray_drawn;if(!s->tray_drawn)return;
 s->tray_scroll_painted=s->tray_scroll_drawn;s->tray_presented_selected=s->tray_drawn_selected;s->tray_presented_generation=s->tray_drawn_generation;s->tray_presented_count=s->tray_drawn_count;
 s->tray_presented_w=s->width;s->tray_presented_h=s->height;s->tray_presented_scale=s->scale;
 memcpy(s->tray_presented_tokens,s->tray_drawn_tokens,sizeof s->tray_presented_tokens);
}
static bool tray_presented_current(struct host*s){
 if(!s->tray_scroll_valid||s->tray_scroll_active||s->tray_presented_w!=s->width||s->tray_presented_h!=s->height||s->tray_presented_scale!=s->scale)return false;
 if(s->mode==4)return s->tray_presented_generation==tray_menu_generation()&&s->tray_presented_count==tray_menu_count();
 if(s->tray_presented_count!=tray_group_count(1))return false;
 for(int i=0;i<s->tray_presented_count;i++)if(s->tray_presented_tokens[i]!=tray_token(1,i))return false;
 return true;
}
static bool tray_keyboard_current(struct host*s){
 if(!tray_presented_current(s)||s->selected!=s->tray_presented_selected||s->selected<0||s->selected>=s->tray_presented_count)return false;
 int top=0,height=TRAY_CELL;if(s->mode==4){for(int i=0;i<s->selected;i++)top+=tray_menu_row_height(i);height=tray_menu_row_height(s->selected);}else top=(s->selected/overflow_cols(s))*TRAY_CELL;
 return top>=s->tray_scroll_painted&&top+height<=s->tray_scroll_painted+tray_scroll_viewport(s);
}

static int overflow_slot_at(struct host*s,int x,int y,int offset){
 int cols=overflow_cols(s);
 if(x<TRAY_PAD||x>=TRAY_PAD+cols*TRAY_CELL||y<TRAY_PAD||y>=s->height-TRAY_PAD)return -1;
 return (y-TRAY_PAD+offset)/TRAY_CELL*cols+(x-TRAY_PAD)/TRAY_CELL;
}
static int overflow_slot(struct host*s,int x,int y){return overflow_slot_at(s,x,y,s->tray_scroll_painted);}
static int tray_menu_pick(struct host*s,int x,int y){
 if(x<6||x>=s->width-6||y<6||y>=s->height-6)return -1;
 int n=tray_menu_count(),yy=6-s->tray_scroll_painted;
 for(int i=0;i<n;i++){
   int h=tray_menu_row_height(i);if(y>=yy&&y<yy+h)return tray_menu_separator(i)||!tray_menu_enabled(i)?-1:i;
   yy+=h;if(yy>s->height-6)break;
 }return -1;
}
static struct setting_hit*setting_hit_at(struct host*s,int x,int y){
 for(int i=s->setting_hit_count-1;i>=0;i--){struct setting_hit*r=&s->setting_hits[i];if(x>=r->x&&x<r->x+r->w&&y>=r->y&&y<r->y+r->h)return r;}return NULL;
}
static struct setting_hit*setting_by_code(struct host*s,int code){
 for(int i=0;i<s->setting_hit_count;i++)if(s->setting_hits[i].code==code)return &s->setting_hits[i];return NULL;
}
static struct setting_hit*setting_by_row(struct host*s,int row){
 for(int i=0;i<s->setting_hit_count;i++)if(s->setting_hits[i].row==row)return &s->setting_hits[i];return NULL;
}
static int slider_width(const struct setting_hit*r){return MAX(1,r->w-72);}
static void slider_update(struct host*s,int x){
 struct setting_hit*r=setting_by_code(s,s->opacity_drag);if(!r)return;
 int w=slider_width(r),v=65+(CLAMP(x-r->x-8,0,w)*35+w/2)/w;
 if(setting_value(r->code,s->widget_selected)!=v){setting_write(r->code,s->widget_selected,v,0);s->setting_visual=true;s->pending|=REDRAW;}
}
static void slider_cancel(struct host*s){
 embedded_input_drag_cancel(s);
 if(s->opacity_drag){setting_write(s->opacity_drag,s->widget_selected,s->opacity_original,0);s->setting_visual=true;s->opacity_drag=0;s->pending|=REDRAW;}
}
static int clock_settings_target(struct host*s){
 if(!s->clock_target_set){int first=cfg_clock_target_id(1);s->clock_target=first>0?first:0;s->clock_target_set=true;}
 if(s->clock_target&&cfg_clock_target_index(s->clock_target)==0)s->clock_target=0;
 return s->clock_target;
}
static int setting_widget(struct host*s,int code){return code>=SET_CLOCK_TARGET&&code<=SET_CLOCK_RESET?clock_settings_target(s):s->widget_selected;}
static bool setting_enabled(int code){
 if(code==SET_NIGHT_TEMP)return cfg_night_value(0)>0;
 if(code==SET_NIGHT_START||code==SET_NIGHT_END)return cfg_night_value(0)==2;
 if(code==SET_WEATHER_NETWORK||code==SET_WEATHER_UNITS||code==SET_WEATHER_DAYS)return cfg_weather_installed();
 if(code==SET_WEATHER_CITY)return cfg_weather_installed()&&cfg_weather_flag(0)&&sangui_shm_weather_fetch_available();
 if(code==SET_WEATHER_CLEAR)return cfg_weather_confirmed();
 if(code==SET_DESKTOP_EDIT&&!cfg_desktop_flag(0))return false;
 if(code>=SET_VIDEO_OUTPUT&&code<=SET_VIDEO_RETRY&&!cfg_video_output_count())return false;
 if((code==SET_LOCK_DIM||code==SET_LOCK_BLUR)&&cfg_lock_setting(3))return false;
 if(code==SET_LOCK_DURATION&&!cfg_lock_setting(6))return false;
 if(code==SET_LOCK_IDLE_DELAY&&(!cfg_lock_setting(10)||!cfg_lock_setting(0)))return false;
 return true;
}
static int host_setting_value(struct host*s,int code){return code>=390&&code<=398?google_settings_ui_value(s->google_settings,code):setting_value(code,setting_widget(s,code));}
static bool setting_enabled_at(struct host*s,int code){
 if(code==SET_GAMES_ENABLE||code==SET_GAMES_DISABLE)return s->settings_tab==SG_GAMING&&s->games_draw_capable&&(code==SET_GAMES_ENABLE?(s->games_draw_state==GAMES_ABSENT||s->games_draw_state==GAMES_DISABLED):s->games_draw_state==GAMES_ENABLED);
 if(code>=390&&code<=398)return google_settings_ui_enabled(s->google_settings,code);
 if(code==SET_CLOCK_SECONDS)return (sangui_shm_settings_clock_seconds(setting_value(SET_CLOCK_MODE,clock_settings_target(s)),0)&2)!=0;
 if(code==SET_CLOCK_TIME&&setting_value(SET_CLOCK_MODE,clock_settings_target(s))==3)return false;
 return setting_enabled(code)&&(code!=SET_CLOCK_RESET||clock_settings_target(s)>0);
}
static bool setting_searchable(int code){return code==SET_APP_ICON_THEME||code==SET_FONT_FAMILY;}
static int setting_popup_count_for(struct host*s,int code){return setting_searchable(code)?s->icon_theme_hit_count:code>=396&&code<=397?google_settings_ui_options(code):setting_options(code);}
static int setting_popup_count(struct host*s){return setting_popup_count_for(s,s->setting_dropdown);}
static int setting_popup_option_for(struct host*s,int code,int i){return setting_searchable(code)?(i>=0&&i<s->icon_theme_hit_count?s->icon_theme_hits[i]:-1):i;}
static bool setting_popup_option_enabled(int code,int i){return code>=396&&code<=397?google_settings_ui_option_enabled(code,i):i>=0;}
static int setting_popup_option(struct host*s,int i){return setting_popup_option_for(s,s->setting_dropdown,i);}
static void setting_cancel_dropdown(struct host*s){
 s->setting_dropdown_scroll_active=false;s->setting_dropdown=s->setting_dropdown_visual=s->setting_dropdown_painted=0;dropdown_motion_reset(&s->dropdown_motion);
}
static void setting_close_dropdown(struct host*s){
 s->setting_dropdown_scroll_active=false;s->setting_dropdown=0;s->setting_dropdown_painted=0;
 if(!s->display&&!s->dropdown_preview)setting_cancel_dropdown(s);
 s->pending|=REDRAW;
}
static void setting_dropdown_step(struct host*s){
 if(!s->setting_dropdown_visual)return;
 int scheme=(s->display||s->dropdown_preview)&&cfg_animation_enabled(MOTION_HOVER)?cfg_animation_scheme():3;
 uint64_t now=s->dropdown_preview?s->dropdown_preview_age*1000:(uint64_t)g_get_monotonic_time();
 dropdown_motion_frame(&s->dropdown_motion,scheme,cfg_animation_effective_ms(MOTION_HOVER),s->setting_dropdown!=0,s->dropdown_preview,now);
 if(!s->setting_dropdown&&!s->dropdown_motion.active&&s->dropdown_motion.alpha<=0.0)setting_cancel_dropdown(s);
}
static void icon_theme_filter(struct host*s){s->icon_theme_hit_count=0;for(int i=0;i<setting_options(s->setting_dropdown)&&s->icon_theme_hit_count<512;i++)if(s->setting_dropdown==SET_FONT_FAMILY?typeface_matches(i,s->icon_theme_query):cfg_icon_theme_matches(i,s->icon_theme_query))s->icon_theme_hits[s->icon_theme_hit_count++]=i;s->setting_dropdown_scroll=s->setting_dropdown_scroll_from=s->setting_dropdown_scroll_target=0;s->setting_dropdown_scroll_painted=0;s->setting_dropdown_scroll_active=false;s->setting_dropdown_selected=0;}
static void setting_open_dropdown(struct host*s,int code){
 if(s->setting_dropdown_visual!=code)dropdown_motion_reset(&s->dropdown_motion);
 s->setting_dropdown=s->setting_dropdown_visual=code;s->setting_dropdown_painted=0;
 if(setting_searchable(code)){if(code==SET_APP_ICON_THEME)cfg_icon_themes_refresh();else typeface_refresh();s->icon_theme_query[0]=0;icon_theme_filter(s);}
 s->setting_dropdown_selected=CLAMP(host_setting_value(s,code),0,MAX(0,setting_popup_count(s)-1));s->setting_dropdown_scroll=s->setting_dropdown_scroll_from=s->setting_dropdown_scroll_target=MAX(0,s->setting_dropdown_selected-6)*28;s->setting_dropdown_scroll_active=false;s->setting_dropdown_scroll_painted=0;s->pending|=REDRAW;
 setting_dropdown_step(s);
}
static int setting_popup_header_for(int code){return setting_searchable(code)?28:0;}
static int setting_popup_header(struct host*s){return setting_popup_header_for(s->setting_dropdown);}
static int setting_popup_viewport(struct host*s,int code){return MAX(1,s->setting_popup_h-8-setting_popup_header_for(code));}
static void setting_scroll_tick(struct host*s,int code){
 int content=setting_popup_count_for(s,code)*28,viewport=setting_popup_viewport(s,code);
 s->setting_dropdown_scroll_target=sangui_shm_list_scroll_clamp(s->setting_dropdown_scroll_target,content,viewport);
 s->setting_dropdown_scroll=sangui_shm_list_scroll_clamp(s->setting_dropdown_scroll,content,viewport);
 if(!s->setting_dropdown_scroll_active)return;
 int duration=cfg_animation_enabled(MOTION_HOVER)&&cfg_animation_scheme()<2?cfg_animation_effective_ms(MOTION_HOVER):0;
 s->setting_dropdown_scroll=sangui_shm_list_scroll_sample(s->setting_dropdown_scroll_from,s->setting_dropdown_scroll_target,millis()-s->setting_dropdown_scroll_at,duration,content,viewport);
 if(fabs(s->setting_dropdown_scroll-s->setting_dropdown_scroll_target)<.01){s->setting_dropdown_scroll=s->setting_dropdown_scroll_target;s->setting_dropdown_scroll_active=false;}
}
static void setting_scroll_set(struct host*s,double target,bool direct){
 int code=s->setting_dropdown,content=setting_popup_count(s)*28,viewport=setting_popup_viewport(s,code);
 target=sangui_shm_list_scroll_clamp(target,content,viewport);
 if(direct||!s->display||!cfg_animation_enabled(MOTION_HOVER)||cfg_animation_scheme()>=2){s->setting_dropdown_scroll=s->setting_dropdown_scroll_from=s->setting_dropdown_scroll_target=target;s->setting_dropdown_scroll_active=false;}
 else if(fabs(target-s->setting_dropdown_scroll_target)>.01){s->setting_dropdown_scroll_from=s->setting_dropdown_scroll;s->setting_dropdown_scroll_target=target;s->setting_dropdown_scroll_at=millis();s->setting_dropdown_scroll_active=fabs(target-s->setting_dropdown_scroll)>.01;}
 s->pending|=REDRAW;
}
static bool in_rect(int x,int y,int left,int top,int width,int height);
static bool setting_popup_closing_hit(struct host*s,int x,int y){
 return !s->setting_dropdown&&s->setting_dropdown_visual&&in_rect(x,y,s->setting_popup_x,s->setting_popup_y,s->setting_popup_w,s->setting_popup_h);
}
static int setting_popup_pick(struct host*s,int x,int y){
 if(!s->setting_dropdown||s->setting_dropdown_painted!=s->setting_dropdown)return -1;
 int top=s->setting_popup_y+4+setting_popup_header(s);if(x<s->setting_popup_x+4||x>=s->setting_popup_x+s->setting_popup_w-4||y<top||y>=s->setting_popup_y+s->setting_popup_h-4)return -1;
 int i=(s->setting_dropdown_scroll_painted+y-top)/28;return i<setting_popup_count(s)?i:-1;
}
static void context_place(struct host*s){
 if(!s->app_context)return;int32_t r[4]={0};sangui_shm_host_context_rect(s->width,s->height,s->app_context,s->context_anchor_x,s->context_anchor_y,r,4);
 s->context_x=r[0];s->context_y=r[1];s->context_w=r[2];s->context_h=r[3];
}
static int context_pick(struct host*s,int x,int y){return sangui_shm_host_context_pick(s->context_x,s->context_y,s->context_w,s->context_h,1,x,y);}
static int context_edit_pick(struct host*s,int x,int y){return sangui_shm_host_context_pick(s->context_x,s->context_y,s->context_w,s->context_h,2,x,y);}
static bool context_icon_browse(struct host*s,int x,int y){return sangui_shm_host_context_browse(s->context_x,s->context_y,s->context_w,s->context_h,s->app_context,x,y)!=0;}
static int alias_remove_at(struct host*s,int x,int y){
 if(s->app_context!=2||s->edit_field==3)return -1;
 for(int i=0;i<s->alias_hit_count;i++){int l=s->alias_hits[i].x,t=s->alias_hits[i].y;if(x>=l&&x<l+s->alias_hits[i].w&&y>=t&&y<t+s->alias_hits[i].h)return s->alias_hits[i].index;}
 return -1;
}
static StartGrid start_layout(struct host*s){return start_grid_layout(s->width,s->height,s->result_count+s->folder_count,s->query[0]!=0);}
static int start_cols(struct host*s){return start_layout(s).cols;}
static int start_scroll_pixel(struct host*s){return CLAMP((int)lround(s->start_scroll),0,start_layout(s).max_scroll);}
static int start_scroll_hit_pixel(struct host*s){return CLAMP(s->start_scroll_painted,0,start_layout(s).max_scroll);}
static int start_grid_pick(struct host*s,int x,int y){return start_grid_index(start_layout(s),x,y,start_scroll_hit_pixel(s));}
static void start_scroll_reset(struct host*s){s->start_scroll=s->start_scroll_from=s->start_scroll_target=0;s->start_scroll_active=s->start_scroll_drag=s->start_press_active=false;s->start_press_pick=-1;s->start_scroll_painted=0;s->start_painted_valid=false;}
static bool continuous_scroll_motion(void);
static void start_scroll_clamp(struct host*s){int max=start_layout(s).max_scroll;s->start_scroll=CLAMP(s->start_scroll,0,max);s->start_scroll_target=CLAMP(s->start_scroll_target,0,max);s->start_scroll_from=CLAMP(s->start_scroll_from,0,max);}
static void start_scroll_tick(struct host*s){start_scroll_clamp(s);if(!s->start_scroll_active)return;double elapsed=(double)(millis()-s->start_scroll_started)/MAX(1,cfg_animation_effective_ms(MOTION_HOVER));if(elapsed>=1||!continuous_scroll_motion()){s->start_scroll=s->start_scroll_target;s->start_scroll_active=false;return;}s->start_scroll=sangui_shm_start_blood_easing(s->start_scroll_from,s->start_scroll_target,elapsed);}
static void start_scroll_set(struct host*s,double target,bool immediate){
 int max=start_layout(s).max_scroll;target=CLAMP(target,0,max);if(!s->start_scroll_active&&fabs(target-s->start_scroll)<.001)return;
 if(immediate||!s->display||!continuous_scroll_motion()||fabs(target-s->start_scroll)<.001){s->start_scroll=s->start_scroll_target=s->start_scroll_from=target;s->start_scroll_active=false;}
 else if(fabs(target-s->start_scroll_target)>.001){s->start_scroll_from=s->start_scroll;s->start_scroll_target=target;s->start_scroll_started=millis();s->start_scroll_active=true;}
 s->pending|=REDRAW;
}
static void editor_event(struct host*s,unsigned kind);
static bool continuous_scroll_motion(void){return cfg_animation_scheme()<2&&cfg_animation_enabled(MOTION_HOVER);}
static void group_scroll_set(struct host*s,double offset,bool direct){
 offset=CLAMP(offset,0,s->group_scroll_max);
 if(direct||!s->display||!continuous_scroll_motion()||fabs(offset-s->group_scroll)<.001){s->group_scroll=s->group_scroll_from=s->group_scroll_target=offset;s->group_scroll_active=false;}
 else if(fabs(offset-s->group_scroll_target)>.001){s->group_scroll_from=s->group_scroll;s->group_scroll_target=offset;s->group_scroll_started=millis();s->group_scroll_active=true;}
 s->pending|=REDRAW;
}
int32_t sangui_shm_group_scroll_sample(uint64_t h,int32_t max){
 struct host*s=host(h);s->group_scroll_max=CLAMP(max,0,100000);s->group_scroll=CLAMP(s->group_scroll,0,s->group_scroll_max);s->group_scroll_target=CLAMP(s->group_scroll_target,0,s->group_scroll_max);s->group_scroll_from=CLAMP(s->group_scroll_from,0,s->group_scroll_max);
 if(s->group_scroll_active){double t=(double)(millis()-s->group_scroll_started)/MAX(1,cfg_animation_effective_ms(MOTION_HOVER));if(t>=1||!continuous_scroll_motion()){s->group_scroll=s->group_scroll_target;s->group_scroll_active=false;}else s->group_scroll=CLAMP(sangui_shm_start_blood_easing(s->group_scroll_from,s->group_scroll_target,t),0,s->group_scroll_max);}return (int)lround(s->group_scroll);
}
static void group_scroll_input(struct host*s,double axis,bool direct){
 double base=direct?s->group_scroll:s->group_scroll_target,target=CLAMP(base+axis*(direct?1.:3.),0,s->group_scroll_max);
 if(fabs(target-base)>.001||(direct&&s->group_scroll_active)){group_scroll_set(s,target,direct);editor_event(s,3);}
}
void sangui_shm_group_scroll_reset(uint64_t h){struct host*s=host(h);s->group_scroll_max=0;group_scroll_set(s,0,true);}
static int runner_rows(const struct host*s){return !s->query[0]?0:s->local_provider_kind?MAX(1,s->local_provider_count):s->query[0]=='>'||s->provider_id[0]?1:MAX(1,s->result_count+s->runner_extra_count);}
static int runner_scroll_limit(const struct host*s){return MAX(0,(runner_rows(s)-(s->runner_capacity>0?s->runner_capacity:7))*42);}
static int runner_pick(const struct host*s,int x,int y){if(x<8||x>=s->width-8)return -1;for(int j=0;j<s->runner_hit_count;j++)if(y>=s->runner_hits[j].y&&y<s->runner_hits[j].y+s->runner_hits[j].h)return s->runner_hits[j].index;return -1;}
static void runner_scroll_invalidate(struct host*s){if(!++s->runner_generation)s->runner_generation=1;s->runner_pressed_gen=s->runner_click_gen=0;}
static void runner_scroll_set(struct host*s,double offset,bool direct){
 offset=CLAMP(offset,0,runner_scroll_limit(s));if(direct||!s->display||!continuous_scroll_motion()||fabs(offset-s->runner_scroll)<.001){s->runner_scroll=s->runner_scroll_target=s->runner_scroll_from=offset;s->runner_scroll_active=false;}
 else if(fabs(offset-s->runner_scroll_target)>.001){s->runner_scroll_from=s->runner_scroll;s->runner_scroll_target=offset;s->runner_scroll_started=millis();s->runner_scroll_active=true;}runner_scroll_invalidate(s);s->pending|=REDRAW;
}
static void runner_scroll_tick(struct host*s){int max=runner_scroll_limit(s);s->runner_scroll=CLAMP(s->runner_scroll,0,max);s->runner_scroll_target=CLAMP(s->runner_scroll_target,0,max);s->runner_scroll_from=CLAMP(s->runner_scroll_from,0,max);if(s->runner_scroll_active){double t=(double)(millis()-s->runner_scroll_started)/MAX(1,cfg_animation_effective_ms(MOTION_HOVER));if(t>=1||!continuous_scroll_motion()){s->runner_scroll=s->runner_scroll_target;s->runner_scroll_active=false;}else s->runner_scroll=CLAMP(sangui_shm_start_blood_easing(s->runner_scroll_from,s->runner_scroll_target,t),0,max);}
 int pixel=(int)lround(s->runner_scroll);if(pixel!=s->runner_scroll_painted){s->runner_scroll_painted=pixel;runner_scroll_invalidate(s);}}
static void runner_scroll_input(struct host*s,double axis,bool direct){
 double base=direct?s->runner_scroll:s->runner_scroll_target,delta=axis*(direct?1.:3.)*(runner_bottom(s)?-1.:1.),target=CLAMP(base+delta,0,runner_scroll_limit(s));
 if(fabs(target-base)>.001||(direct&&s->runner_scroll_active)){runner_scroll_set(s,target,direct);int first=(int)ceil(target/42.),last=(int)floor((target+(s->runner_capacity>0?s->runner_capacity:7)*42)/42.)-1;s->selected=CLAMP(s->selected,MIN(first,MAX(0,runner_rows(s)-1)),MAX(MIN(first,MAX(0,runner_rows(s)-1)),MIN(last,MAX(0,runner_rows(s)-1))));}
}
extern int32_t sangui_shm_runner_reveal_offset(int32_t painted,int32_t selected,int32_t capacity,int32_t total);
static void runner_scroll_reveal(struct host*s){
 int offset=sangui_shm_runner_reveal_offset(s->runner_presented_offset,s->selected,s->runner_capacity>0?s->runner_capacity:7,runner_rows(s));
 if(s->runner_scroll_active||fabs(offset-s->runner_scroll_target)>.01||fabs(offset-s->runner_scroll)>.01)runner_scroll_set(s,offset,true);
 s->runner_keyboard_gen=s->runner_generation;
}
static int runner_keyboard_start(struct host*s,int total){
 if(!s->runner_hit_count||strcmp(s->filtered_query,s->query)||s->runner_keyboard_gen==s->runner_generation)return s->selected;
 if(!s->runner_scroll_active&&s->runner_presented_gen==s->runner_generation)return s->selected;
 int first=total,last=-1;for(int j=0;j<s->runner_hit_count;j++)if(s->runner_hits[j].h>=42){first=MIN(first,s->runner_hits[j].index);last=MAX(last,s->runner_hits[j].index);}
 return last>=first?CLAMP(s->runner_presented_selected,first,last):s->selected;
}
static void start_scroll_ensure(struct host*s){StartGrid g=start_layout(s);int base=start_scroll_hit_pixel(s);start_scroll_set(s,start_grid_ensure(g,base,s->selected),true);}
static void start_scroll_focus(struct host*s){StartGrid g=start_layout(s);int pixel=start_scroll_hit_pixel(s);if(s->selected<start_grid_first(g,pixel)||s->selected>=start_grid_last(g,pixel))s->selected=start_grid_first(g,pixel);start_scroll_ensure(s);}
static bool start_scrollbar_hit(struct host*s,int x,int y){return start_grid_scrollbar_hit(start_layout(s),x,y);}
static void start_scrollbar_move(struct host*s,int y){start_scroll_set(s,start_grid_thumb_offset(start_layout(s),y,s->start_thumb_anchor),true);}
static bool start_home_active(struct host*s){return s->mode==1&&s->home_view>=0;}
static char*home_order_token(struct host*s,int item){
 int i=item>=1000?item-1000:item;if(i<0||i>=s->home_count)return NULL;const char*id=g_app_info_get_id(s->home_apps[i]);const char*f=g_hash_table_lookup(s->home_folders,id);
 return f?g_strdup_printf("f:%s",f):g_strdup_printf("a:%s",id);
}
static GPtrArray*home_order_tokens(struct host*s){GPtrArray*a=g_ptr_array_new_with_free_func(g_free);for(int i=0;i<s->home_count;i++){char*t=home_order_token(s,i);if(!t)continue;if(g_ptr_array_find_with_equal_func(a,t,g_str_equal,NULL))g_free(t);else g_ptr_array_add(a,t);}return a;}
static void home_drag_cancel(struct host*s){if(s->home_drag_active||s->home_drag_armed)s->pending|=REDRAW;s->home_drag_active=s->home_drag_armed=s->home_drag_keyboard=false;s->home_drag_target=-1;s->home_drag_time=0;}
static int home_drag_hit(struct host*s,int x,int y){for(int i=0;i<s->home_drag_count;i++){__typeof__(s->home_drag_cells[0])*r=&s->home_drag_cells[i];if(x>=r->x&&x<r->x+r->w&&y>=r->y&&y<r->y+r->h)return i;}return -1;}
static void home_drag_visual(struct host*s){
 double p=!s->home_drag_time||!cfg_animation_enabled(MOTION_DRAG)?1:CLAMP((millis()-s->home_drag_time)/(double)cfg_animation_effective_ms(MOTION_DRAG),0,1);p=1-pow(1-p,3);
 for(int i=0;i<s->home_drag_count;i++){__typeof__(s->home_drag_cells[0])*r=&s->home_drag_cells[i];r->dx=r->from_x+(r->to_x-r->from_x)*p;r->dy=r->from_y+(r->to_y-r->from_y)*p;}if(p>=1)s->home_drag_time=0;
}
static void home_drag_retarget(struct host*s,int target,int mode){
 if(target==s->home_drag_target&&mode==s->home_drag_mode)return;home_drag_visual(s);s->home_drag_target=target;s->home_drag_mode=mode;int src=s->home_drag_source;
 for(int i=0;i<s->home_drag_count;i++){__typeof__(s->home_drag_cells[0])*r=&s->home_drag_cells[i];int dest=sangui_shm_start_blood_drag_slot(i,src,target,mode);r->from_x=r->dx;r->from_y=r->dy;r->to_x=s->home_drag_cells[dest].x-r->x;r->to_y=s->home_drag_cells[dest].y-r->y;}s->home_drag_time=millis();s->pending|=REDRAW;
}
static void home_drag_start(struct host*s,int source,bool keyboard){s->home_drag_source=source;s->home_drag_target=-1;s->home_drag_mode=0;s->home_drag_revision=config_revision;s->home_drag_width=s->width;s->home_drag_height=s->height;s->home_drag_armed=true;s->home_drag_keyboard=keyboard;s->home_drag_active=keyboard;s->home_drag_time=0;for(int i=0;i<s->home_drag_count;i++){__typeof__(s->home_drag_cells[0])*r=&s->home_drag_cells[i];r->dx=r->dy=r->from_x=r->from_y=r->to_x=r->to_y=0;}if(keyboard){s->home_drag_x=s->home_drag_cells[source].x+s->home_drag_cells[source].w/2;s->home_drag_y=s->home_drag_cells[source].y+s->home_drag_cells[source].h/2;home_drag_retarget(s,source,0);}}
static void home_drag_motion(struct host*s){
 if(!s->home_drag_armed||s->home_drag_keyboard)return;if(!s->home_drag_active&&abs(s->px-s->home_drag_x)<=7&&abs(s->py-s->home_drag_y)<=7)return;
 s->home_drag_active=s->home_drag_suppress=true;int dest=home_drag_hit(s,s->px,s->py),mode=0;
 if(dest>=0){__typeof__(s->home_drag_cells[0])*r=&s->home_drag_cells[dest];mode=sangui_shm_start_blood_drag_mode(s->home_drag_source,dest,s->home_drag_cells[s->home_drag_source].item,r->item,s->px-r->x-r->w/2,s->py-r->y-r->h/2,r->w,r->h);}
 home_drag_retarget(s,dest,mode);s->pending|=REDRAW;
}
static bool home_drag_commit(struct host*s){
 int source=s->home_drag_source,target=s->home_drag_target,mode=s->home_drag_mode;bool ok=false;
 if(s->home_drag_active&&s->home_drag_revision==config_revision&&s->home_drag_width==s->width&&s->home_drag_height==s->height&&source>=0&&source<s->home_drag_count&&target>=0&&target<s->home_drag_count&&source!=target){
 char*a=home_order_token(s,s->home_drag_cells[source].item),*b=home_order_token(s,s->home_drag_cells[target].item);GPtrArray*order=home_order_tokens(s);guint from,to;
 if(a&&b&&g_ptr_array_find_with_equal_func(order,a,g_str_equal,&from)&&g_ptr_array_find_with_equal_func(order,b,g_str_equal,&to)){
 int32_t perm[1024];int n=sangui_shm_start_blood_order(order->len,from,to,mode,perm,1024);char*f=NULL;
 if(n>0&&mode==2&&a[0]=='a'&&b[0]=='a'){for(int z=1;z<=33;z++){g_free(f);f=z==1?g_strdup("Folder"):g_strdup_printf("Folder %d",z);char**m=cfg_folder_apps(f);if(!m)break;g_strfreev(m);}}
 if(n>0&&(mode==0||(mode==1&&a[0]=='a'&&b[0]=='f')||(mode==2&&f))){GPtrArray*next=g_ptr_array_new_with_free_func(g_free);
 for(int j=0;j<n;j++){if(perm[j]>=0&&perm[j]<(int)order->len)g_ptr_array_add(next,g_strdup(order->pdata[perm[j]]));else if(perm[j]==-1&&f)g_ptr_array_add(next,g_strdup_printf("f:%s",f));}
 if(next->len==(guint)n)ok=!cfg_start_reorder((const char*const*)next->pdata,n,mode?a+2:NULL,mode==1?b+2:f,mode==2?b+2:NULL);g_ptr_array_free(next,TRUE);}g_free(f);

 if(ok){config_revision++;s->home_ready=false;s->filter_valid=false;s->home_focus=0;s->notice[0]=0;}else snprintf(s->notice,sizeof s->notice,"Could not save Start arrangement");}
 g_free(a);g_free(b);g_ptr_array_free(order,TRUE);
 }home_drag_cancel(s);return ok;
}

static bool home_drag_key(struct host*s,xkb_keysym_t sym,bool ctrl,bool repeat){
   if(s->home_drag_armed&&sym==XKB_KEY_Escape){s->home_drag_suppress=true;home_drag_cancel(s);return true;}
   if(s->home_view==0&&!s->home_pending&&!s->home_folder_anim_view&&ctrl&&sym==XKB_KEY_space){if(repeat)return true;if(s->home_drag_keyboard){home_drag_commit(s);return true;}for(int i=0;i<s->home_drag_count;i++)if(s->home_drag_cells[i].focus==s->home_focus){home_drag_start(s,i,true);s->pending|=REDRAW;break;}return true;}
   if(s->home_drag_armed&&!s->home_drag_keyboard)return true;
   if(s->home_drag_keyboard){int t=s->home_drag_target;if(sym==XKB_KEY_Return||sym==XKB_KEY_KP_Enter){if(!repeat){if(ctrl&&t>=0&&s->home_drag_cells[s->home_drag_source].item<1000)s->home_drag_mode=s->home_drag_cells[t].item>=1000?1:2;home_drag_commit(s);}return true;}
     if(sym==XKB_KEY_Left||sym==XKB_KEY_Up)t--;else if(sym==XKB_KEY_Right||sym==XKB_KEY_Down||sym==XKB_KEY_Tab)t++;else return true;t=CLAMP(t,0,s->home_drag_count-1);home_drag_retarget(s,t,0);s->home_focus=s->home_drag_cells[t].focus;s->home_drag_x=s->home_drag_cells[t].x+s->home_drag_cells[t].w/2;s->home_drag_y=s->home_drag_cells[t].y+s->home_drag_cells[t].h/2;return true;}
 return false;
}

void sangui_shm_resize_popup(uint64_t h,int32_t w,int32_t height,int32_t left);
static int start_content_height(int base,bool query,int count){return sangui_shm_start_blood_content_height(base,query,count);}
static void home_resize(struct host*s,int height){if(s->mode==1&&s->layer&&s->requested_w>0&&s->home_base_height>0)sangui_shm_resize_popup((uint64_t)(uintptr_t)s,s->requested_w,height,s->popup_left);}
static void home_scroll_set(struct host*s,double offset,bool direct){
 offset=CLAMP(offset,0,s->home_scroll_limit);if(direct||!s->display||!continuous_scroll_motion()||fabs(offset-s->home_scroll_position)<.001){s->home_scroll_position=s->home_scroll_from=s->home_scroll_target=offset;s->home_scroll=(int)lround(offset);s->home_scroll_active=false;}
 else if(fabs(offset-s->home_scroll_target)>.001){s->home_scroll_from=s->home_scroll_position;s->home_scroll_target=offset;s->home_scroll_started=millis();s->home_scroll_active=true;}
 s->pending|=REDRAW;
}
void sangui_shm_home_scroll_sample(uint64_t h,int32_t max){
 struct host*s=host(h);s->home_scroll_limit=CLAMP(max,0,100000);s->home_scroll_position=CLAMP(s->home_scroll_position,0,s->home_scroll_limit);s->home_scroll_target=CLAMP(s->home_scroll_target,0,s->home_scroll_limit);s->home_scroll_from=CLAMP(s->home_scroll_from,0,s->home_scroll_limit);
 if(s->home_scroll_active){double elapsed=(double)(millis()-s->home_scroll_started)/MAX(1,cfg_animation_effective_ms(MOTION_HOVER));if(elapsed>=1||!continuous_scroll_motion()){s->home_scroll_position=s->home_scroll_target;s->home_scroll_active=false;}else s->home_scroll_position=sangui_shm_start_blood_easing(s->home_scroll_from,s->home_scroll_target,elapsed);}s->home_scroll=(int)lround(s->home_scroll_position);
}
static void start_scroll_input(struct host*s,double axis,bool direct){
 double delta=axis*(direct?1.:3.);
 if(!start_home_active(s)){s->start_press_active=false;double base=direct?s->start_scroll:s->start_scroll_target;start_scroll_set(s,base+delta,direct);return;}
 if(s->home_drag_armed){s->home_drag_suppress=true;home_drag_cancel(s);return;}if(s->home_pending)return;
 double base=direct?s->home_scroll_position:s->home_scroll_target;home_scroll_set(s,base+delta,direct);s->home_focus=0;s->home_pressed_generation=s->home_activation_generation=0;
}
static void home_view_set(struct host*s,int view){
 int old=s->home_view;s->home_pressed_generation=s->home_activation_generation=0;home_drag_cancel(s);s->home_drag_count=0;paste_cancel(s);start_scroll_reset(s);s->home_view=view;if(view==7)s->home_power_mask=0;s->home_scroll=0;s->home_scroll_limit=0;s->home_scroll_position=s->home_scroll_target=s->home_scroll_from=0;s->home_scroll_active=false;s->home_pending=0;s->home_focus=0;s->home_tip_at=0;s->home_tip_ready=false;s->hover_zone=-1;s->input_n=0;s->input_w=0;s->entry_focus=view<0;s->selected=0;
 if(view==0){s->home_ready=false;g_strfreev(s->home_place_ids);s->home_place_ids=NULL;if(old>=1000)s->home_focus=s->home_folder_restore_focus;}
 if(view>=1000||(old>=1000&&view==0)){
   s->home_folder_anim_view=view>=1000?view:old;s->home_folder_opening=view>=1000;
   if(s->display&&cfg_animation_enabled(MOTION_FOLDER)){s->animation_start=millis();s->animating=true;}else{s->animating=false;s->home_folder_anim_view=0;}
   if(view>=1000)s->home_focus=2;
 }else s->home_folder_anim_view=0;
 if(view>=0){home_resize(s,s->home_base_height);s->query[0]=0;s->cursor[0]=s->anchor[0]=0;s->folder[0]=0;}s->filter_valid=false;s->pending|=REDRAW;
}

static int zone(struct host*s,int x,int y){
 if(!s->inside)return -1;
 if(s->app_context==1){int i=context_pick(s,x,y);return i>=0?900+i:-1;}
 if(s->app_context==2){if(context_icon_browse(s,x,y))return 925;int i=context_edit_pick(s,x,y);if(i>=0)return 920+i;if(sangui_shm_host_context_button(s->context_x,s->context_y,s->context_w,s->context_h,x,y)>0)return 924;return -1;}
 if(start_home_active(s)){for(int i=s->cursor_hit_count-1;i>=0;i--)if(x>=s->cursor_hits[i].x&&x<s->cursor_hits[i].x+s->cursor_hits[i].w&&y>=s->cursor_hits[i].y&&y<s->cursor_hits[i].y+s->cursor_hits[i].h)return 12000+i;return -1;}
 if(s->mode==1){
   if(x>=s->width-52&&x<s->width-12&&y>=12&&y<50)return 90;
   if(start_scrollbar_hit(s,x,y))return 92;
   int pick=start_grid_pick(s,x,y);if(pick>=0)return 100+pick;
 }else if(s->mode==2){
   if(x>=8&&x<s->width-8)for(int j=0;j<s->runner_hit_count;j++)if(y>=s->runner_hits[j].y&&y<s->runner_hits[j].y+s->runner_hits[j].h)return 200+s->runner_hits[j].index;
 }else if(s->mode==3){
   if(settings_picker_native(s))return -1;
   if(s->setting_dropdown){int pick=setting_popup_pick(s,x,y);return pick>=0&&setting_popup_option_enabled(s->setting_dropdown,setting_popup_option(s,pick))?21000+pick:-1;}
   if(setting_popup_closing_hit(s,x,y))return -1;
   int target=settings_nav_hit(s,x,y);if(target>=0)return target;
   if(settings_content_hidden(s))return -1;
   if(s->settings_tab==SG_PHYSICAL_DISPLAYS){int t=embedded_display_target(s,x,y);return t?28000+t:-1;}
   if(s->settings_tab==SG_INPUT){int t=embedded_input_target(s,x,y);return t?31000+t:-1;}
   if(s->settings_tab==SG_WORKSPACE_PROFILES){int t=workspace_target_at(s,x,y);return t?29000+t:-1;}
   if(prefs_page(s)){int t=settings_prefs_presented(s,false)?prefs_hit(s,x,y):0;return t?27000+t:-1;}
   if(s->settings_tab==SG_UPDATES){int target=settings_update_target(s,x,y);return target?26000+target:-1;}
   if(s->settings_tab==SG_ICONS){int t=semantic_settings_target(&s->settings_icons,x-settings_origin(s),y);return t?25000+t:-1;}
   int place=settings_places_presented(s,false)?settings_place_hit(s,x,y):-1;if(place>=0)return place;
   struct setting_hit*r=setting_hit_at(s,x,y);if(r)return setting_enabled_at(s,r->code)?(r->kind==SETTING_BROWSE?22500:22000)+r->code:-1;
   if(s->settings_tab==0){int i=widget_hit_at(s,x,y);if(i>=0)return 10000+i;}
   x-=settings_origin(s);if(x<20||x>=580)return -1;
   if(s->settings_tab==SG_PLUGINS)return settings_present_matches(s,SG_PLUGINS)?plugin_settings_hit(s->plugin_settings,x,y,s->height):-1;
   int row=settings_body_row(s,y);if(row>=0){struct setting_hit*r=setting_by_row(s,row);return r&&!setting_enabled_at(s,r->code)?-1:23000+row;}
   return sangui_shm_host_settings_fallback(settings_page(s),s->height,x,y,s->settings_scroll,cfg_theme_count());
 }else if(s->mode==4){
   int t=tray_menu_pick(s,x,y);if(t>=0)return 400+t;
 }else if(s->mode==6){
   int t=overflow_slot(s,x,y);if(t>=0&&t<tray_group_count(1))return 600+t;
 }else if(s->mode==8){
   if(x>=8&&x<s->width-8&&y>=70&&y<222)return 800+(y-70)/38;
 }else if(s->mode==5){
   if(x>=16&&x<344&&y>=70&&y<194)return y<112?500:y<160?501:502;
 }else {
   for(int i=0;i<s->module_count;i++)if(x>=s->module_x[i]&&x<s->module_x[i]+s->module_w[i]){
      int id=s->module_id[i],dx=x-s->module_x[i],j=0;
      if(id==M_WORKSPACES)j=dx/36;
      else if(id==M_TASKS&&taskbar_count()){int hit=task_hit_at(s,x);if(hit<0)return -1;j=hit;}
      else if(id==M_TRAY)j=dx/TRAY_SLOT;
      if(id==M_SPACER)return -1;
      return 1000+i*128+j;
   }
 }
 return -1;
}
static void hover_update(struct host*s){
 if(s->mode==82){s->pending|=REDRAW;return;}
 if(feedback_mode(s)){feedback_update(s);return;}
 int next=zone(s,s->px,s->py);if(next!=s->hover_zone){
   s->hover_zone=next;
   if(start_home_active(s)){s->home_tip_at=next>=12000?millis()+500:0;s->home_tip_ready=false;}
   if(s->app_context==1&&next>=900&&next<904){s->context_selection=next-900;s->pending|=REDRAW;return;}
   if(s->mode==4&&next>=400&&next<432){s->selected=next-400;}
   if(s->mode==6&&next>=600&&next<632){s->selected=next-600;s->tray_keyboard=false;}
   if(s->mode==1&&next>=100&&next<644){int pick=next-100;if(pick<s->result_count+s->folder_count){s->last_selected=s->selected;s->selected=pick;}}
   if(s->mode==2&&s->query[0]!='>'&&next>=200&&next<719){int pick=next-200;if(pick<s->result_count+s->runner_extra_count){s->last_selected=s->selected;s->selected=pick;}}
   transition(s);s->pending|=REDRAW;
 }
}
static bool hover(struct host*s,int x,int y,int w,int h){return s->inside&&s->px>=x&&s->px<x+w&&s->py>=y&&s->py<y+h;}
static void editor_event_at(struct host*s,unsigned kind,int x,int y){
 if(s->mode==74&&kind==8&&(s->agenda_remote_phase==2||s->agenda_remote_phase==3)&&!agenda_remote_ready(s,s->agenda_remote_phase))return;
 uint64_t event=((uint64_t)kind<<32)|((uint64_t)(uint16_t)x<<16)|(uint16_t)y;
 bool editor_input_event=s->mode==7;
 /* Motion without a press only changes hover. Coalesce consecutive hover
    samples and wake the editor without forcing a full framebuffer redraw. */
 if(((s->mode==7&&kind==5)||((s->mode==85||s->mode==DESKTOP_EDITOR_MODE)&&kind==2))&&s->editor_head!=s->editor_tail){
   unsigned prev=(s->editor_tail+1023)%1024;
   if((s->editor_events[prev]>>32)==kind){s->editor_events[prev]=event;s->pending|=s->mode==DESKTOP_EDITOR_MODE?REDRAW:KEY;return;}
 }
 unsigned next=(s->editor_tail+1)%1024;
 if(next==s->editor_head){s->pending|=CLOSED;return;}
 s->editor_events[s->editor_tail]=event;
 s->editor_tail=next;s->pending|=editor_input_event?KEY:REDRAW;
}
static void editor_event(struct host*s,unsigned kind){editor_event_at(s,kind,s->px,s->py);}
static void agent_axis_emit(struct host*s,double value,bool wheel){
 double pixels=CLAMP(value*(wheel?3.:1.)+s->agent_axis_remainder,-2048.,2048.);int n=(int)lround(pixels);s->agent_axis_remainder=pixels-n;
 if(n)editor_event_at(s,wheel?28:29,n,0);
}

static void start_code_event(struct host*s,unsigned code,bool eligible){
    unsigned next=(s->code_tail+1)%32;
    if(next==s->code_head){s->code_head=s->code_tail=0;code=0;eligible=false;next=1;}
    s->code_events[s->code_tail]=(millis()<<8)|(eligible?128:0)|code;
    s->code_tail=next;s->pending|=REDRAW;
}
static bool input_click(struct host*s,int x,int y);
void sangui_shm_cursor_region(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t height,int32_t role){
 struct host*s=host(h);if((cc_input_active(s)||s->mode==80)&&s->cc_clip_bottom>s->cc_clip_top){int bottom=MIN(y+height,s->cc_clip_bottom),right=MIN(x+w,s->cc_clip_right);y=MAX(y,s->cc_clip_top);x=MAX(x,s->cc_clip_left);height=bottom-y;w=right-x;}if(w<=0||height<=0||s->cursor_hit_count>=(int)(sizeof s->cursor_hits/sizeof s->cursor_hits[0]))return;
 if(role!=POINTER_DEFAULT&&role!=POINTER_HAND&&role!=POINTER_CROSSHAIR&&role!=POINTER_TEXT&&role!=POINTER_GRAB&&role!=POINTER_GRABBING)return;
 int i=s->cursor_hit_count++;s->cursor_hits[i].x=x;s->cursor_hits[i].y=y;s->cursor_hits[i].w=w;s->cursor_hits[i].h=height;s->cursor_hits[i].role=role;
}
static bool in_rect(int x,int y,int left,int top,int width,int height){return x>=left&&x<left+width&&y>=top&&y<top+height;}
static int language_instance_at(const struct host*s,int x,int y){
 if(!s||s->mode!=0||y<0||y>=s->height)return 0;
 for(int i=0;i<s->module_count;i++)if(s->module_id[i]==M_LANGUAGE&&s->module_instance[i]>0&&x>=s->module_x[i]&&x<s->module_x[i]+s->module_w[i])return s->module_instance[i];
 return 0;
}
static int pointer_role(struct host*s){
 if(s->settings_chooser&&s->mode!=3){int role=settings_picker_native(s)&&file_chooser_native_hit?file_chooser_native_hit(s->settings_chooser,s->px,s->py):0;return role==2?POINTER_TEXT:role==1?POINTER_HAND:POINTER_DEFAULT;}
 if(!s->inside)return POINTER_DEFAULT;
 if(s->mode==DESKTOP_EDITOR_MODE&&s->pointer_pressed)return POINTER_GRABBING;
 if(s->mode==DESKTOP_SURFACE_MODE&&s->desktop_edit)return s->pointer_pressed?POINTER_GRABBING:POINTER_GRAB;
 int x=s->px,y=s->py;
 if(s->home_drag_active||s->task_dragged||s->tray_dragged||s->widget_dragged||s->opacity_drag||s->input_slider_drag)return POINTER_GRABBING;
 bool text=(s->mode==1||s->mode==2||s->mode==72)?s->app_context!=1:((s->mode==7||s->mode==71||s->mode==74||s->mode==230||s->mode==77)&&s->editor_entry_active)||(s->mode==3&&(s->setting_edit||s->settings_search_focus));
 if(text&&s->input_field==(s->mode==74?s->edit_field:(s->app_context==2||(s->mode==3&&!s->settings_search_focus)))&&in_rect(x,y,s->input_x,s->input_y,s->input_w,s->input_h))return POINTER_TEXT;
 for(int i=s->cursor_hit_count-1;i>=0;i--)if(in_rect(x,y,s->cursor_hits[i].x,s->cursor_hits[i].y,s->cursor_hits[i].w,s->cursor_hits[i].h))return s->cursor_hits[i].role;
 if(s->mode==71)return POINTER_DEFAULT;
 if(s->mode==72){struct clip_target t=clip_panel_hit(s->clip_panel,x,y,millis());return t.action==3?POINTER_TEXT:t.action?POINTER_HAND:POINTER_DEFAULT;}
 if(s->mode==70||s->mode==7)return POINTER_DEFAULT;
 if(s->app_context==2){
   if(context_icon_browse(s,x,y))return POINTER_HAND;
   if(alias_remove_at(s,x,y)>=0)return POINTER_HAND;
   int field=context_edit_pick(s,x,y);
   if(field>=0){int32_t r[4];sangui_shm_host_context_field(s->context_x,s->context_y,s->context_w,s->context_h,field,r,4);
     if(in_rect(x,y,r[0],r[1],r[2],r[3]))return POINTER_TEXT;
     return POINTER_HAND;
   }
   return zone(s,x,y)==924?POINTER_HAND:POINTER_DEFAULT;
 }
 if(s->app_context==1)return context_pick(s,x,y)>=0?POINTER_HAND:POINTER_DEFAULT;
 if(s->mode==3){
   if(settings_picker_native(s)){int role=file_chooser_native_hit?file_chooser_native_hit(s->settings_chooser,x,y):0;return role==2?POINTER_TEXT:role==1?POINTER_HAND:POINTER_DEFAULT;}
   if(s->setting_dropdown){int pick=setting_popup_pick(s,x,y);return pick>=0&&setting_popup_option_enabled(s->setting_dropdown,setting_popup_option(s,pick))?POINTER_HAND:POINTER_DEFAULT;}
   if(setting_popup_closing_hit(s,x,y))return POINTER_DEFAULT;
   int nav=settings_nav_hit(s,x,y);if(nav>=0)return nav==20300?POINTER_TEXT:POINTER_HAND;
   if(settings_content_hidden(s))return POINTER_DEFAULT;
   if(s->settings_tab==SG_INPUT)return embedded_input_target(s,x,y)?POINTER_HAND:POINTER_DEFAULT;
   if(s->settings_tab==SG_WORKSPACE_PROFILES)return workspace_target_at(s,x,y)?POINTER_HAND:POINTER_DEFAULT;
   if(s->settings_tab==SG_PHYSICAL_DISPLAYS){if(s->embedded_display[11])return POINTER_GRABBING;int t=embedded_display_target(s,x,y);return t>=100&&t<116?POINTER_GRAB:t?POINTER_HAND:POINTER_DEFAULT;}
   if(prefs_page(s)){int t=settings_prefs_presented(s,false)?prefs_hit(s,x,y):0;return t==3?POINTER_TEXT:t?POINTER_HAND:POINTER_DEFAULT;}
   if(s->settings_tab==SG_UPDATES)return zone(s,x,y)>=26000&&!updates_busy()?POINTER_HAND:POINTER_DEFAULT;
   if(s->settings_tab==SG_ICONS)return semantic_settings_hit(&s->settings_icons,x-settings_origin(s),y)?POINTER_HAND:POINTER_DEFAULT;
   if(s->settings_tab==SG_PLUGINS)return plugin_settings_hit(s->plugin_settings,x-settings_origin(s),y,s->height)>=0?POINTER_HAND:POINTER_DEFAULT;
   int place=settings_place_hit(s,x,y);if(place>=0)return place>=24075&&place<=24077?POINTER_TEXT:POINTER_HAND;
   struct setting_hit*control=setting_hit_at(s,x,y);
   if(control){if(!setting_enabled_at(s,control->code))return POINTER_DEFAULT;if(control->kind==SETTING_BROWSE)return POINTER_HAND;if(control->kind==SETTING_TEXT)return POINTER_TEXT;
     if(control->kind==SETTING_NUMBER){int bw=MIN(30,control->w/4);if(x>=control->x+bw&&x<control->x+control->w-bw)return POINTER_TEXT;}
     return POINTER_HAND;
   }
   if(s->toplevel){
     bool l=x<6,r=x>=s->width-6,t=y<6,b=y>=s->height-6;
     if(t&&(l||r))return l?POINTER_NW:POINTER_NE;if(b&&(l||r))return l?POINTER_SW:POINTER_SE;
     if(t)return POINTER_N;if(b)return POINTER_S;if(l)return POINTER_W;if(r)return POINTER_E;
   }
   if(in_rect(x,y,s->width-44,8,36,36))return POINTER_HAND;
   if(s->toplevel&&y<44)return POINTER_GRAB;
   int dx=x-settings_origin(s);
   if(s->settings_tab==0){
     int wi=widget_hit_at(s,x,y);if(wi>=0){struct widget_hit*r=s->widget_hits+wi;return r->z<0&&x>=r->x+r->w-26&&y<r->y+28?POINTER_HAND:POINTER_GRAB;}if(widget_heading_at(s,x,y))return POINTER_GRAB;
     if(widget_visible(s,x,y)&&(in_rect(dx,y+s->widget_scroll_y,510,108,70,26)||(s->widget_selected&&in_rect(dx,y+s->widget_scroll_y,450,s->widget_metrics[2]+6,112,28))))return POINTER_HAND;
     return POINTER_DEFAULT;
   }
   if(dx<20||dx>=580)return POINTER_DEFAULT;
   int row=settings_body_row(s,y);if(row>=0){struct setting_hit*r=setting_by_row(s,row);return r&&!setting_enabled_at(s,r->code)?POINTER_DEFAULT:POINTER_HAND;}
   if(s->settings_tab==7&&in_rect(dx,y,440,112,140,30))return POINTER_HAND;
   if(s->settings_tab==1||s->settings_tab==5){if(y>=164&&y<164+settings_rows(s)*40)return POINTER_HAND;}
   if((s->settings_tab==2&&y>=128&&y<588)||(s->settings_tab==3&&y>=168&&y<372)||(s->settings_tab==4&&y>=232&&y<280)||(s->settings_tab==6&&y>=156&&y<492)||(s->settings_tab==7&&y>=378+wallpaper_preview_height(s)-224&&y<570+wallpaper_preview_height(s)-224)||(s->settings_tab==8&&y>=116&&y<516)||(s->settings_tab==9&&y>=128&&y<352))return POINTER_HAND;
   return POINTER_DEFAULT;
 }
 int z=zone(s,x,y);
 if(s->mode==1){if(s->start_scroll_drag)return POINTER_GRABBING;if(z==92)return POINTER_GRAB;if(z==90||z==91||(z>=100&&z<644&&z-100<s->folder_count+s->result_count))return POINTER_HAND;return POINTER_DEFAULT;}
 if(s->mode==2){int fy=runner_bottom(s)?s->height-60:0;return z>=200||in_rect(x,y,s->width-52,fy+18,36,24)?POINTER_HAND:POINTER_DEFAULT;}
 if(s->mode==0&&z>=1000){int i=(z-1000)/128;if(i>=s->module_count)return POINTER_DEFAULT;
   int id=s->module_id[i];return id==M_START||id==M_RUNNER||id==M_TASKS||id==M_TRAY||(id==M_WORKSPACES&&!ipc_workspace_read_only())||id==M_SETTINGS||(id==M_LANGUAGE&&s->display&&ipc_keyboard_layout_cycle_can())||id==M_AGENT_HUB||id==M_CLIPBOARD||id==M_CLOCK||(id>=M_CPU&&id<=M_RESOURCES)||id==M_CONTROLS||(id==M_WEATHER&&s->module_w[i]>=24)||id>=M_PLUGIN?POINTER_HAND:POINTER_DEFAULT;}
 if(s->mode==4||s->mode==5||s->mode==6||s->mode==8)return z>=0?POINTER_HAND:POINTER_DEFAULT;
 return POINTER_DEFAULT;
}
static void cursor_update(struct host*s){
 feedback_update(s);
 if(s->inside)pointer_cursor_update(&s->pointer_cursor,s->compositor,s->shm,s->pointer,pointer_role(s),s->scale);
}
static void clip_pointer_update(struct host*s){
 if(s->clip_panel)clip_panel_motion(s->clip_panel,cfg_animation_enabled(MOTION_HOVER),cfg_animation_effective_ms(MOTION_HOVER),cfg_animation_enabled(MOTION_DRAG),cfg_animation_effective_ms(MOTION_DRAG));
 if(s->clip_panel&&clip_panel_pointer(s->clip_panel,s->px,s->py,s->inside,s->clip_pressed,millis(),cfg_animation_enabled(MOTION_HOVER)!=0))s->pending|=REDRAW;
}
void sangui_shm_notice_hide(void);
static bool notice_mode(const struct host*s){return s->mode==80||s->mode==81;}
static void notice_push_event(struct host*s,int kind,int x,int y){
 unsigned n=(s->notice_tail+1)%64;
 // Coalesce consecutive motion, preserve ordered button and leave events.
 if(kind==1&&s->notice_head!=s->notice_tail){unsigned prev=(s->notice_tail+63)%64;if(s->notice_events[prev].kind==1){s->notice_events[prev].x=x;s->notice_events[prev].y=y;s->notice_events[prev].time=millis();return;}}
 if(n==s->notice_head){s->notice_head=s->notice_tail=0;n=1;kind=7;s->pointer_pressed=s->notice_right_pressed=false;}
 s->notice_events[s->notice_tail].kind=kind;s->notice_events[s->notice_tail].x=x;s->notice_events[s->notice_tail].y=y;s->notice_events[s->notice_tail].time=millis();
 s->notice_tail=n;s->pending|=REDRAW;
}
static void notice_event(struct host*s,int kind){notice_push_event(s,kind,s->px,s->py);}
static void notice_axis_emit(struct host*s,double value,bool wheel){
 double pixels=CLAMP(value*(wheel?3.:1.)+s->notice_axis_remainder,-2048.,2048.);int n=(int)lround(pixels);s->notice_axis_remainder=pixels-n;
 if(n)notice_push_event(s,wheel?8:9,n,0);
}

static void pointer_enter(void *d, struct wl_pointer *p, uint32_t serial, struct wl_surface *surface, wl_fixed_t x, wl_fixed_t y) {
    (void)p; (void)serial;
    struct host *s = d;
    if(s->launcher_closing)return;
    s->inside = surface == s->surface;s->pointer_cursor.serial=s->inside?serial:0;
    int old_x=s->px,old_y=s->py;
    s->px = wl_fixed_to_int(x); s->py = wl_fixed_to_int(y)-s->open_offset;
    if(cc_input_active(s)&&s->cc_pressed&&(old_x!=s->px||old_y!=s->py))s->pending|=REDRAW;if(s->mode==DESKTOP_SURFACE_MODE||s->mode==DESKTOP_EDITOR_MODE){cursor_update(s);return;}if(s->mode==72){clip_pointer_update(s);cursor_update(s);return;}if(notice_mode(s)){notice_event(s,1);cursor_update(s);return;}if(s->mode==7&&!s->settings_chooser)editor_event(s,5);hover_update(s);cursor_update(s);
}
static void pointer_leave(void *d, struct wl_pointer *p, uint32_t serial, struct wl_surface *surface) { (void)p; (void)serial; (void)surface; struct host*s=d;embedded_input_drag_cancel(s);s->scroll_axis_x=s->scroll_axis_y=0;s->scroll_axis_source_valid=false;s->gallery_axis=0;s->gallery_axis_source_known=false;s->weather_axis=0;s->weather_axis_source_known=false;s->agenda_axis_value=0;s->notice_axis=s->notice_axis_remainder=0;s->tray_axis=0;s->tray_menu_pressed=false;s->tray_press_token=0;s->inside=false;s->control_down=false;s->dropdown_axis_delta=s->plugin_axis=s->prefs_axis_delta=s->settings_place_axis=s->update_axis_delta=0;s->axis_direct=false;s->language_press_instance=s->language_click_instance=0;if(s->mode==3&&s->embedded_display[11]){sangui_shm_embedded_display_drag_end(0,s->embedded_display,G_N_ELEMENTS(s->embedded_display));s->pending|=REDRAW;}if(s->mode==DESKTOP_SURFACE_MODE||s->mode==DESKTOP_EDITOR_MODE){if(s->pointer_pressed){s->pointer_pressed=false;editor_event(s,6);}pointer_cursor_leave(&s->pointer_cursor);return;}feedback_update(s);if(s->home_drag_armed){s->home_drag_suppress=true;home_drag_cancel(s);}if(s->mode==1){s->start_scroll_drag=false;s->start_press_active=false;}if(settings_picker_native(s))s->settings_native_down=false;if(s->mode==7&&!s->editor_down&&!s->settings_chooser)editor_event(s,6);if(s->mode==150)s->pointer_pressed=false;if(s->mode==170||s->mode==171||s->mode==210||s->mode==220||s->mode==230){s->pointer_pressed=false;editor_event(s,4);}if(s->mode==85){s->pointer_pressed=false;editor_event(s,4);}if(s->mode==71){s->agent_pressed=false;s->agent_axis=s->agent_axis_remainder=0;}if(cc_input_active(s)){s->cc_pressed=false;s->pending|=REDRAW;}pointer_cursor_leave(&s->pointer_cursor);if(s->mode==72){s->clip_pressed=false;s->clip_click_valid=false;clip_pointer_update(s);return;}if(notice_mode(s)){s->hover_zone=-1;notice_event(s,4);return;}if(!s->pointer_pressed&&s->mode==3){if(s->widget_dragged)s->pending|=REDRAW;s->pressed_widget=0;s->widget_dragged=false;s->widget_zone=-1;}hover_update(s); }
static void pointer_motion(void *d, struct wl_pointer *p, uint32_t t, wl_fixed_t x, wl_fixed_t y) {
    (void)p; (void)t;
    struct host *s = d;
    if(s->launcher_closing)return;
    s->px = wl_fixed_to_int(x); s->py = wl_fixed_to_int(y)-s->open_offset;
    if(s->language_press_instance&&(abs(s->px-s->press_x)>8||abs(s->py-s->press_y)>8||language_instance_at(s,s->px,s->py)!=s->language_press_instance))s->language_press_instance=0;
    if(s->mode==3&&s->embedded_display[11]){int dx=s->px-s->embedded_drag_x,dy=s->py-s->embedded_drag_y;if(s->embedded_drag_moved||abs(dx)>=3||abs(dy)>=3){s->embedded_drag_moved=true;if(sangui_shm_embedded_display_drag_move(dx,dy,s->height,s->embedded_display,G_N_ELEMENTS(s->embedded_display)))s->pending|=REDRAW;}cursor_update(s);return;}
    if(s->mode==DESKTOP_EDITOR_MODE){if(s->pointer_pressed)editor_event(s,2);cursor_update(s);return;}
    if(s->mode==DESKTOP_SURFACE_MODE){cursor_update(s);return;}
    if(s->home_drag_armed&&!s->home_drag_keyboard){home_drag_motion(s);if(s->home_drag_active){cursor_update(s);return;}}
    if(s->start_scroll_drag){start_scrollbar_move(s,s->py);cursor_update(s);return;}
    if(s->settings_chooser){cursor_update(s);return;}
    if(s->mode==72){clip_pointer_update(s);cursor_update(s);return;}
    if(notice_mode(s)){
      if(s->mode==80&&!s->pointer_pressed&&!s->notice_right_pressed){int hit=-1;for(int i=s->cursor_hit_count-1;i>=0;i--)if(in_rect(s->px,s->py,s->cursor_hits[i].x,s->cursor_hits[i].y,s->cursor_hits[i].w,s->cursor_hits[i].h)){hit=i;break;}if(hit==s->hover_zone){cursor_update(s);return;}s->hover_zone=hit;}
      notice_event(s,1);cursor_update(s);return;
    }
    if(s->mode==3&&s->input_slider_drag){embedded_input_drag(s);cursor_update(s);return;}
    if(s->mode==3&&s->opacity_drag){slider_update(s,s->px);cursor_update(s);return;}
    if(s->mode==82){hover_update(s);cursor_update(s);return;}
    if(s->mode==150||s->mode==170||s->mode==171||s->mode==210||s->mode==220||s->mode==230){cursor_update(s);return;}
    if(s->mode==85){if(s->pointer_pressed)editor_event(s,2);return;}
    if(s->mode==70){cursor_update(s);editor_event(s,27);return;}
    if(s->mode==71){cursor_update(s);return;}
    if(s->mode==7){cursor_update(s);editor_event(s,s->editor_down?2:5);return;}
    if(s->pointer_pressed&&s->mode==3&&s->settings_tab==0&&(s->pressed_widget||s->widget_zone>=0)&&(abs(s->px-s->press_x)>6||abs(s->py-s->press_y)>6)){s->widget_dragged=true;s->pending|=REDRAW;}
    if(s->pointer_pressed&&s->pressed_task[0]&&(s->task_dragged||abs(s->px-s->press_x)>8||abs(s->py-s->press_y)>8)){s->task_dragged=true;s->pending|=REDRAW;cursor_update(s);return;}
    if(s->pressed_tray&&(abs(s->px-s->press_x)>6||abs(s->py-s->press_y)>6)){s->tray_dragged=true;s->pending|=REDRAW;}
    hover_update(s);cursor_update(s);
}
static void pointer_button(void *d, struct wl_pointer *p, uint32_t serial, uint32_t t, uint32_t button, uint32_t state) {
    (void)p; (void)serial; (void)t;
    struct host *s = d;
    if(s->launcher_closing)return;
    if(s->mode==0){
      if(button==0x110&&state==WL_POINTER_BUTTON_STATE_PRESSED){s->language_click_instance=0;s->language_press_instance=s->inside?language_instance_at(s,s->px,s->py):0;}
      else if(button==0x110&&state==WL_POINTER_BUTTON_STATE_RELEASED){
        int target=s->inside?language_instance_at(s,s->px,s->py):0;
        s->language_click_instance=target>0&&target==s->language_press_instance&&abs(s->px-s->press_x)<=8&&abs(s->py-s->press_y)<=8?target:0;
        s->language_press_instance=0;
      }else if(state==WL_POINTER_BUTTON_STATE_PRESSED)s->language_press_instance=s->language_click_instance=0;
    }
    if(s->mode==DESKTOP_SURFACE_MODE||s->mode==DESKTOP_EDITOR_MODE){if(button==0x110){if(state==WL_POINTER_BUTTON_STATE_PRESSED&&s->inside){s->pointer_pressed=true;editor_event(s,1);}else if(state==WL_POINTER_BUTTON_STATE_RELEASED&&s->pointer_pressed){s->pointer_pressed=false;editor_event(s,3);}cursor_update(s);}return;}
    if(state==WL_POINTER_BUTTON_STATE_PRESSED)paste_cancel(s);
    if(start_home_active(s)&&button==0x110&&state==WL_POINTER_BUTTON_STATE_PRESSED)s->home_pressed_generation=s->inside?s->home_painted_generation:0;
    if(s->mode==2&&!s->app_context&&(button==0x110||button==0x111)&&state==WL_POINTER_BUTTON_STATE_PRESSED){s->runner_press_index=s->inside?runner_pick(s,s->px,s->py):-1;s->runner_pressed_gen=s->runner_painted_gen==s->runner_generation?s->runner_generation:0;}
    if(start_home_active(s)&&s->home_view==0&&button==0x110){
      if(state==WL_POINTER_BUTTON_STATE_PRESSED){home_drag_cancel(s);s->home_drag_suppress=false;int click=home_drag_hit(s,s->px,s->py);if(click>=0&&s->inside&&!s->home_pending&&!s->home_folder_anim_view){s->home_drag_x=s->px;s->home_drag_y=s->py;home_drag_start(s,click,false);}}
      else {if(s->home_drag_active){home_drag_motion(s);if(s->inside)home_drag_commit(s);else home_drag_cancel(s);s->pointer_pressed=false;s->home_drag_suppress=false;cursor_update(s);return;}if(s->home_drag_suppress||(s->home_drag_armed&&home_drag_hit(s,s->px,s->py)!=s->home_drag_source)||(!s->home_drag_armed&&home_drag_hit(s,s->px,s->py)>=0)){home_drag_cancel(s);s->home_drag_suppress=false;s->pointer_pressed=false;return;}home_drag_cancel(s);}
    }
    if(s->mode==1&&!start_home_active(s)&&!s->app_context&&(button==0x110||button==0x111)){
      if(state==WL_POINTER_BUTTON_STATE_PRESSED){
        if(button==0x110&&start_scrollbar_hit(s,s->px,s->py)){StartThumb t=start_grid_thumb(start_layout(s),start_scroll_hit_pixel(s));s->start_scroll_drag=true;s->start_press_active=false;s->start_thumb_anchor=(s->py>=t.y&&s->py<t.y+t.height)?s->py-t.y:t.height/2;start_scrollbar_move(s,s->py);cursor_update(s);return;}
        s->start_press_active=true;s->start_press_pick=start_grid_pick(s,s->px,s->py);s->start_press_pixel=start_scroll_hit_pixel(s);
      }else if(state==WL_POINTER_BUTTON_STATE_RELEASED){
        if(s->start_scroll_drag){s->start_scroll_drag=false;s->start_press_active=false;s->pointer_pressed=false;cursor_update(s);return;}
        int pick=start_grid_pick(s,s->px,s->py);bool valid=s->start_press_active&&s->start_press_pick==pick&&s->start_press_pixel==start_scroll_hit_pixel(s);int old=s->start_press_pick;s->start_press_active=false;s->start_press_pick=-1;
        if((pick>=0||old>=0)&&!valid){s->pointer_pressed=false;return;}
      }
    }

    if(settings_picker_native(s)){
      if(button==0x110){
        if(state==WL_POINTER_BUTTON_STATE_PRESSED&&s->inside){s->settings_native_down=true;s->press_x=s->px;s->press_y=s->py;s->settings_native_target=file_chooser_native_target?file_chooser_native_target(s->settings_chooser,s->px,s->py):0;}
        else if(state==WL_POINTER_BUTTON_STATE_RELEASED){bool activate=s->settings_native_down&&s->inside&&abs(s->px-s->press_x)<=6&&abs(s->py-s->press_y)<=6;s->settings_native_down=false;
          if(activate){int release=file_chooser_native_target?file_chooser_native_target(s->settings_chooser,s->px,s->py):0;activate=release>0&&release==s->settings_native_target;}
          if(activate&&file_chooser_native_click&&file_chooser_native_click(s->settings_chooser,s->press_x,s->press_y))s->pending|=REDRAW;
        }
      }return;
    }
    if(s->mode!=3&&s->settings_chooser)return;
    bool control_valid=true;
    if(feedback_mode(s)&&button==0x110){struct control_rect r=control_at(s,s->px,s->py);
      if(state==WL_POINTER_BUTTON_STATE_PRESSED){s->control_pressed=r;s->control_down=r.w>0;}
      else {control_valid=s->control_down&&control_equal(r,s->control_pressed);s->control_down=false;}
      feedback_update(s);
    }
    if(notice_mode(s)){
      bool down=state==WL_POINTER_BUTTON_STATE_PRESSED;
      if(button==0x110){if(down&&s->inside&&!s->notice_axis){s->pointer_pressed=true;notice_event(s,2);}else if(!down&&s->pointer_pressed){s->pointer_pressed=false;notice_event(s,3);}}
      if(button==0x111){if(down&&s->inside){s->notice_right_pressed=true;notice_event(s,5);}else if(!down&&s->notice_right_pressed){s->notice_right_pressed=false;notice_event(s,6);}}
      return;
    }
    if(s->mode==82){if(button==0x110){if(!s->inside){s->px=s->py=-1;}editor_event(s,state==WL_POINTER_BUTTON_STATE_PRESSED?1:2);}else if(state==WL_POINTER_BUTTON_STATE_PRESSED){s->pending|=CLOSED;}return;}
    if(button==0x110&&(s->device_pressed||(state==WL_POINTER_BUTTON_STATE_PRESSED&&device_body_at(s,s->px,s->py)))){
      if(state==WL_POINTER_BUTTON_STATE_PRESSED){s->device_pressed=true;s->cc_pressed=s->inside&&s->control_down;s->cc_press_token=s->cc_render_token;s->press_x=s->px;s->press_y=s->py;}
      else {s->device_pressed=false;s->cc_click_valid=control_valid&&s->cc_pressed&&s->inside&&device_body_at(s,s->px,s->py)&&s->cc_press_token==s->cc_render_token;s->cc_pressed=false;s->pending|=REDRAW;if(s->cc_click_valid){s->click_x=s->px;s->click_y=s->py;s->click_button=button;s->pending|=CLICK;}}
      return;
    }
    if(s->mode==83){
      if(button!=0x110)return;
      if(state==WL_POINTER_BUTTON_STATE_PRESSED){s->cc_pressed=s->inside&&s->control_down;s->cc_press_token=s->cc_render_token;s->press_x=s->px;s->press_y=s->py;}
      else {s->cc_click_valid=control_valid&&s->cc_pressed&&s->inside&&s->cc_press_token==s->cc_render_token;s->cc_pressed=false;s->pending|=REDRAW;if(s->cc_click_valid){s->click_x=s->px;s->click_y=s->py;s->click_button=button;s->pending|=CLICK;}}
      return;
    }
    if(s->mode==170||s->mode==171||s->mode==210||s->mode==220||s->mode==230){
      if(button==0x110&&s->inside){if(s->mode==230&&state==WL_POINTER_BUTTON_STATE_PRESSED&&s->editor_entry_active&&input_click(s,s->px,s->py)){s->pointer_pressed=false;return;}s->pointer_pressed=state==WL_POINTER_BUTTON_STATE_PRESSED;editor_event(s,s->pointer_pressed?1:3);}
      else s->pointer_pressed=false;
      return;
    }
    if(s->mode==150){
      if(button==0x110&&s->inside){
        if(state==WL_POINTER_BUTTON_STATE_PRESSED){if(input_click(s,s->px,s->py))return;s->pointer_pressed=true;}
        else if(s->pointer_pressed){s->pointer_pressed=false;editor_event(s,3);}
      }else s->pointer_pressed=false;
      return;
    }
    if(s->mode==85){if(button==0x110){s->pointer_pressed=state==WL_POINTER_BUTTON_STATE_PRESSED;if(!s->inside){s->px=s->py=-1;}editor_event(s,s->pointer_pressed?1:3);}return;}
    if(s->mode==70){if(s->inside&&button==0x110&&state==WL_POINTER_BUTTON_STATE_PRESSED)editor_event(s,26);return;}
    if(s->mode==71){
      if(button!=0x110)return;
      if(state==WL_POINTER_BUTTON_STATE_PRESSED){s->agent_pressed=false;if(s->agent_shift||s->agent_axis||!s->inside)return;
        if(s->editor_entry_active&&input_click(s,s->px,s->py))return;
        s->agent_pressed=s->control_down;s->agent_press_revision=s->agent_render_revision;s->press_x=s->px;s->press_y=s->py;return;}
      if(control_valid&&s->agent_pressed&&!s->agent_shift&&s->inside&&s->agent_press_revision==s->agent_render_revision&&abs(s->px-s->press_x)<=6&&abs(s->py-s->press_y)<=6)editor_event(s,26);
      s->agent_pressed=false;return;
    }
    if(s->mode==74||s->mode==76||s->mode==77){
      if(s->mode==74&&button==0x110&&(s->agenda_remote_phase==2||s->agenda_remote_phase==3)){
        if(state==WL_POINTER_BUTTON_STATE_PRESSED)s->agenda_remote_pressed=agenda_remote_ready(s,s->agenda_remote_phase)?s->agenda_remote_generation:0;
        else if(state==WL_POINTER_BUTTON_STATE_RELEASED){bool accepted=s->agenda_remote_pressed&&s->agenda_remote_pressed==s->agenda_remote_generation&&agenda_remote_ready(s,s->agenda_remote_phase);s->agenda_remote_pressed=0;if(!accepted)return;}
      }
      if(button==0x110&&state==WL_POINTER_BUTTON_STATE_RELEASED){if((s->mode==74||s->mode==77)&&s->inside&&s->editor_entry_active&&input_click(s,s->px,s->py))return;if(control_valid){s->click_x=s->px;s->click_y=s->py;s->click_button=button;s->pending|=CLICK;}}return;}
    if(s->mode==1&&state==WL_POINTER_BUTTON_STATE_PRESSED)start_code_event(s,0,false);
    if(s->mode==7){if(button==0x110){if(s->editor_entry_active&&input_click(s,s->px,s->py))return;s->editor_down=state==WL_POINTER_BUTTON_STATE_PRESSED;editor_event(s,s->editor_down?1:3);}return;}
    if(s->mode==72){
      if(button!=0x110)return;
      struct clip_target hit=clip_panel_hit(s->clip_panel,s->px,s->py,millis());
      if(state==WL_POINTER_BUTTON_STATE_PRESSED){
        s->clip_pressed=s->inside&&hit.action!=0;s->clip_press_target=hit;s->clip_press_revision=s->clip_render_revision;
        s->press_x=s->px;s->press_y=s->py;clip_pointer_update(s);return;
      }
      struct host*owner=clipboard_owner(s->popup_parent);bool valid=owner&&shell_clip_click_valid(s->clip_pressed,s->inside,s->clip_press_revision,s->clip_render_revision,owner->clipboard.revision,s->clip_press_target,hit);
      s->clip_pressed=false;clip_pointer_update(s);if(!valid)return;
      if(hit.action==3&&input_click(s,s->px,s->py))return;
      s->clip_click_target=hit;s->click_x=s->px;s->click_y=s->py;s->click_button=button;s->clip_click_valid=true;s->pending|=CLICK;return;
    }
    if(button==0x110){s->pointer_pressed=state==WL_POINTER_BUTTON_STATE_PRESSED;if(start_home_active(s))s->pending|=REDRAW;}
    if(s->mode==3&&button==0x110){
      if(s->settings_tab==SG_INPUT&&!settings_content_hidden(s)){
        if(state==WL_POINTER_BUTTON_STATE_PRESSED&&s->display&&s->inside&&s->embedded_input[8]==2&&s->embedded_input[12]!=1){int id=s->embedded_input[9],target=embedded_input_target(s,s->px,s->py);if((id==0||id==6||id==9||id==10)&&target>=2900&&target<=5000){s->input_slider_drag=true;s->settings_press_active=false;s->settings_press_cancelled=false;embedded_input_drag(s);cursor_update(s);return;}}
        if(state==WL_POINTER_BUTTON_STATE_RELEASED&&s->input_slider_drag){embedded_input_drag(s);s->input_slider_drag=false;s->pending|=REDRAW;cursor_update(s);return;}
      }
      if(s->settings_tab==SG_PHYSICAL_DISPLAYS&&!settings_content_hidden(s)){
        if(state==WL_POINTER_BUTTON_STATE_PRESSED&&s->inside&&sangui_shm_embedded_display_drag_begin(embedded_display_target(s,s->px,s->py),s->height,s->embedded_display,G_N_ELEMENTS(s->embedded_display))){s->embedded_drag_x=s->px;s->embedded_drag_y=s->py;s->embedded_drag_moved=false;s->settings_press_active=false;s->settings_press_cancelled=true;s->pending|=REDRAW;cursor_update(s);return;}
        if(state==WL_POINTER_BUTTON_STATE_RELEASED&&s->embedded_display[11]){sangui_shm_embedded_display_drag_end(s->inside,s->embedded_display,G_N_ELEMENTS(s->embedded_display));s->settings_press_cancelled=false;s->pending|=REDRAW;cursor_update(s);return;}
      }
      if(s->settings_tab==SG_PANEL&&state==WL_POINTER_BUTTON_STATE_PRESSED){widget_scroll_freeze(s);s->widget_cancel_release=false;}
      if(workspace_page(s)&&state==WL_POINTER_BUTTON_STATE_PRESSED)workspace_scroll_freeze(s);
      if(state==WL_POINTER_BUTTON_STATE_RELEASED&&s->widget_cancel_release){s->widget_cancel_release=false;s->settings_press_active=false;s->pending&=~CLICK;return;}
      if(state==WL_POINTER_BUTTON_STATE_PRESSED&&s->inside){
        s->settings_press_cancelled=false;int target=zone(s,s->px,s->py);s->settings_pressed=target;s->games_press_state=s->games_present_state;s->games_pressed_generation=settings_present_matches(s,SG_GAMING)?s->games_generation:0;s->workspace_press_generation=s->workspace_generation;s->settings_pressed_page=s->settings_tab;s->prefs_pressed_revision=s->prefs.revision;s->places_pressed_revision=config_revision;s->plugin_pressed_revision=plugin_settings_revision(s->plugin_settings);s->update_pressed_revision=updates_revision();s->google_pressed_revision=google_settings_ui_revision(s->google_settings);s->google_pressed_scroll=s->setting_dropdown_scroll_painted;s->settings_pressed_place_id[0]=0;if(target>=24100&&target<24148){settings_places_stop(s);g_strlcpy(s->settings_pressed_place_id,s->settings_place_ids[(target-24100)/4],sizeof s->settings_pressed_place_id);}
        s->settings_press_active=target>=20000||s->settings_tab!=SG_PANEL;
        if(s->settings_press_active)s->pending|=REDRAW;
      }else if(state==WL_POINTER_BUTTON_STATE_RELEASED&&s->settings_press_cancelled){s->settings_press_cancelled=false;s->settings_press_active=false;s->pending|=REDRAW;return;
      }else if(state==WL_POINTER_BUTTON_STATE_RELEASED&&s->settings_press_active){
        int target=zone(s,s->px,s->py),pressed=s->settings_pressed;s->settings_press_active=false;s->pending|=REDRAW;
        if(!s->opacity_drag&&(!s->inside||target!=pressed||(target>=29000&&target<29200&&s->workspace_press_generation!=s->workspace_generation)||s->settings_pressed_page!=s->settings_tab||(s->settings_tab==SG_PLUGINS&&s->plugin_pressed_revision!=plugin_settings_revision(s->plugin_settings))||(s->settings_tab==SG_UPDATES&&s->update_pressed_revision!=updates_revision())||(s->settings_tab==SG_GOOGLE_CALENDAR&&s->google_pressed_revision!=google_settings_ui_revision(s->google_settings))||(s->settings_tab==SG_PLACES&&s->places_pressed_revision!=config_revision)||(target>=27000&&s->prefs_pressed_revision!=s->prefs.revision)||(target>=24100&&target<24148&&strcmp(s->settings_pressed_place_id,s->settings_place_ids[(target-24100)/4]))))return;
      }
      if(state==WL_POINTER_BUTTON_STATE_PRESSED&&s->inside&&!s->setting_dropdown&&!setting_popup_closing_hit(s,s->px,s->py)){
        struct setting_hit*r=setting_hit_at(s,s->px,s->py);
        if(r&&r->kind==SETTING_SLIDER&&s->px<=r->x+8+slider_width(r)+8){s->opacity_drag=r->code;s->opacity_original=setting_value(r->code,s->widget_selected);s->selected=r->row;slider_update(s,s->px);cursor_update(s);return;}
      }
      if(state==WL_POINTER_BUTTON_STATE_RELEASED&&s->opacity_drag){slider_update(s,s->px);if(setting_value(s->opacity_drag,s->widget_selected)!=s->opacity_original)cfg_save();s->opacity_drag=0;s->setting_visual=true;s->pending|=REDRAW;cursor_update(s);return;}
    }
    if(!s->menu&&s->mode==0&&s->inside&&state==WL_POINTER_BUTTON_STATE_PRESSED){
      int hover=task_hit_at(s,s->px);if(hover>=0)snprintf(s->hover_block,sizeof s->hover_block,"%s",s->task_hits[hover].key);
    }
    if(s->mode==4){
      if(button!=0x110)return;int pick=tray_menu_pick(s,s->px,s->py);
      if(state==WL_POINTER_BUTTON_STATE_PRESSED){s->tray_menu_pressed=s->inside&&tray_presented_current(s)&&!s->tray_axis&&pick>=0;s->tray_press_generation=tray_menu_generation();s->tray_press_pick=pick;s->press_x=s->px;s->press_y=s->py;return;}
      if(s->tray_menu_pressed&&s->inside&&tray_presented_current(s)&&s->tray_press_generation==tray_menu_generation()&&pick==s->tray_press_pick&&abs(s->px-s->press_x)<=6&&abs(s->py-s->press_y)<=6){s->tray_click_generation=tray_menu_generation();s->tray_click_pick=pick;s->click_x=s->px;s->click_y=s->py;s->click_button=button;s->pending|=CLICK;}s->tray_menu_pressed=false;return;
    }
    if(s->mode==6&&button>=0x110&&button<=0x112){
      int pick=overflow_slot(s,s->px,s->py);uint64_t token=s->inside?tray_token(1,pick):0;
      if(state==WL_POINTER_BUTTON_STATE_PRESSED){s->tray_press_token=0;if(!tray_presented_current(s)||s->tray_axis||!token)return;s->tray_press_token=token;s->tray_press_button=button;s->press_x=s->px;s->press_y=s->py;}
      else if(!(button==0x110&&s->pressed_tray&&(s->tray_dragged||abs(s->px-s->press_x)>6||abs(s->py-s->press_y)>6))){if(!tray_presented_current(s)||!token||s->tray_press_token!=token||s->tray_press_button!=button){s->tray_press_token=0;s->pressed_tray=0;s->tray_dragged=false;return;}}
    }
    if(s->inside&&button==0x110&&state==WL_POINTER_BUTTON_STATE_PRESSED){
      s->pressed_widget=0;s->widget_dragged=false;s->widget_zone=-1;
      if(s->toplevel&&s->seat){
        uint32_t edge=0;if(s->px<6)edge|=4;else if(s->px>=s->width-6)edge|=8;if(s->py<6)edge|=1;else if(s->py>=s->height-6)edge|=2;
        if(edge){xdg_toplevel_resize(s->toplevel,s->seat,serial,edge);return;}
        if(s->py<44&&s->px<s->width-44&&(s->mode!=3||settings_nav_hit(s,s->px,s->py)<0)){xdg_toplevel_move(s->toplevel,s->seat,serial);return;}
      }
      s->press_x=s->px;s->press_y=s->py;s->pressed_task[0]=0;s->task_dragged=false;s->pressed_tray=0;s->tray_dragged=false;s->pressed_widget=0;s->widget_dragged=false;s->widget_zone=-1;
      if(s->mode==3&&s->settings_tab==0){int pick=widget_hit_at(s,s->px,s->py);if(pick>=0){s->pressed_widget=s->widget_hits[pick].id;s->widget_zone=s->widget_hits[pick].z;}else if(widget_heading_at(s,s->px,s->py))s->widget_zone=widget_zone_at(s,s->px,s->py);}
      if(s->mode==0){s->pressed_tray=tray_token(0,tray_panel_slot(s,s->px,s->py));s->hover_tray_block=s->pressed_tray;}
      else if(s->mode==6)s->pressed_tray=tray_token(1,overflow_slot(s,s->px,s->py));
      int i=task_hit_at(s,s->px);if(!s->menu&&i>=0){snprintf(s->pressed_task,sizeof s->pressed_task,"%s",s->task_hits[i].key);s->task_press_offset=s->px-s->task_hits[i].x;s->pending|=REDRAW;}
    }
    if(!s->inside&&button==0x110&&state==WL_POINTER_BUTTON_STATE_RELEASED){if(s->pressed_task[0])s->pending|=REDRAW;s->pressed_task[0]=0;s->task_dragged=false;}
    if(s->inside&&button==0x110&&state==WL_POINTER_BUTTON_STATE_RELEASED&&input_click(s,s->px,s->py))return;
    if ((s->inside||(button==0x110&&(s->pressed_tray||s->pressed_widget||(s->mode==3&&s->widget_zone>=0)))) && (button>=0x110&&button<=0x112) && state == WL_POINTER_BUTTON_STATE_RELEASED) {
        s->workspace_click_generation=workspace_presentation_matches(s)?s->workspace_generation:0;s->click_x=s->px;s->click_y=s->py;s->click_button=button;
        if(start_home_active(s)){s->home_activation_generation=button==0x110?s->home_pressed_generation:s->home_painted_generation;s->home_pressed_generation=0;}
        if(s->mode==2&&!s->app_context){s->runner_click_index=runner_pick(s,s->px,s->py);s->runner_click_gen=s->runner_painted_gen==s->runner_generation&&s->runner_pressed_gen==s->runner_generation&&s->runner_press_index==s->runner_click_index?s->runner_generation:0;s->runner_pressed_gen=0;}
        s->pending|=CLICK;
    }
}
int32_t sangui_shm_designer_library_count(void);
static int update_scroll_viewport(struct host*s){return MAX(0,s->height-436-38);}
static void update_scroll_tick(struct host*s){
 int content=sangui_shm_host_update_content(),viewport=update_scroll_viewport(s);s->update_scroll_target=sangui_shm_list_scroll_clamp(s->update_scroll_target,content,viewport);
 if(cfg_animation_scheme()>=2||!cfg_animation_enabled(MOTION_HOVER)){s->update_scroll=s->update_scroll_target;s->update_scroll_active=false;}
 else if(s->update_scroll_active){s->update_scroll=sangui_shm_list_scroll_sample(s->update_scroll_from,s->update_scroll_target,millis()-s->update_scroll_at,cfg_animation_effective_ms(MOTION_HOVER),content,viewport);s->update_scroll_active=s->update_scroll!=s->update_scroll_target;}
 else s->update_scroll=sangui_shm_list_scroll_clamp(s->update_scroll,content,viewport);
}
static void update_scroll_delta(struct host*s,double delta,bool direct){
 if(!delta)return;update_scroll_tick(s);direct=direct||cfg_animation_scheme()>=2||!cfg_animation_enabled(MOTION_HOVER);settings_scroll_cancel_press(s);s->pending&=~CLICK;int content=sangui_shm_host_update_content(),viewport=update_scroll_viewport(s);
 s->update_scroll_from=s->update_scroll;s->update_scroll_target=sangui_shm_list_scroll_target(s->update_scroll,s->update_scroll_target,CLAMP(delta,-480.,480.),content,viewport,direct);s->update_scroll_at=millis();s->update_scroll_active=!direct&&s->update_scroll!=s->update_scroll_target;
 if(!s->update_scroll_active)s->update_scroll=s->update_scroll_target;s->pending|=REDRAW;
}
static void agenda_axis_emit(struct host*s,int64_t raw,bool direct){
 if(!raw)return;int32_t v=(int32_t)CLAMP(raw,-1048576LL,1048576LL);uint32_t kind=(v<0?5u:6u)|(((uint32_t)v&0x7FFFFFu)<<8)|(direct?0x80000000u:0u);editor_event(s,kind);
}
static void pointer_axis(void *d, struct wl_pointer *p, uint32_t t, uint32_t axis, wl_fixed_t value) {
 (void)p;(void)t;struct host*s=d;if(s->launcher_closing)return;
 if(settings_picker_native(s)){if(axis==WL_POINTER_AXIS_VERTICAL_SCROLL&&value)settings_native_input(s,value<0?FILE_PICK_SCROLL_UP:FILE_PICK_SCROLL_DOWN,NULL);return;}
 if(s->settings_chooser)return;
 if(s->mode==82&&(axis==WL_POINTER_AXIS_VERTICAL_SCROLL||axis==WL_POINTER_AXIS_HORIZONTAL_SCROLL)){
   if(value){double v=wl_fixed_to_double(value);if(p&&wl_proxy_get_version((struct wl_proxy*)p)>=5){if(axis==WL_POINTER_AXIS_HORIZONTAL_SCROLL)s->scroll_axis_x+=v;else s->scroll_axis_y+=v;}else group_scroll_input(s,v,false);}return;
 }
 if(s->mode==71&&axis==WL_POINTER_AXIS_VERTICAL_SCROLL){
   if(value&&s->inside&&!s->agent_shift&&s->py>=s->agent_scroll_top&&s->py<s->agent_scroll_bottom){s->agent_pressed=false;s->control_down=false;double delta=wl_fixed_to_double(value);if(p&&wl_pointer_get_version(p)>=5)s->agent_axis=CLAMP(s->agent_axis+delta,-2048.,2048.);else agent_axis_emit(s,delta,false);}return;
 }
 if(s->mode==80&&axis==WL_POINTER_AXIS_VERTICAL_SCROLL){
   if(value&&s->inside&&s->py>=68&&s->py<s->height-8){s->pointer_pressed=false;notice_event(s,7);double delta=wl_fixed_to_double(value);if(p&&wl_pointer_get_version(p)>=5)s->notice_axis=CLAMP(s->notice_axis+delta,-2048.,2048.);else notice_axis_emit(s,delta,false);}
   return;
 }
 if(s->mode==72&&s->clip_panel&&axis==WL_POINTER_AXIS_VERTICAL_SCROLL){
   if(value){s->clip_pressed=false;s->clip_click_valid=false;if(p&&wl_proxy_get_version((struct wl_proxy*)p)>=5)s->scroll_axis_y+=wl_fixed_to_double(value);else if(clip_panel_scroll(s->clip_panel,wl_fixed_to_double(value)))s->pending|=REDRAW;}
   return;
 }
 if(s->mode==3&&s->setting_dropdown&&axis==WL_POINTER_AXIS_VERTICAL_SCROLL){if(value&&p&&wl_pointer_get_version(p)>=5){s->dropdown_axis_delta+=wl_fixed_to_double(value);return;}if(value){double delta=wl_fixed_to_double(value)*(s->axis_direct?1.:3.);double target=sangui_shm_list_scroll_target(s->setting_dropdown_scroll,s->setting_dropdown_scroll_target,delta,setting_popup_count(s)*28,setting_popup_viewport(s,s->setting_dropdown),s->axis_direct);setting_scroll_set(s,target,s->axis_direct);}return;}
 if(s->mode==83||device_body_at(s,s->px,s->py)){if(value){s->cc_pressed=false;s->cc_click_valid=false;if(axis==WL_POINTER_AXIS_VERTICAL_SCROLL){s->cc_scroll=CLAMP(s->cc_scroll+(value>0?1:-1),-12,12);s->cc_scroll_pixels=CLAMP(s->cc_scroll_pixels+wl_fixed_to_double(value)*3.,-2048.,2048.);}else if(axis==WL_POINTER_AXIS_HORIZONTAL_SCROLL)s->cc_scroll_horizontal=CLAMP(s->cc_scroll_horizontal+wl_fixed_to_double(value)*3.,-2048.,2048.);s->pending|=REDRAW;}return;}
 if(s->mode==74&&axis==WL_POINTER_AXIS_VERTICAL_SCROLL){if(value){s->control_down=false;s->pending&=~CLICK;}if(p&&wl_pointer_get_version(p)>=5)s->agenda_axis_value=CLAMP(s->agenda_axis_value+(int64_t)value,-1048576LL,1048576LL);else agenda_axis_emit(s,value,false);return;}
 if((s->mode==85||s->mode==150||s->mode==170||s->mode==210||s->mode==220)&&axis==WL_POINTER_AXIS_VERTICAL_SCROLL){if(value)editor_event(s,value<0?5:6);return;}
 if(s->mode==230&&axis==WL_POINTER_AXIS_VERTICAL_SCROLL){if(value){if(s->pointer&&wl_proxy_get_version((struct wl_proxy*)s->pointer)>=5)s->gallery_axis=CLAMP(s->gallery_axis+wl_fixed_to_double(value),-2048.,2048.);else {int oldx=s->px;s->px=(int)CLAMP(wl_fixed_to_double(value)*3.,-2048.,2048.);if(!s->px)s->px=value>0?1:-1;editor_event(s,12);s->px=oldx;}}return;}
 if(s->mode==77&&axis==WL_POINTER_AXIS_VERTICAL_SCROLL){if(value){s->control_down=false;if(s->pointer&&wl_proxy_get_version((struct wl_proxy*)s->pointer)>=5)s->weather_axis=CLAMP(s->weather_axis+wl_fixed_to_double(value),-2048.,2048.);else {int old=s->px;s->px=(int)CLAMP(wl_fixed_to_double(value)*3.,-2048.,2048.);if(!s->px)s->px=value>0?1:-1;editor_event(s,12);s->px=old;}}return;}
 if(s->mode==7&&axis==WL_POINTER_AXIS_VERTICAL_SCROLL){if(value&&!s->settings_chooser)editor_event(s,value<0?8:9);return;}
 if(s->app_context)return;
 if((s->mode==1||s->mode==2)&&axis==WL_POINTER_AXIS_VERTICAL_SCROLL){if(value){double v=wl_fixed_to_double(value);if(p&&wl_proxy_get_version((struct wl_proxy*)p)>=5)s->scroll_axis_y+=v;else if(s->mode==1)start_scroll_input(s,v,false);else runner_scroll_input(s,v,false);}return;}
 if(s->mode==3&&settings_searching(s)&&axis==WL_POINTER_AXIS_VERTICAL_SCROLL){int n=settings_search_refresh(s);s->settings_search_scroll=CLAMP(s->settings_search_scroll+(value>0?1:-1),0,MAX(0,n-settings_search_visible(s)));s->pending|=REDRAW;return;}
 if(s->mode==3&&s->settings_group_menu&&axis==WL_POINTER_AXIS_VERTICAL_SCROLL)return;
 if(workspace_page(s)&&axis==WL_POINTER_AXIS_VERTICAL_SCROLL){if(value&&workspace_scroll_body(s)){double v=wl_fixed_to_double(value);if(p&&wl_proxy_get_version((struct wl_proxy*)p)>=5)s->scroll_axis_y+=v;else workspace_scroll_to(s,v,millis(),false);}return;}
 if(s->mode==3&&s->settings_tab==SG_INPUT&&axis==WL_POINTER_AXIS_VERTICAL_SCROLL){if(value){settings_scroll_cancel_press(s);s->pending&=~CLICK;if(p&&wl_pointer_get_version(p)>=5)s->scroll_axis_y+=wl_fixed_to_double(value);else embedded_input_scroll_to(s,wl_fixed_to_double(value)*3.,millis(),!s->display||!cfg_animation_enabled(MOTION_HOVER)||cfg_animation_scheme()>=2);}return;}
 if(s->mode==3&&s->settings_tab==SG_PLUGINS&&!s->setting_dropdown&&!settings_content_hidden(s)&&axis==WL_POINTER_AXIS_VERTICAL_SCROLL){
   if(value&&plugin_settings_scroll_area(s->plugin_settings,s->px-settings_origin(s),s->py,s->height)){settings_scroll_cancel_press(s);s->pending&=~CLICK;if(p&&wl_pointer_get_version(p)>=5)s->plugin_axis=CLAMP(s->plugin_axis+wl_fixed_to_double(value),-2048.,2048.);else plugin_scroll_delta(s,wl_fixed_to_double(value),true);}return;
 }

 if(s->mode==3&&s->settings_tab==SG_PHYSICAL_DISPLAYS&&axis==WL_POINTER_AXIS_VERTICAL_SCROLL){if(value){settings_scroll_cancel_press(s);s->pending&=~CLICK;if(p&&wl_pointer_get_version(p)>=5)s->scroll_axis_y+=wl_fixed_to_double(value);else embedded_display_scroll_to(s,wl_fixed_to_double(value)*3.,millis(),!s->display||!cfg_animation_enabled(MOTION_HOVER)||cfg_animation_scheme()>=2);}return;}
 if(s->mode==3&&prefs_page(s)&&axis==WL_POINTER_AXIS_VERTICAL_SCROLL){if(s->py>=180&&s->py<s->height-38){settings_scroll_cancel_press(s);s->pending&=~CLICK;if(p&&wl_pointer_get_version(p)>=5)s->prefs_axis_delta+=wl_fixed_to_double(value);else prefs_scroll(s,wl_fixed_to_double(value)*3.,false);}return;}
 if(s->mode==3&&s->settings_tab==SG_UPDATES&&axis==WL_POINTER_AXIS_VERTICAL_SCROLL){if(s->py>=436&&s->py<s->height-38){settings_scroll_cancel_press(s);s->pending&=~CLICK;if(p&&wl_pointer_get_version(p)>=5)s->update_axis_delta+=wl_fixed_to_double(value);else update_scroll_delta(s,wl_fixed_to_double(value)*3.,false);}return;}
 if(s->mode==3&&s->settings_tab==SG_ICONS&&axis==WL_POINTER_AXIS_VERTICAL_SCROLL){if(semantic_settings_scroll(&s->settings_icons,value>0?1:-1))s->pending|=REDRAW;return;}
 if(s->mode==3&&s->settings_tab==SG_PLACES&&!s->settings_place_form&&axis==WL_POINTER_AXIS_VERTICAL_SCROLL){if(s->py>=204&&s->py<s->height-66){settings_scroll_cancel_press(s);s->pending&=~CLICK;if(p&&wl_proxy_get_version((struct wl_proxy*)p)>=5)s->settings_place_axis+=wl_fixed_to_double(value);else settings_places_delta(s,wl_fixed_to_double(value)*3.,false);}return;}
 if(s->mode==3&&s->settings_tab==0&&axis==WL_POINTER_AXIS_VERTICAL_SCROLL){
   if(widget_visible(s,s->px,s->py)&&value){double v=wl_fixed_to_double(value);if(p&&wl_proxy_get_version((struct wl_proxy*)p)>=5)s->scroll_axis_y+=v;else widget_scroll_input(s,v,false);}return;
 }
 if(s->mode==3&&axis==WL_POINTER_AXIS_VERTICAL_SCROLL){
   s->settings_scroll=sangui_shm_host_settings_scroll(settings_page(s),settings_total(s),settings_rows(s),s->settings_scroll,value>0?1:-1);s->pending|=REDRAW;
 }
 if((s->mode==4||s->mode==6)&&axis==WL_POINTER_AXIS_VERTICAL_SCROLL&&!s->pressed_tray){if(value&&s->inside){tray_scroll_cancel_click(s);if(p&&wl_pointer_get_version(p)>=5)s->tray_axis=CLAMP(s->tray_axis+wl_fixed_to_double(value),-2048.,2048.);else tray_scroll_move(s,wl_fixed_to_double(value),millis(),tray_scroll_duration(s),true);}return;}
}
static void pointer_axis_source(void*d,struct wl_pointer*p,uint32_t source){(void)p;struct host*s=d;s->axis_direct=source==WL_POINTER_AXIS_SOURCE_FINGER||source==WL_POINTER_AXIS_SOURCE_CONTINUOUS;s->scroll_axis_source=source;s->scroll_axis_source_valid=true;if(s->mode==230){s->gallery_axis_source=source;s->gallery_axis_source_known=true;}if(s->mode==77){s->weather_axis_source=source;s->weather_axis_source_known=true;}}
static void pointer_axis_frame(void*d,struct wl_pointer*p){
 (void)p;struct host*s=d;
 bool wheel=s->scroll_axis_source_valid&&s->scroll_axis_source==WL_POINTER_AXIS_SOURCE_WHEEL;s->axis_direct=!wheel;
 if(s->dropdown_axis_delta&&s->mode==3&&s->setting_dropdown)pointer_axis(s,NULL,0,WL_POINTER_AXIS_VERTICAL_SCROLL,wl_fixed_from_double(s->dropdown_axis_delta));
 if(s->mode==71&&s->agent_axis){agent_axis_emit(s,s->agent_axis,wheel);s->agent_axis=0;}
 if(s->mode==72&&s->clip_panel&&s->scroll_axis_y){bool changed=wheel?clip_panel_scroll_wheel(s->clip_panel,s->scroll_axis_y,millis(),cfg_animation_scheme()<2&&cfg_animation_enabled(MOTION_DRAG)):clip_panel_scroll(s->clip_panel,s->scroll_axis_y);if(changed)s->pending|=REDRAW;}
 else if(s->mode==1&&!s->app_context&&!s->settings_chooser&&s->scroll_axis_y)start_scroll_input(s,s->scroll_axis_y,!wheel);
 else if(s->mode==2&&!s->app_context&&!s->settings_chooser&&s->scroll_axis_y)runner_scroll_input(s,s->scroll_axis_y,!wheel);
 else if(workspace_page(s)&&s->scroll_axis_y)workspace_scroll_to(s,s->scroll_axis_y,millis(),!wheel);
 else if(s->mode==3&&s->settings_tab==SG_PANEL&&!s->setting_dropdown&&s->scroll_axis_y)widget_scroll_input(s,s->scroll_axis_y,!wheel);
 else if(s->mode==82&&(s->scroll_axis_x||s->scroll_axis_y)){double axis=fabs(s->scroll_axis_x)>fabs(s->scroll_axis_y)?s->scroll_axis_x:s->scroll_axis_y;group_scroll_input(s,axis,!wheel);}
 if(s->mode==3&&!settings_content_hidden(s)&&!s->setting_dropdown&&s->scroll_axis_y){double delta=s->scroll_axis_y*(wheel?3.:1.);bool direct=!wheel||!s->display||!cfg_animation_enabled(MOTION_HOVER)||cfg_animation_scheme()>=2;
   if(s->settings_tab==SG_INPUT)embedded_input_scroll_to(s,delta,millis(),direct);
   else if(s->settings_tab==SG_PHYSICAL_DISPLAYS)embedded_display_scroll_to(s,delta,millis(),direct);
 }
 if(s->mode==3&&!settings_content_hidden(s)&&!s->setting_dropdown&&prefs_page(s)&&s->prefs_axis_delta){prefs_scroll(s,s->prefs_axis_delta*(wheel?3.:1.),!wheel);s->prefs_axis_delta=0;}
 if(s->mode==3&&!settings_content_hidden(s)&&!s->setting_dropdown&&s->settings_tab==SG_PLACES&&s->settings_place_axis)settings_places_delta(s,s->settings_place_axis*(wheel?3.:1.),!wheel);
 if(s->mode==3&&!settings_content_hidden(s)&&!s->setting_dropdown&&s->settings_tab==SG_UPDATES&&s->update_axis_delta)update_scroll_delta(s,s->update_axis_delta*(wheel?3.:1.),!wheel);
 if(s->mode==3&&!settings_content_hidden(s)&&!s->setting_dropdown&&s->settings_tab==SG_PLUGINS&&s->plugin_axis)plugin_scroll_delta(s,s->plugin_axis*(wheel?3.:1.),!wheel);
 if(s->mode==74&&s->agenda_axis_value)agenda_axis_emit(s,s->agenda_axis_value,!wheel);
 if(s->mode==80&&s->notice_axis)notice_axis_emit(s,s->notice_axis,wheel);
 if((s->mode==4||s->mode==6)&&s->tray_axis)tray_scroll_move(s,s->tray_axis*(wheel?3.:1.),millis(),tray_scroll_duration(s),!wheel);
 s->agenda_axis_value=0;s->notice_axis=s->tray_axis=0;s->agent_axis=0;s->prefs_axis_delta=s->plugin_axis=s->update_axis_delta=s->settings_place_axis=0;s->scroll_axis_x=s->scroll_axis_y=0;s->scroll_axis_source_valid=false;
 if(s->mode==230&&s->gallery_axis!=0){bool direct=s->gallery_axis_source_known&&(s->gallery_axis_source==WL_POINTER_AXIS_SOURCE_FINGER||s->gallery_axis_source==WL_POINTER_AXIS_SOURCE_CONTINUOUS);double delta=s->gallery_axis*(direct?1.:3.);int old=s->px;s->px=(int)CLAMP(delta,-2048.,2048.);if(!s->px)s->px=delta>0?1:-1;editor_event(s,direct?12:13);s->px=old;}
 if(s->mode==77&&s->weather_axis!=0){bool direct=s->weather_axis_source_known&&(s->weather_axis_source==WL_POINTER_AXIS_SOURCE_FINGER||s->weather_axis_source==WL_POINTER_AXIS_SOURCE_CONTINUOUS);double delta=s->weather_axis*(direct?1.:3.);int old=s->px;s->px=(int)CLAMP(delta,-2048.,2048.);if(!s->px)s->px=delta>0?1:-1;editor_event(s,direct?12:13);s->px=old;}
 s->gallery_axis=0;s->gallery_axis_source_known=false;s->weather_axis=0;s->weather_axis_source_known=false;
 s->dropdown_axis_delta=0;s->axis_direct=false;
}
static void pointer_axis_stop(void*d,struct wl_pointer*p,uint32_t time,uint32_t axis){(void)d;(void)p;(void)time;(void)axis;}
static void pointer_axis_discrete(void*d,struct wl_pointer*p,uint32_t axis,int32_t discrete){(void)d;(void)p;(void)axis;(void)discrete;}
static const struct wl_pointer_listener pointer_listener = { .enter = pointer_enter, .leave = pointer_leave, .motion = pointer_motion, .button = pointer_button, .axis = pointer_axis, .axis_source=pointer_axis_source,.frame=pointer_axis_frame,.axis_stop=pointer_axis_stop,.axis_discrete=pointer_axis_discrete };
static void keymap(void *d, struct wl_keyboard *k, uint32_t format, int fd, uint32_t size) {
    (void)k; struct host *s=d;
    if (format!=WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1 || !size || size>16*1024*1024) { close(fd); return; }
    char *map=mmap(NULL,size,PROT_READ,MAP_PRIVATE,fd,0); close(fd);
    if(map==MAP_FAILED) return;
    if(!s->xkb) s->xkb=xkb_context_new(XKB_CONTEXT_NO_FLAGS);
    struct xkb_keymap *km=s->xkb && map[size-1]==0 ? xkb_keymap_new_from_string(s->xkb,map,XKB_KEYMAP_FORMAT_TEXT_V1,XKB_KEYMAP_COMPILE_NO_FLAGS):NULL;
    munmap(map,size);
    if(!km) return;
    if(s->keys) xkb_state_unref(s->keys);
    if(s->keymap) xkb_keymap_unref(s->keymap);
    s->keymap=km; s->keys=xkb_state_new(km);
}
static bool caret_eligible(struct host*s){
 bool text=(!start_home_active(s)&&(s->mode==1||s->mode==2||s->mode==72)&&(s->app_context==2||(s->app_context==0&&s->entry_focus)))||(s->mode==3&&(s->setting_edit||s->settings_search_focus))||s->mode==150;
 int field=s->mode==74?s->edit_field:(s->app_context==2||(s->mode==3&&!s->settings_search_focus));
 return s->focused&&!(s->mode==74&&s->agenda_repeat_open)&&(s->mode!=72||cfg_clipboard_enabled())&&(text||((s->mode==7||s->mode==71||s->mode==74||s->mode==230||s->mode==77)&&s->editor_entry_active))&&s->cursor[field]==s->anchor[field];
}
static void caret_reset(struct host*s){s->caret_on=true;s->caret_deadline=millis()+500;s->pending|=REDRAW;}
static int caret_timeout(struct host*s,int timeout){
 if(s->control_tip_at&&!s->control_tip_ready){uint64_t now=millis();int d=s->control_tip_at>now?(int)(s->control_tip_at-now):0;if(timeout<0||d<timeout)timeout=d;}
 if(start_home_active(s)&&s->home_tip_at&&!s->home_tip_ready){uint64_t now=millis();int d=s->home_tip_at>now?(int)(s->home_tip_at-now):0;if(timeout<0||d<timeout)timeout=d;}
 if(!caret_eligible(s)||!cfg_motion())return timeout;
 uint64_t now=millis();int delay=s->caret_deadline>now?(int)(s->caret_deadline-now):0;return timeout<0||delay<timeout?delay:timeout;
}
static void caret_tick(struct host*s){
 if(s->control_tip_at&&!s->control_tip_ready&&millis()>=s->control_tip_at){s->control_tip_ready=true;s->pending|=REDRAW;}
 if(start_home_active(s)&&s->home_tip_at&&!s->home_tip_ready&&millis()>=s->home_tip_at){s->home_tip_ready=true;s->pending|=REDRAW;}
 if(!caret_eligible(s))return;uint64_t now=millis();
 if(!cfg_motion()){if(!s->caret_on){s->caret_on=true;s->pending|=REDRAW;}return;}
 if(now>=s->caret_deadline){uint64_t n=(now-s->caret_deadline)/500+1;if(n%2)s->caret_on=!s->caret_on;s->caret_deadline+=500*n;s->pending|=REDRAW;}
}
static char* input_value(struct host*s,int field){return field?s->edit_value:s->query;}
static void queue_edit(struct host*s,int field,int action,bool extend,int point,const char*utf,int len){
 paste_cancel(s);
 unsigned next=(s->edit_tail+1)%64;if(next==s->edit_head)return;
 struct edit_packet*e=&s->edit_queue[s->edit_tail];e->code=(uint64_t)action|((uint64_t)field<<8)|((uint64_t)extend<<9)|((uint64_t)len<<16)|((uint64_t)point<<24);
 if(len>0)memcpy(e->text,utf,len);s->edit_tail=next;s->pending|=REDRAW;
}
static bool text_key(struct host*s,int field,xkb_keysym_t sym,uint32_t key,bool ctrl,bool shift){
 if(xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_ALT,XKB_STATE_MODS_EFFECTIVE)>0||xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_LOGO,XKB_STATE_MODS_EFFECTIVE)>0)return false;
 int action=sangui_shm_host_text_action(sym,ctrl);
 if(action){queue_edit(s,field,action,shift,0,NULL,0);return true;}
 if(ctrl||sym==XKB_KEY_Return||sym==XKB_KEY_KP_Enter||sym==XKB_KEY_Tab||sym==XKB_KEY_Up||sym==XKB_KEY_Down||sym==XKB_KEY_Escape)return false;
 char utf[16];int len=xkb_state_key_get_utf8(s->keys,key+8,utf,sizeof utf);
 if(len>0&&len<(int)sizeof utf&&g_utf8_validate(utf,len,NULL)&&!g_unichar_iscntrl(g_utf8_get_char(utf))){queue_edit(s,field,1,false,0,utf,len);return true;}
 return false;
}
static void key_enter(void*d,struct wl_keyboard*k,uint32_t serial,struct wl_surface*surf,struct wl_array*keys){(void)k;(void)serial;(void)surf;(void)keys;struct host*s=d;if(s->launcher_closing)return;s->focused=true;if(s->mode==1||s->mode==70)memset(s->code_down,0,sizeof s->code_down);if(s->mode==1)start_code_event(s,0,false);caret_reset(s);}
static void key_leave(void*d,struct wl_keyboard*k,uint32_t serial,struct wl_surface*surf){(void)k;(void)serial;(void)surf;struct host*s=d;embedded_input_drag_cancel(s);s->focused=false;paste_transport_focus_lost(s->paste);s->paste_field=-1;s->pending|=REDRAW;if(s->mode==3){setting_cancel_dropdown(s);semantic_settings_escape(&s->settings_icons);semantic_settings_cancel_motion(&s->settings_icons);s->setting_edit=0;slider_cancel(s);}if(s->mode==70)editor_event(s,25);else if(s->menu&&s->mode!=3&&s->mode!=7&&s->mode!=71&&s->mode!=80&&s->mode!=82&&s->mode!=170&&s->mode!=171&&s->mode!=230&&!s->settings_chooser)request_menu_close(s);}
static unsigned recording_selector_key(xkb_keysym_t sym,bool shift){
 if(sym==XKB_KEY_Escape)return 7;
 if(sym==XKB_KEY_Up||sym==XKB_KEY_Page_Up)return 5;
 if(sym==XKB_KEY_Down||sym==XKB_KEY_Page_Down)return 6;
 if(sym==XKB_KEY_Return||sym==XKB_KEY_KP_Enter)return 8;
 if(sym==XKB_KEY_Tab||sym==XKB_KEY_ISO_Left_Tab)return shift||sym==XKB_KEY_ISO_Left_Tab?10:9;
 return 0;
}
static void key_event(void*d,struct wl_keyboard*k,uint32_t serial,uint32_t time,uint32_t key,uint32_t state){
 (void)k;(void)serial;(void)time;struct host*s=d;
 if(!s->menu||!s->keys||s->launcher_closing)return;
 xkb_keysym_t sym=xkb_state_key_get_one_sym(s->keys,key+8);
 bool pressed=state==WL_KEYBOARD_KEY_STATE_PRESSED;
 bool repeat=false;
 if((s->mode==1||s->mode==70)&&key<256){repeat=pressed&&s->code_down[key];s->code_down[key]=pressed;}
 if(s->mode==70){
   if(!s->focused||repeat)return;
   if(pressed&&sym==XKB_KEY_Escape){s->pending|=CLOSED;return;}
   if(sym==XKB_KEY_Left)editor_event(s,pressed?20:21);
   else if(sym==XKB_KEY_Right)editor_event(s,pressed?22:23);
   else if(pressed&&(sym==XKB_KEY_space||sym==XKB_KEY_p||sym==XKB_KEY_P||sym==XKB_KEY_Cyrillic_ze||sym==XKB_KEY_Cyrillic_ZE))editor_event(s,24);
   return;
 }
 if(!pressed)return;
 if(s->mode==170||s->mode==171){
   unsigned action=s->mode==170?recording_selector_key(sym,xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_SHIFT,XKB_STATE_MODS_EFFECTIVE)>0):sym==XKB_KEY_Escape?7:0;
   if(action)editor_event(s,action);
   return;
 }
 if(s->mode==210){if(sym==XKB_KEY_Escape)s->pending|=CLOSED;else if(sym==XKB_KEY_Left)editor_event(s,8);else if(sym==XKB_KEY_Right)editor_event(s,9);else if(sym==XKB_KEY_Up||sym==XKB_KEY_Page_Up)editor_event(s,5);else if(sym==XKB_KEY_Down||sym==XKB_KEY_Page_Down)editor_event(s,6);else if(sym==XKB_KEY_r||sym==XKB_KEY_R)editor_event(s,10);return;}
 if(s->mode==220){if(sym==XKB_KEY_Escape)s->pending|=CLOSED;else if(sym==XKB_KEY_Left)editor_event(s,8);else if(sym==XKB_KEY_Right)editor_event(s,9);else if(sym==XKB_KEY_Up||sym==XKB_KEY_Page_Up)editor_event(s,5);else if(sym==XKB_KEY_Down||sym==XKB_KEY_Page_Down)editor_event(s,6);else if(sym==XKB_KEY_r||sym==XKB_KEY_R)editor_event(s,10);else if(sym==XKB_KEY_Tab)editor_event(s,11);return;}
 if(s->mode==85){if(sym==XKB_KEY_Escape)s->pending|=CLOSED;else if(sym==XKB_KEY_Page_Up||sym==XKB_KEY_Left)editor_event(s,5);else if(sym==XKB_KEY_Page_Down||sym==XKB_KEY_Right)editor_event(s,6);return;}
 if(s->mode==DESKTOP_EDITOR_MODE){if(sym==XKB_KEY_Escape)s->pending|=CLOSED;return;}
 if(s->mode==82){if(sym==XKB_KEY_Escape)s->pending|=CLOSED;return;}
 s->keycode=0;s->notice[0]=0;
 bool ctrl=xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_CTRL,XKB_STATE_MODS_EFFECTIVE)>0;
 bool shift=xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_SHIFT,XKB_STATE_MODS_EFFECTIVE)>0;
 bool paste_key=sangui_shm_host_paste_key(sym,ctrl,xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_ALT,XKB_STATE_MODS_EFFECTIVE)>0,xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_LOGO,XKB_STATE_MODS_EFFECTIVE)>0);
 if(settings_picker_native(s)&&!paste_key){
   bool plain=!ctrl&&xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_ALT,XKB_STATE_MODS_EFFECTIVE)<=0&&xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_LOGO,XKB_STATE_MODS_EFFECTIVE)<=0;
   int action=sangui_shm_host_picker_key(sym,settings_native_text(s),ctrl);
   if(action)settings_native_input(s,action,NULL);
   else if(plain&&settings_native_text(s)){char utf[16];int n=xkb_state_key_get_utf8(s->keys,key+8,utf,sizeof utf);if(n>0&&n<(int)sizeof utf&&g_utf8_validate(utf,n,NULL)&&!g_unichar_iscntrl(g_utf8_get_char(utf)))settings_native_input(s,FILE_PICK_TEXT,utf);}
   return;
 }
 if(s->settings_chooser&&!settings_picker_native(s)&&s->mode!=3){if(sym==XKB_KEY_Escape){file_chooser_cancel(s->settings_chooser);s->pending|=REDRAW;}return;}
 if(s->mode==230&&!s->settings_chooser&&!s->editor_entry_active){if(sym==XKB_KEY_Escape)s->pending|=CLOSED;else if(sym==XKB_KEY_Up||sym==XKB_KEY_Page_Up)editor_event(s,5);else if(sym==XKB_KEY_Down||sym==XKB_KEY_Page_Down)editor_event(s,6);return;}
 if(paste_key){
   int field=focused_paste_field(s);paste_cancel(s);
   if(field>=0&&paste_transport_request(s->paste,millis()))s->paste_field=field;
   return;
 }
 paste_cancel(s);
 if(s->mode==230&&s->editor_entry_active){if(sym==XKB_KEY_Escape)editor_event(s,7);else if(sym==XKB_KEY_Return||sym==XKB_KEY_KP_Enter)editor_event(s,8);else if(sym==XKB_KEY_Up||sym==XKB_KEY_Page_Up)editor_event(s,5);else if(sym==XKB_KEY_Down||sym==XKB_KEY_Page_Down)editor_event(s,6);else text_key(s,0,sym,key,ctrl,shift);return;}
 if(s->mode==77&&(sym==XKB_KEY_Up||sym==XKB_KEY_Page_Up||sym==XKB_KEY_Down||sym==XKB_KEY_Page_Down)){editor_event(s,sym==XKB_KEY_Up||sym==XKB_KEY_Page_Up?5:6);return;}
 if((s->mode==74||s->mode==77)&&s->editor_entry_active){
   if(!s->focused)return;
   if(s->mode==74&&s->agenda_repeat_open){
     if(sym==XKB_KEY_Escape)editor_event(s,7);
     else if(sym==XKB_KEY_Return||sym==XKB_KEY_KP_Enter)editor_event(s,8);
     else if(sym==XKB_KEY_Up)editor_event(s,10);
     else if(sym==XKB_KEY_Down)editor_event(s,11);
     return;
   }
   if(sym==XKB_KEY_Escape)editor_event(s,7);
   else if(sym==XKB_KEY_Return||sym==XKB_KEY_KP_Enter)editor_event(s,8);
   else if(sym==XKB_KEY_Tab||sym==XKB_KEY_ISO_Left_Tab){
     /* Switch the native field before accepting subsequent keys in the same Wayland dispatch. */
     if(s->agenda_tab_allowed){s->edit_field=1-s->edit_field;s->input_shift=0;caret_reset(s);}
   }else text_key(s,s->edit_field,sym,key,ctrl,shift);
   return;
 }
 if(s->mode==74){
   if(!s->focused)return;s->control_down=false;s->pending&=~CLICK;
   if(sym==XKB_KEY_Up)editor_event(s,10);else if(sym==XKB_KEY_Down)editor_event(s,11);
   else if(sym==XKB_KEY_Page_Up)editor_event(s,12);else if(sym==XKB_KEY_Page_Down)editor_event(s,13);
   else if(sym==XKB_KEY_Home)editor_event(s,14);else if(sym==XKB_KEY_End)editor_event(s,15);
   else if(sym==XKB_KEY_Return||sym==XKB_KEY_KP_Enter)editor_event(s,16);else if(sym==XKB_KEY_space)editor_event(s,17);else if(sym==XKB_KEY_Delete)editor_event(s,18);
   else if(sym==XKB_KEY_Escape)s->pending|=CLOSED;return;
 }
 if(s->mode==150){
   if(sym==XKB_KEY_Escape)s->pending|=CLOSED;
   else if(sym==XKB_KEY_Page_Up||sym==XKB_KEY_Up)editor_event(s,5);
   else if(sym==XKB_KEY_Page_Down||sym==XKB_KEY_Down)editor_event(s,6);
   else if(!xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_ALT,XKB_STATE_MODS_EFFECTIVE)&&
           !xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_LOGO,XKB_STATE_MODS_EFFECTIVE))text_key(s,0,sym,key,ctrl,shift);
   return;
 }
 if(s->mode==1&&!repeat&&s->focused){
   bool plain=!ctrl&&!shift&&xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_ALT,XKB_STATE_MODS_EFFECTIVE)<=0&&xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_LOGO,XKB_STATE_MODS_EFFECTIVE)<=0;
   unsigned code=0;
   if(plain&&!s->app_context&&!s->folder[0]&&!s->home_pending){
     if(sym==XKB_KEY_Up)code=1;
     else if(sym==XKB_KEY_Down)code=2;
     else if(sym==XKB_KEY_Left)code=3;
     else if(sym==XKB_KEY_Right)code=4;
     else if(sym==XKB_KEY_b||sym==XKB_KEY_Cyrillic_i)code=5;
     else if(sym==XKB_KEY_a||sym==XKB_KEY_Cyrillic_ef)code=6;
   }
   start_code_event(s,code,!s->query[0]&&!s->app_context&&!s->folder[0]);
 }
 if(start_home_active(s)){
   if(home_drag_key(s,sym,ctrl,repeat))return;
   if(sym==XKB_KEY_Escape){if(s->home_pending){s->home_pending=0;s->home_focus=0;s->pending|=REDRAW;}else if(s->home_view){home_view_set(s,0);}else request_menu_close(s);return;}
   if(ctrl||xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_ALT,XKB_STATE_MODS_EFFECTIVE)>0||xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_LOGO,XKB_STATE_MODS_EFFECTIVE)>0)return;
   if(sym==XKB_KEY_Return||sym==XKB_KEY_KP_Enter){if(repeat)return;s->home_activation_generation=s->home_painted_generation;s->keycode=1;}
   else if(sym==XKB_KEY_Up||sym==XKB_KEY_Left)s->keycode=2;
   else if(sym==XKB_KEY_Down||sym==XKB_KEY_Right||sym==XKB_KEY_Tab)s->keycode=3;
   else if(sym==XKB_KEY_Page_Up||sym==XKB_KEY_Page_Down){if(!s->home_pending){home_scroll_set(s,s->home_scroll+(sym==XKB_KEY_Page_Up?-126:126),true);s->home_focus=0;}return;}
   else {if(!s->home_pending&&text_key(s,0,sym,key,false,shift))home_view_set(s,-1);return;}
   s->pending|=KEY|REDRAW;return;
 }
 if(s->mode==7||s->mode==71){
   if(s->mode==71&&!ctrl&&s->agent_scroll_bottom>s->agent_scroll_top&&(sym==XKB_KEY_Up||sym==XKB_KEY_Down||sym==XKB_KEY_Page_Up||sym==XKB_KEY_Page_Down)){editor_event(s,sym==XKB_KEY_Up?30:sym==XKB_KEY_Down?31:sym==XKB_KEY_Page_Up?32:33);return;}
   if(sym==XKB_KEY_Escape){if(s->mode==7)editor_event(s,7);else s->pending|=CLOSED;return;}
   if(sym==XKB_KEY_Return||sym==XKB_KEY_KP_Enter){editor_event(s,4);return;}
   if(s->editor_entry_active)text_key(s,0,sym,key,ctrl,shift);return;
 }
 if(s->app_context){
   if(sym==XKB_KEY_Escape){s->app_context=s->app_context==2?1:0;if(!s->app_context)s->filter_valid=false;context_place(s);caret_reset(s);return;}
   if(s->app_context==2){if(sym==XKB_KEY_Return||sym==XKB_KEY_KP_Enter){s->keycode=1;s->pending|=KEY|REDRAW;}else text_key(s,1,sym,key,ctrl,shift);return;}
   if(sym==XKB_KEY_Return||sym==XKB_KEY_KP_Enter)s->keycode=1;else if(sym==XKB_KEY_Up)s->keycode=2;else if(sym==XKB_KEY_Down)s->keycode=3;else return;
   s->pending|=KEY|REDRAW;return;
 }
 if(s->mode==3&&ctrl&&(sym==XKB_KEY_o||sym==XKB_KEY_O)&&!s->setting_edit&&!settings_content_hidden(s)){s->keycode=10;s->pending|=KEY|REDRAW;return;}
 if(s->mode==3&&ctrl&&(sym==XKB_KEY_f||sym==XKB_KEY_F)&&!s->setting_edit){
   games_invalidate(s);
   workspace_scroll_freeze(s);workspace_invalidate(s);
   semantic_settings_escape(&s->settings_icons);semantic_settings_cancel_motion(&s->settings_icons);embedded_input_drag_cancel(s);s->embedded_input[3]=0;embedded_input_scroll_reset(s);embedded_display_guard_close(s);s->embedded_display[3]=0;sangui_shm_embedded_display_drag_end(0,s->embedded_display,G_N_ELEMENTS(s->embedded_display));embedded_display_scroll_reset(s);setting_cancel_dropdown(s);google_present_invalidate(s);s->settings_group_menu=false;s->settings_search_focus=true;s->input_shift=0;caret_reset(s);return;
 }
 if(s->mode==3&&settings_searching(s)&&!s->setting_edit&&!s->setting_dropdown){
   if(sym==XKB_KEY_Escape){s->settings_search_focus=false;s->query[0]=0;s->cursor[0]=s->anchor[0]=0;s->settings_search_scroll=s->settings_search_index=0;caret_reset(s);return;}
   if(sym==XKB_KEY_Return||sym==XKB_KEY_KP_Enter||sym==XKB_KEY_Up||sym==XKB_KEY_Down){
     s->keycode=sym==XKB_KEY_Up?2:sym==XKB_KEY_Down?3:1;s->pending|=KEY|REDRAW;return;
   }
   if(sym==XKB_KEY_Tab){s->settings_search_focus=false;s->query[0]=0;s->cursor[0]=s->anchor[0]=0;caret_reset(s);return;}
   s->settings_search_focus=true;text_key(s,0,sym,key,ctrl,shift);return;
 }
 if(s->mode==3&&s->settings_tab==SG_INPUT&&s->embedded_input[3]&&(sym==XKB_KEY_Escape||sym==XKB_KEY_Tab)){s->embedded_input[3]=0;embedded_input_scroll_reset(s);s->pending|=REDRAW;return;}
 if(s->mode==3&&s->settings_tab==SG_PHYSICAL_DISPLAYS&&s->embedded_display[3]&&(sym==XKB_KEY_Escape||sym==XKB_KEY_Tab)){s->embedded_display[3]=0;sangui_shm_embedded_display_drag_end(0,s->embedded_display,G_N_ELEMENTS(s->embedded_display));embedded_display_scroll_reset(s);s->pending|=REDRAW;return;}
 if(s->mode==3&&s->settings_group_menu&&sym==XKB_KEY_Escape){s->settings_group_menu=false;s->pending|=REDRAW;return;}
 if(s->mode==3&&s->settings_tab==SG_PLACES&&!s->settings_place_form&&!settings_content_hidden(s)&&(sym==XKB_KEY_Home||sym==XKB_KEY_End||sym==XKB_KEY_Page_Up||sym==XKB_KEY_Page_Down)){
   int rows=MAX(1,settings_places_viewport(s)/50);s->selected=CLAMP(sym==XKB_KEY_Home?0:sym==XKB_KEY_End?2+s->settings_place_count:s->selected+(sym==XKB_KEY_Page_Up?-rows:rows),0,2+s->settings_place_count);settings_places_reveal(s);s->pending|=REDRAW;return;
 }
 if(s->mode==3&&prefs_page(s)&&!settings_content_hidden(s)){
   if(!prefs_picker(s)&&s->settings_tab==SG_AUTOSTART&&ctrl&&(sym==XKB_KEY_n||sym==XKB_KEY_N)){prefs_activate(s,1);return;}
   if(sym==XKB_KEY_Page_Up||sym==XKB_KEY_Page_Down){prefs_select(s,s->prefs.selected+(sym==XKB_KEY_Page_Up?-1:1)*prefs_visible(s));return;}
   if(!prefs_picker(s)&&(sym==XKB_KEY_Home||sym==XKB_KEY_End)){prefs_select(s,sym==XKB_KEY_Home?0:app_pref_view_count(&s->prefs)-1);return;}
   if(prefs_picker(s)){
     if(sym==XKB_KEY_Escape){prefs_activate(s,2);return;}
     if(sym==XKB_KEY_Return||sym==XKB_KEY_KP_Enter||sym==XKB_KEY_Up||sym==XKB_KEY_Down){s->keycode=sym==XKB_KEY_Up?2:sym==XKB_KEY_Down?3:1;s->pending|=KEY|REDRAW;return;}
     if(sym==XKB_KEY_Tab){prefs_activate(s,2);return;}
     text_key(s,1,sym,key,ctrl,shift);return;
   }
 }

 if(s->mode==3&&s->settings_tab==SG_UPDATES&&!settings_content_hidden(s)){
   if(sym==XKB_KEY_Up||sym==XKB_KEY_Down||sym==XKB_KEY_Page_Up||sym==XKB_KEY_Page_Down){double delta=(sym==XKB_KEY_Up?-24.:sym==XKB_KEY_Down?24.:sym==XKB_KEY_Page_Up?-update_scroll_viewport(s):update_scroll_viewport(s));update_scroll_delta(s,delta,true);return;}
   if(sym==XKB_KEY_Home||sym==XKB_KEY_End){int content=sangui_shm_host_update_content(),viewport=update_scroll_viewport(s);s->update_scroll=sangui_shm_list_scroll_clamp(sym==XKB_KEY_Home?0.:content,content,viewport);s->update_scroll_target=s->update_scroll_from=s->update_scroll;s->update_scroll_active=false;s->pending|=REDRAW;return;}
 }
 if(s->mode==3&&s->settings_tab==SG_ICONS&&!s->setting_edit&&!settings_content_hidden(s)){
   if(sym==XKB_KEY_Escape&&semantic_settings_escape(&s->settings_icons)){s->pending|=REDRAW;return;}
   if(sym==XKB_KEY_Page_Up||sym==XKB_KEY_Page_Down){semantic_settings_scroll(&s->settings_icons,(sym==XKB_KEY_Page_Up?-1:1)*MAX(1,s->settings_icons.visible));s->pending|=REDRAW;return;}
   if(sym==XKB_KEY_Delete){s->keycode=9;s->pending|=KEY|REDRAW;return;}
 }
 if(s->mode==3&&s->settings_tab==SG_PLACES&&!s->setting_edit&&!settings_content_hidden(s)){
   if(s->settings_place_form&&sym==XKB_KEY_Escape){s->settings_place_form=false;s->selected=1;s->pending|=REDRAW;return;}
   if(sym==XKB_KEY_Delete){s->keycode=9;s->pending|=KEY|REDRAW;return;}
 }
 if(s->mode==3&&s->settings_tab==SG_PLUGINS&&!s->setting_dropdown&&!settings_content_hidden(s)&&(sym==XKB_KEY_Up||sym==XKB_KEY_Down||sym==XKB_KEY_Page_Up||sym==XKB_KEY_Page_Down)){
   int delta=sym==XKB_KEY_Up?-1:sym==XKB_KEY_Down?1:(sym==XKB_KEY_Page_Up?-1:1)*MAX(1,(s->height-362)/42);
   settings_scroll_cancel_press(s);s->pending&=~CLICK;if(plugin_settings_move(s->plugin_settings,s->height,delta))s->pending|=REDRAW;return;
 }
 if(s->mode==3&&s->setting_dropdown){
   if(sym==XKB_KEY_Escape||sym==XKB_KEY_Tab){setting_close_dropdown(s);return;}
   if(sym==XKB_KEY_Return||sym==XKB_KEY_KP_Enter)s->keycode=1;else if(sym==XKB_KEY_Up)s->keycode=2;else if(sym==XKB_KEY_Down)s->keycode=3;else if(setting_searchable(s->setting_dropdown)){
     size_t len=strlen(s->icon_theme_query);if(sym==XKB_KEY_BackSpace){char*prev=g_utf8_find_prev_char(s->icon_theme_query,s->icon_theme_query+len);if(ctrl)s->icon_theme_query[0]=0;else if(prev)*prev=0;}
     else if(!ctrl){char b[8];int n=xkb_keysym_to_utf8(sym,b,sizeof b);if(n>1&&len+(size_t)n<=sizeof s->icon_theme_query&&g_unichar_isprint(g_utf8_get_char(b)))memcpy(s->icon_theme_query+len,b,n);}
     icon_theme_filter(s);s->pending|=REDRAW;return;
   }else return;
   s->pending|=KEY|REDRAW;return;
 }
 if(s->mode==3&&s->setting_edit){
   if(sym==XKB_KEY_Escape){s->setting_edit=0;caret_reset(s);return;}
   if(sym==XKB_KEY_Return||sym==XKB_KEY_KP_Enter){s->keycode=1;s->pending|=KEY|REDRAW;return;}
   if(sym==XKB_KEY_Tab){s->keycode=6;s->pending|=KEY|REDRAW;return;}
   text_key(s,1,sym,key,ctrl,shift);return;
 }
 if(device_settings_active(s)&&(sym==XKB_KEY_Page_Up||sym==XKB_KEY_Page_Down)){s->keycode=sym==XKB_KEY_Page_Up?8:9;s->pending|=KEY|REDRAW;return;}
 if(s->mode==3&&s->settings_tab==SG_PANEL&&!settings_content_hidden(s)){
   if(sym==XKB_KEY_Escape&&(s->widget_dragged||s->pressed_widget||s->widget_zone>=0)){widget_cancel_drag(s);return;}
   if(sym==XKB_KEY_Delete&&!repeat){s->keycode=9;s->pending|=KEY|REDRAW;return;}
   if(ctrl&&(sym==XKB_KEY_z||sym==XKB_KEY_Z)&&!repeat){s->keycode=11;s->pending|=KEY|REDRAW;return;}
   if(sym==XKB_KEY_Page_Up||sym==XKB_KEY_Page_Down){widget_scroll_set(s,s->widget_scroll_y+(sym==XKB_KEY_Page_Up?-1:1)*MAX(48,s->height-144));return;}
 }
 if(s->mode==3&&(sym==XKB_KEY_Page_Up||sym==XKB_KEY_Page_Down)){
   int rows=settings_rows(s);s->settings_scroll=sangui_shm_host_settings_scroll(settings_page(s),settings_total(s),rows,s->settings_scroll,sym==XKB_KEY_Page_Up?-rows:rows);s->pending|=REDRAW;return;
 }
 if(sym==XKB_KEY_Escape){if(s->mode==4&&!tray_menu_back()){s->selected=0;tray_scroll_reset(s);s->pending|=REDRAW|KEY;return;}if(s->folder[0]){s->folder[0]=0;s->selected=0;start_scroll_reset(s);s->pending|=REDRAW;return;}if(s->mode==1){home_view_set(s,0);return;}request_menu_close(s);return;}
 if(s->mode==72){
   if(!cfg_clipboard_enabled())return;
   if(sym==XKB_KEY_Up||sym==XKB_KEY_Down||sym==XKB_KEY_Return||sym==XKB_KEY_KP_Enter||sym==XKB_KEY_Tab){
     if(ctrl||xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_ALT,XKB_STATE_MODS_EFFECTIVE)>0||xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_LOGO,XKB_STATE_MODS_EFFECTIVE)>0)return;
     s->keycode=sym==XKB_KEY_Up?2:sym==XKB_KEY_Down?3:sym==XKB_KEY_Tab?6:1;s->pending|=KEY|REDRAW;return;
   }
   text_key(s,0,sym,key,ctrl,shift);return;
 }
 bool search=s->mode==1||s->mode==2;
 if(search&&!(ctrl||xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_ALT,XKB_STATE_MODS_EFFECTIVE)||xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_LOGO,XKB_STATE_MODS_EFFECTIVE))){
   if(s->entry_focus&&(sym==XKB_KEY_Down||sym==XKB_KEY_Up)){s->entry_focus=false;if(s->mode==1)start_scroll_focus(s);s->pending|=REDRAW;return;}
   if(!s->entry_focus&&sym==XKB_KEY_Up&&s->selected==0){s->entry_focus=true;caret_reset(s);return;}
 }
 if(s->mode==1&&!s->entry_focus&&!ctrl&&xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_ALT,XKB_STATE_MODS_EFFECTIVE)<=0&&xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_LOGO,XKB_STATE_MODS_EFFECTIVE)<=0&&(sym==XKB_KEY_Page_Up||sym==XKB_KEY_Page_Down||sym==XKB_KEY_Home||sym==XKB_KEY_End)){s->keycode=sym==XKB_KEY_Page_Up?8:sym==XKB_KEY_Page_Down?9:sym==XKB_KEY_Home?10:11;s->pending|=KEY|REDRAW;return;}
 if(search&&(s->entry_focus||!(sym==XKB_KEY_Left||sym==XKB_KEY_Right))&&text_key(s,0,sym,key,ctrl,shift)){s->entry_focus=true;return;}
 if(ctrl||xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_ALT,XKB_STATE_MODS_EFFECTIVE)||xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_LOGO,XKB_STATE_MODS_EFFECTIVE))return;
 s->keycode=sangui_shm_host_nav_key(s->mode,sym);if(!s->keycode)return;
 if(workspace_page(s)&&(s->keycode==2||s->keycode==3)){workspace_key(s,s->keycode);s->pending&=~KEY;s->pending|=REDRAW;return;}
 if(s->mode==3&&s->settings_tab==SG_GAMING&&!settings_content_hidden(s)){
   s->games_key_generation=0;
   if(s->keycode==2||s->keycode==3){s->selected=CLAMP(s->selected+(s->keycode==2?-1:1),0,1);s->pending&=~KEY;s->pending|=REDRAW;return;}
   if(s->keycode==1&&settings_present_matches(s,SG_GAMING)&&s->selected==s->games_present_selected&&!s->settings_nav_frames)s->games_key_generation=s->games_generation;
 }
 s->workspace_key_generation=workspace_presentation_matches(s)?s->workspace_generation:0;s->pending|=KEY|REDRAW;
}
static void mods(void*d,struct wl_keyboard*k,uint32_t serial,uint32_t dep,uint32_t lat,uint32_t lock,uint32_t group){(void)k;(void)serial;struct host*s=d;if(s->keys)xkb_state_update_mask(s->keys,dep,lat,lock,0,0,group);}
static void keyboard_repeat_info(void*d,struct wl_keyboard*k,int32_t rate,int32_t delay){(void)d;(void)k;(void)rate;(void)delay;}
static const struct wl_keyboard_listener keyboard_listener={.keymap=keymap,.enter=key_enter,.leave=key_leave,.key=key_event,.modifiers=mods,.repeat_info=keyboard_repeat_info};
static void seat_caps(void *d, struct wl_seat *seat, uint32_t caps) {
    struct host *s = d;
    if(s==panel_probe_host||s->mode==9||s->mode==10||s->mode==84)return;
    if(s->menu && s->mode!=81 && (caps&WL_SEAT_CAPABILITY_KEYBOARD) && !s->keyboard){s->keyboard=wl_seat_get_keyboard(seat);if(s->keyboard)wl_keyboard_add_listener(s->keyboard,&keyboard_listener,s);}
    if(!(caps&WL_SEAT_CAPABILITY_KEYBOARD) && s->keyboard){embedded_input_drag_cancel(s);s->focused=false;paste_transport_focus_lost(s->paste);s->paste_field=-1;wl_keyboard_destroy(s->keyboard);s->keyboard=NULL;}
    if ((caps & WL_SEAT_CAPABILITY_POINTER) && !s->pointer) {
        s->pointer = wl_seat_get_pointer(seat);
        if (s->pointer) wl_pointer_add_listener(s->pointer, &pointer_listener, s);
    } else if (!(caps & WL_SEAT_CAPABILITY_POINTER) && s->pointer) {
        if(s->mode==DESKTOP_EDITOR_MODE&&s->pointer_pressed){s->pointer_pressed=false;editor_event(s,6);}slider_cancel(s);pointer_cursor_detach(&s->pointer_cursor);wl_pointer_destroy(s->pointer); s->pointer = NULL; s->inside = false;
    }
}
static void seat_label(void*d,struct wl_seat*s,const char*name){(void)d;(void)s;(void)name;}
static const struct wl_seat_listener seat_listener = { .capabilities = seat_caps,.name=seat_label };
static void shm_format(void *d, struct wl_shm *shm, uint32_t format) { (void)d; (void)shm; (void)format; }
static const struct wl_shm_listener shm_listener = { .format = shm_format };
static bool preview_capable(const struct host*s){
 const char*hypr=getenv("HYPRLAND_INSTANCE_SIGNATURE"),*niri=getenv("NIRI_SOCKET"),*mango=getenv("MANGO_INSTANCE_SIGNATURE");
 return s&&s->display&&s->shm&&hypr&&*hypr&&(!niri||!*niri)&&(!mango||!*mango)&&s->preview_foreign_global&&s->preview_mapping_global&&s->preview_export_global;
}
static void global(void *d, struct wl_registry *reg, uint32_t name, const char *iface, uint32_t version) {
    struct host *s = d;
    if(!strcmp(iface,"zwlr_foreign_toplevel_manager_v1")&&version>=1){s->preview_foreign_global=name;s->pending|=REDRAW;}
    else if(!strcmp(iface,"hyprland_toplevel_mapping_manager_v1")&&version>=1){s->preview_mapping_global=name;s->pending|=REDRAW;}
    else if(!strcmp(iface,"hyprland_toplevel_export_manager_v1")&&version>=2){s->preview_export_global=name;s->pending|=REDRAW;}
    else if (!strcmp(iface, wl_compositor_interface.name) && !s->compositor && version >= 3) {
        s->compositor = wl_registry_bind(reg, name, &wl_compositor_interface, version < 4 ? version : 4);
    } else if (!strcmp(iface, wl_shm_interface.name) && !s->shm) {
        s->shm = wl_registry_bind(reg, name, &wl_shm_interface, 1);
        if (s->shm) wl_shm_add_listener(s->shm, &shm_listener, s);
    } else if (!strcmp(iface, zwlr_layer_shell_v1_interface.name) && !s->layer_shell) {
        s->layer_shell = wl_registry_bind(reg, name, &zwlr_layer_shell_v1_interface, version<4?version:4);
    } else if(!strcmp(iface,xdg_wm_base_interface.name)&&(s->mode==3||s->mode==70||s->mode==230)&&!s->wm){
        s->wm=wl_registry_bind(reg,name,&xdg_wm_base_interface,version<3?version:3);if(s->wm)xdg_wm_base_add_listener(s->wm,&wm_listener,s);
    } else if(!strcmp(iface,sangui_focus_manager_interface.name)&&s->menu&&s->mode!=3&&s->mode!=7&&s->mode!=10&&s->mode!=70&&s->mode!=71&&s->mode!=84&&s->mode!=81&&s->mode!=82&&!s->focus_manager){
        s->focus_manager=wl_registry_bind(reg,name,&sangui_focus_manager_interface,1);
    } else if (!strcmp(iface,"wp_cursor_shape_manager_v1")){
        pointer_cursor_bind(&s->pointer_cursor,reg,name,version);
    } else if (!strcmp(iface,"ext_data_control_manager_v1") && session_owner(s) && version>=1) {
        s->clipboard.global=name;
    } else if(!strcmp(iface,wl_data_device_manager_interface.name)&&s->menu&&paste_mode(s->mode)){
        s->paste_global=name;s->paste_version=version;
    } else if (!strcmp(iface, wl_seat_interface.name) && !s->seat) {
        s->seat = wl_registry_bind(reg, name, &wl_seat_interface, MIN(version,5));
        s->seat_name = name;
        if (s->seat) wl_seat_add_listener(s->seat, &seat_listener, s);
    } else if (!strcmp(iface,sangui_xdg_output_manager.name)&&(s==panel_probe_host||s->mode==0||s->mode==7||s->mode==9||s->mode==85||s->mode==150||s->mode==170||s->mode==171||s->mode==210||s->mode==220||s->mode==230||notice_mode(s))) {
        s->output_manager=wl_registry_bind(reg,name,&sangui_xdg_output_manager,MIN(2,version));
        for(int i=0;i<OUTPUT_COUNT;i++)output_attach(s,&s->outputs[i]);
    } else if (!strcmp(iface,"zwlr_gamma_control_manager_v1")&&s->night){
        night_gamma_bind(s->night,reg,name,version);
    } else if (!strcmp(iface, wl_output_interface.name)) {
        for (int i = 0; i < OUTPUT_COUNT; ++i) if (!s->outputs[i].wl) {
            struct output *o = &s->outputs[i];
            o->owner = s; o->name = name; o->scale = 1;if(++connector_serial==0)++connector_serial;o->panel_token=o->connector_token=connector_serial;s->pending|=REDRAW;
            #ifdef WL_OUTPUT_NAME_SINCE_VERSION
            o->wl=wl_registry_bind(reg,name,&wl_output_interface,MIN(version,4));
#else
            o->wl=wl_registry_bind(reg,name,&wl_output_interface,MIN(version,2));
#endif
            if (o->wl){wl_output_add_listener(o->wl, &output_listener, o);output_attach(s,o);if(s->night)night_gamma_output_add(s->night,o->wl);}
            break;
        }
    }
}
static void global_remove(void *d, struct wl_registry *reg, uint32_t name) {
    (void)reg;
    struct host *s = d;
    if(s->preview_foreign_global==name){s->preview_foreign_global=0;s->pending|=REDRAW;}
    if(s->preview_mapping_global==name){s->preview_mapping_global=0;s->pending|=REDRAW;}
    if(s->preview_export_global==name){s->preview_export_global=0;s->pending|=REDRAW;}
    for (int i = 0; i < OUTPUT_COUNT; ++i) if (s->outputs[i].wl && s->outputs[i].name == name) {
        if(s->night)night_gamma_output_remove(s->night,s->outputs[i].wl);
        output_detach(&s->outputs[i]);wl_output_destroy(s->outputs[i].wl);
        memset(&s->outputs[i], 0, sizeof(s->outputs[i]));
        s->pending|=REDRAW;recompute_scale(s);
    }
    if(s->night)night_gamma_unbind(s->night,name);
    if(s->paste_global==name){s->paste_global=0;s->paste_version=0;paste_close(s);}
    if(session_owner(s)&&s->clipboard.global==name){s->clipboard.global=0;shell_clip_detach(&s->clipboard);s->pending|=REDRAW;}
    if (s->seat && s->seat_name == name) {
        paste_close(s);embedded_input_drag_cancel(s);s->focused=false;
        if(session_owner(s)){shell_clip_detach(&s->clipboard);s->pending|=REDRAW;}
        if(s->keyboard) {wl_keyboard_destroy(s->keyboard);s->keyboard=NULL;}
        if (s->pointer){if(s->mode==DESKTOP_EDITOR_MODE&&s->pointer_pressed){s->pointer_pressed=false;editor_event(s,6);}pointer_cursor_detach(&s->pointer_cursor);wl_pointer_destroy(s->pointer);}
        wl_seat_destroy(s->seat);
        s->pointer = NULL; s->seat = NULL; s->inside = false;
    }
}
static const struct wl_registry_listener registry_listener = { .global = global, .global_remove = global_remove };
static void release(void *d, struct wl_buffer *wl) {
    (void)wl;
    struct buffer *b = d;
    b->busy = false;
    if (b->owner->waiting) { b->owner->waiting = false; b->owner->pending |= REDRAW; }
}
static const struct wl_buffer_listener buffer_listener = { .release = release };
static void free_buffer(struct buffer *b) {
    if (b->image) cairo_surface_destroy(b->image);
    if (b->wl) wl_buffer_destroy(b->wl);
    if (b->pixels) munmap(b->pixels, b->bytes);
    memset(b, 0, sizeof(*b));
}
static bool new_buffer(struct host *s, struct buffer *b, int w, int h) {
    bool alpha=s->mode!=7&&s->mode!=9;cairo_format_t format=alpha?CAIRO_FORMAT_ARGB32:CAIRO_FORMAT_RGB24;
    const int stride = cairo_format_stride_for_width(format, w);
    if (stride <= 0 || h <= 0 || (uint64_t)stride * (uint64_t)h > (s->mode==7?256u:64u) * 1024u * 1024u) return false;
    const size_t bytes = (size_t)stride * (size_t)h;
    int fd = memfd_create("sangui-panel", MFD_CLOEXEC);
    if (fd < 0) return false;
    if (ftruncate(fd, (off_t)bytes) != 0) { close(fd); return false; }
    void *pixels = mmap(NULL, bytes, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (pixels == MAP_FAILED) { close(fd); return false; }
    struct wl_buffer *wl = NULL;
    if (s->display) {
        struct wl_shm_pool *pool = wl_shm_create_pool(s->shm, fd, (int)bytes);
        if (!pool) { close(fd); munmap(pixels, bytes); return false; }
        wl = wl_shm_pool_create_buffer(pool, 0, w, h, stride, alpha?WL_SHM_FORMAT_ARGB8888:WL_SHM_FORMAT_XRGB8888);
        wl_shm_pool_destroy(pool);
        if (!wl) { close(fd); munmap(pixels, bytes); return false; }
    }
    close(fd);
    cairo_surface_t *image = cairo_image_surface_create_for_data(pixels, format, w, h, stride);
    if (cairo_surface_status(image) != CAIRO_STATUS_SUCCESS) {
        cairo_surface_destroy(image); if (wl) wl_buffer_destroy(wl); munmap(pixels, bytes); return false;
    }
    *b = (struct buffer){ .owner = s, .wl = wl, .image = image, .pixels = pixels, .bytes = bytes, .w = w, .h = h, .stride = stride, .alpha=alpha };
    if (wl) wl_buffer_add_listener(wl, &buffer_listener, b);
    return true;
}
static void local_provider_clear(struct host*s){
 for(int i=0;i<7;i++){g_clear_pointer(&s->local_provider_rows[i].label,g_free);g_clear_pointer(&s->local_provider_rows[i].value,g_free);}
 s->local_provider_kind=s->local_provider_count=s->runner_extra_count=0;s->local_window_painted_valid=false;
}
static void destroy(struct host *s) {
    if(s){profile_media_drop(s->avatar_job);s->avatar_job=NULL;}
    if(s&&s->recording_process&&recorder_close){recorder_close(s->recording_process);s->recording_process=NULL;if(recording_sessions)recording_sessions--;}
    if (!s) return;
    google_settings_ui_free(s->google_settings);s->google_settings=NULL;
    wallhaven_fetch_free(s->wallhaven);s->wallhaven=NULL;for(int i=0;i<24;i++)if(s->wallhaven_thumbs[i].surface)cairo_surface_destroy(s->wallhaven_thumbs[i].surface);
    wallpaper_session_free(s->gallery);s->gallery=NULL;
    embedded_input_cancel_load(s);embedded_input_release_edit(s);embedded_display_guard_close(s);local_provider_clear(s);g_clear_pointer(&s->local_file_root,g_free);g_clear_pointer(&s->local_file_names,g_ptr_array_unref);
    for(int i=0;i<OUTPUT_COUNT;i++)if(panel_surfaces[i]==s)panel_surfaces[i]=NULL;
    if(desktop_editor_surface==s)desktop_editor_surface=NULL;
    for(int i=0;i<DESKTOP_SURFACES;i++)if(desktop_surfaces[i]==s)desktop_surfaces[i]=NULL;
    if(panel_probe_host==s)panel_probe_host=NULL;
    night_gamma_free(s->night);s->night=NULL;
    settings_picker_cancel(s);plugin_settings_free(s->plugin_settings);s->plugin_settings=NULL;
    for(int i=0;i<2;i++)if(notice_surfaces[i]==s)notice_surfaces[i]=NULL;
    paste_close(s);clip_wipe(s->edit_queue,sizeof s->edit_queue);
    if(paste_mode(s->mode)){clip_wipe(s->query,sizeof s->query);clip_wipe(s->edit_value,sizeof s->edit_value);clip_wipe(s->input_cache,sizeof s->input_cache);}
    for(int i=0;i<OUTPUT_COUNT;i++)if(video_backgrounds[i]==s)video_backgrounds[i]=NULL;
    if(s->mode==1)background_clear();
    if(s->clip_panel){clip_panel_close(s->clip_panel);s->clip_panel=NULL;}
    if(s->mode==0||s->mode==-1)shell_clip_detach(&s->clipboard);
    if(s->mode==72){clip_wipe(s->query,sizeof s->query);clip_wipe(s->edit_value,sizeof s->edit_value);clip_wipe(s->input_cache,sizeof s->input_cache);clip_wipe(s->edit_queue,sizeof s->edit_queue);}
    slider_cancel(s);
    if(s->frame_callback)wl_callback_destroy(s->frame_callback);
    if(s->shot_base)cairo_surface_destroy(s->shot_base);
    if (s->cr) cairo_destroy(s->cr);
    if(s->material_path)cairo_path_destroy(s->material_path);

    if(s->keyboard) wl_keyboard_destroy(s->keyboard);
    if(s->keys) xkb_state_unref(s->keys);
    if(s->keymap) xkb_keymap_unref(s->keymap);
    if(s->xkb) xkb_context_unref(s->xkb);
    if(s->catalog_tokens)g_hash_table_destroy(s->catalog_tokens);
    if(s->home_folders)g_hash_table_destroy(s->home_folders);g_free(s->home_conf);g_free(s->home_history);g_strfreev(s->home_place_ids);g_free(s->home_profile_name);
    g_list_free_full(s->apps,g_object_unref);
    for(int i=0;i<s->folder_count;i++)g_free(s->folders[i]);
    for (int i = 0; i < BUFFER_COUNT; ++i) free_buffer(&s->buffers[i]);
    pointer_cursor_destroy(&s->pointer_cursor);
    if (s->pointer) wl_pointer_destroy(s->pointer);
    if (s->seat) wl_seat_destroy(s->seat);
    for (int i = 0; i < OUTPUT_COUNT; ++i) if (s->outputs[i].wl){output_detach(&s->outputs[i]);wl_output_destroy(s->outputs[i].wl);}
    if(s->output_manager)wl_proxy_marshal_flags(s->output_manager,0,NULL,wl_proxy_get_version(s->output_manager),WL_MARSHAL_FLAG_DESTROY);
    focus_grab_destroy(s->focus_grab);focus_manager_destroy(s->focus_manager);
    if (s->layer) zwlr_layer_surface_v1_destroy(s->layer);
    if(s->toplevel)xdg_toplevel_destroy(s->toplevel);
    if(s->xdg)xdg_surface_destroy(s->xdg);
    if(s->wm)xdg_wm_base_destroy(s->wm);
    if (s->surface) wl_surface_destroy(s->surface);
    if(s->layer_shell){if(wl_proxy_get_version((struct wl_proxy*)s->layer_shell)>=3)zwlr_layer_shell_v1_destroy(s->layer_shell);else wl_proxy_destroy((struct wl_proxy*)s->layer_shell);}
    if (s->shm) wl_shm_destroy(s->shm);
    if (s->compositor) wl_compositor_destroy(s->compositor);
    if (s->registry) wl_registry_destroy(s->registry);
    if (s->display) wl_display_disconnect(s->display);
    app_pref_view_clear(&s->prefs);
    g_free(s->workspace_painted);
    free(s);
}
/* Native transport only: the Blood caller decides runner placement. */
static void layer_initial_commit(struct host*s){
    int mode=s->mode;bool menu=s->menu;
    zwlr_layer_surface_v1_set_keyboard_interactivity(s->layer, mode==171?(wl_proxy_get_version((struct wl_proxy*)s->layer)>=4?ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_ON_DEMAND:ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_NONE):mode==81?ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_NONE:mode==80?(wl_proxy_get_version((struct wl_proxy*)s->layer)>=4?ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_ON_DEMAND:ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_NONE):menu&&mode!=10&&mode!=84&&(mode!=82||wl_proxy_get_version((struct wl_proxy*)s->layer)>=4)?(mode!=7&&mode!=85&&mode!=150&&mode!=210&&mode!=220&&mode!=DESKTOP_EDITOR_MODE&&wl_proxy_get_version((struct wl_proxy*)s->layer)>=4?ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_ON_DEMAND:ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_EXCLUSIVE):ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_NONE);
    if(notice_mode(s))notice_surfaces[mode-80]=s;
    wl_surface_commit(s->surface); /* initial commit must have no buffer */
 }
static struct wl_output*notice_output_choose(struct host*s,struct wl_output*preferred,const char*connector){
 struct wl_output*first=NULL,*fallback=NULL,*match=NULL;
 for(int i=0;i<OUTPUT_COUNT;i++){struct output*o=&s->outputs[i];if(!o->wl)continue;if(!first)first=o->wl;if(o->wl==preferred)fallback=o->wl;if(connector&&*connector&&!strcmp(o->connector,connector))match=o->wl;}
 struct wl_output*target=s->mode==81?(match?match:fallback?fallback:first):fallback;
 for(int i=0;i<OUTPUT_COUNT;i++)s->outputs[i].entered=target&&s->outputs[i].wl==target;
 recompute_scale(s);return target;
}
static uint64_t open_layer_for(int32_t height,int mode,struct host*parent,int left,int width,uint32_t output_id,const char*connector,bool agent_left,int top) {
    bool menu=mode!=0&&mode!=9&&mode!=DESKTOP_SURFACE_MODE;
    if (height <= 0 || height > 1024) return 0;
    struct host *s = calloc(1, sizeof(*s));
    if (!s) return 0;
    s->scale = 1; s->hover_zone=-1; s->popup_x=-1;s->widget_zone=-1; s->bar_height = height; if(mode==1)s->home_base_height=height; s->menu=menu; s->mode=mode;s->agent_left=agent_left;s->agent_input_shift=-1;s->entry_focus=mode==2||mode==72;
    if(mode==2){s->runner_position=cfg_runner_position();s->runner_visual=60;}
    if(mode==DESKTOP_SURFACE_MODE){s->requested_w=width;s->requested_h=height;s->desktop_x=left;s->desktop_y=top;}
    if(parent){s->popup_parent=mode==3?NULL:parent;s->popup_left=left;s->requested_w=width;s->requested_h=height;}
    if(parent&&mode==10){s->hover_tray=parent->hover_tray;s->hover_tray_group=parent->hover_tray_group;snprintf(s->hover_task,sizeof s->hover_task,"%s",parent->hover_task);snprintf(s->hover_address,sizeof s->hover_address,"%s",parent->hover_address);}
    if(parent&&mode==8){snprintf(s->context_task,sizeof s->context_task,"%s",parent->context_task);snprintf(s->context_address,sizeof s->context_address,"%s",parent->context_address);snprintf(s->context_id,sizeof s->context_id,"%s",parent->context_id);}
    s->display = wl_display_connect(NULL);
    if (!s->display) { destroy(s); return 0; }
    s->registry = wl_display_get_registry(s->display);
    if (!s->registry || wl_registry_add_listener(s->registry, &registry_listener, s) != 0 || wl_display_roundtrip(s->display) < 0 || !s->compositor || !s->shm || ((mode==3||mode==70||mode==230)?!s->wm:!s->layer_shell)) { destroy(s); return 0; }
    if(mode==0)clipboard_sync(s);
    paste_attach(s);
    s->surface = wl_compositor_create_surface(s->compositor);
    if (!s->surface) { destroy(s); return 0; }
    wl_surface_add_listener(s->surface, &surface_listener, s);
    if(mode==3||mode==70||mode==230){
      s->next_width=mode==70?480:900;s->next_height=mode==70?560:mode==230?640:680;s->xdg=xdg_wm_base_get_xdg_surface(s->wm,s->surface);
      if(!s->xdg){destroy(s);return 0;}xdg_surface_add_listener(s->xdg,&xdg_listener,s);
      s->toplevel=xdg_surface_get_toplevel(s->xdg);if(!s->toplevel){destroy(s);return 0;}xdg_toplevel_add_listener(s->toplevel,&top_listener,s);
      xdg_toplevel_set_title(s->toplevel,mode==70?"Pulse Breaker":mode==230?"Sangui Wallpapers":"Sangui Settings");xdg_toplevel_set_app_id(s->toplevel,mode==70?"sangui.breaker":mode==230?"sangui.wallpapers":"sangui.settings");xdg_toplevel_set_min_size(s->toplevel,mode==70?480:mode==230?320:600,mode==70?560:mode==230?300:600);
      if(mode==70)xdg_toplevel_set_max_size(s->toplevel,480,560);
      wl_surface_commit(s->surface);return (uint64_t)(uintptr_t)s;
    }
    struct wl_output *target=NULL;
    if(output_id){
      // Resolve the target only AFTER output events have been dispatched.
      // A global_remove in this roundtrip invalidates the prior proxy.
      if(wl_display_roundtrip(s->display)<0){destroy(s);return 0;}
      for(int i=0;i<OUTPUT_COUNT;i++)if(s->outputs[i].wl&&s->outputs[i].name==output_id&&(!connector||!*connector||!strcmp(s->outputs[i].connector,connector))){target=s->outputs[i].wl;s->outputs[i].entered=true;break;}
      if(!target){destroy(s);return 0;}
      recompute_scale(s);
    }
    else if(connector){
      if(wl_display_roundtrip(s->display)<0){destroy(s);return 0;}
      for(int i=0;i<OUTPUT_COUNT;i++)if(s->outputs[i].wl&&!strcmp(s->outputs[i].connector,connector)){target=s->outputs[i].wl;s->outputs[i].entered=true;break;}
      if(!target){destroy(s);return 0;}
      recompute_scale(s);
    }
    if(!output_id&&!connector&&parent){
      bool known=false;uint32_t preferred_id=0;
      for(int i=0;i<OUTPUT_COUNT&&!preferred_id;i++)if(parent->outputs[i].wl&&parent->outputs[i].entered){
        known=true;for(int j=0;j<OUTPUT_COUNT;j++)if(s->outputs[j].wl&&s->outputs[j].name==parent->outputs[i].name){preferred_id=s->outputs[j].name;break;}
      }
      if(preferred_id){
        if(wl_display_roundtrip(s->display)<0){destroy(s);return 0;}
        for(int j=0;j<OUTPUT_COUNT;j++)if(s->outputs[j].wl&&s->outputs[j].name==preferred_id){target=s->outputs[j].wl;s->outputs[j].entered=true;break;}
        recompute_scale(s);
      }
      if(known&&!target&&mode!=81){destroy(s);return 0;}
    }
    if(notice_mode(s)){
      uint32_t previous_id=0;for(int i=0;i<OUTPUT_COUNT;i++)if(target&&s->outputs[i].wl==target){previous_id=s->outputs[i].name;break;}
      if(wl_display_roundtrip(s->display)<0){destroy(s);return 0;}
      target=NULL;for(int i=0;i<OUTPUT_COUNT;i++)if(previous_id&&s->outputs[i].wl&&s->outputs[i].name==previous_id){target=s->outputs[i].wl;break;}
      char*connector=s->mode==81?cfg_notification_output():NULL;
      target=notice_output_choose(s,target,connector);
      g_free(connector);
      if(!target){destroy(s);return 0;}
      for(int j=0;j<OUTPUT_COUNT;j++)if(s->outputs[j].wl==target){
        struct output*o=&s->outputs[j];int ow=o->logical_w>0?o->logical_w:((o->transform&1)?o->mode_h:o->mode_w)/MAX(1,o->scale);
        int oh=logical_height(o);
        if(ow<=0||oh<=0||width+(mode==80?12:2*cfg_notification_margin(1))>ow||height+2*cfg_notification_margin(0)+(parent?parent->height:0)>oh){destroy(s);return 0;}
      }
    }
    s->layer = zwlr_layer_shell_v1_get_layer_surface(s->layer_shell, s->surface, target, mode==9?ZWLR_LAYER_SHELL_V1_LAYER_BACKGROUND:mode==DESKTOP_SURFACE_MODE?ZWLR_LAYER_SHELL_V1_LAYER_BOTTOM:mode==7||mode==71||mode==84||mode==85||mode==150||mode==170||mode==171||mode==210||mode==220||mode==DESKTOP_EDITOR_MODE?ZWLR_LAYER_SHELL_V1_LAYER_OVERLAY:ZWLR_LAYER_SHELL_V1_LAYER_TOP, mode==9?"sangui-wallpaper":mode==71?"sangui-agent-hub":mode==DESKTOP_SURFACE_MODE?"sangui-desktop-widget":mode==DESKTOP_EDITOR_MODE?"sangui-desktop-editor":"sangui");
    if (!s->layer) { destroy(s); return 0; }
    zwlr_layer_surface_v1_add_listener(s->layer, &layer_listener, s);
    if(mode==DESKTOP_SURFACE_MODE){
      zwlr_layer_surface_v1_set_size(s->layer,width,height);
      zwlr_layer_surface_v1_set_anchor(s->layer,ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP|ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT);
      zwlr_layer_surface_v1_set_exclusive_zone(s->layer,0);
      zwlr_layer_surface_v1_set_margin(s->layer,top,0,0,left);
      struct wl_region*r=wl_compositor_create_region(s->compositor);if(r){wl_surface_set_input_region(s->surface,r);wl_region_destroy(r);}
    }else if(mode==7||mode==9||mode==DESKTOP_EDITOR_MODE){
      zwlr_layer_surface_v1_set_size(s->layer,0,0);
      zwlr_layer_surface_v1_set_anchor(s->layer,15);
      zwlr_layer_surface_v1_set_exclusive_zone(s->layer,-1);
    }else if(notice_mode(s)){
      zwlr_layer_surface_v1_set_size(s->layer,width,height);
      zwlr_layer_surface_v1_set_anchor(s->layer,mode==81?(ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP|ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT):(ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM|ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT));
      zwlr_layer_surface_v1_set_exclusive_zone(s->layer,0);
      zwlr_layer_surface_v1_set_margin(s->layer,mode==81?cfg_notification_margin(0):0,mode==81?cfg_notification_margin(1):0,mode==80?cfg_notification_margin(0):0,mode==80?left:0);
    }else if(mode==85||mode==150||mode==170||mode==171||mode==210||mode==220){
      if((mode==210||mode==220)&&wl_display_roundtrip(s->display)<0){destroy(s);return 0;}
      for(int i=0;i<OUTPUT_COUNT;i++)if((s->outputs[i].wl==target&&target)||((mode==170||mode==210||mode==220)&&!target&&s->outputs[i].wl)){
        struct output*o=&s->outputs[i];int ow=o->logical_w>0?o->logical_w:((o->transform&1)?o->mode_h:o->mode_w)/MAX(1,o->scale);
        int oh=logical_height(o);if(ow>0)width=MIN(width,MAX(1,ow-24));if(oh>0)height=MIN(height,MAX(1,oh-24));
      }
      if(mode==210||mode==220){s->requested_w=width;s->requested_h=height;s->bar_height=height;}
      zwlr_layer_surface_v1_set_size(s->layer,width,height);
      zwlr_layer_surface_v1_set_anchor(s->layer,mode==171?ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP:0);
      zwlr_layer_surface_v1_set_exclusive_zone(s->layer,0);
      if(mode==171)zwlr_layer_surface_v1_set_margin(s->layer,10,0,0,0);
    }else if(mode==84){
      zwlr_layer_surface_v1_set_size(s->layer,parent?(uint32_t)width:300,(uint32_t)height);
      zwlr_layer_surface_v1_set_anchor(s->layer,ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP|(parent?ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT:0));
      zwlr_layer_surface_v1_set_exclusive_zone(s->layer,0);
      zwlr_layer_surface_v1_set_margin(s->layer,16,0,0,parent?left:0);
      struct wl_region*r=wl_compositor_create_region(s->compositor);if(r){wl_surface_set_input_region(s->surface,r);wl_region_destroy(r);}
    }else if(mode==71){
      s->requested_w=432;s->requested_h=0;
      zwlr_layer_surface_v1_set_size(s->layer,432,0);
      zwlr_layer_surface_v1_set_anchor(s->layer,ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP|ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM|(agent_left?ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT:ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT));
      zwlr_layer_surface_v1_set_exclusive_zone(s->layer,0);
    }else if(mode==2){
      int oh=(output_id||connector)?output_height(s):output_height(parent);if(!oh&&wl_display_roundtrip(s->display)>=0)oh=output_height(s);
      s->runner_output_height=oh;
      s->requested_w=width>0?width:580;s->requested_h=height;
      s->runner_prepared=true;
      return (uint64_t)(uintptr_t)s; /* No initial commit until Blood supplies geometry. */
    }else{
      zwlr_layer_surface_v1_set_size(s->layer,menu?(parent?(uint32_t)width:(mode==1?620:mode==72?320:mode==4||mode==5?360:440)):0,(uint32_t)height);
      zwlr_layer_surface_v1_set_anchor(s->layer,ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM|(menu?(parent?ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT:0):(ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT|ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT)));
      zwlr_layer_surface_v1_set_exclusive_zone(s->layer,menu?0:height);
      if(menu)zwlr_layer_surface_v1_set_margin(s->layer,0,0,mode==10&&parent?MAX(6,parent->hover_bottom_margin):6,parent?left:0);
    }
    layer_initial_commit(s);
    return (uint64_t)(uintptr_t)s;
}
uint64_t sangui_shm_display_open(int32_t height){return open_layer_for(CLAMP(height,160,520),210,NULL,0,720,0,NULL,false,0);}
void sangui_shm_display_resize(uint64_t h,int32_t height){
 struct host*s=host(h);if(!s||s->mode!=210||!s->layer||!s->surface)return;
 height=CLAMP(height,160,520);bool entered=false;
 for(int i=0;i<OUTPUT_COUNT;i++)if(s->outputs[i].wl&&s->outputs[i].entered)entered=true;
 for(int i=0;i<OUTPUT_COUNT;i++)if(s->outputs[i].wl&&(!entered||s->outputs[i].entered)){
    int oh=logical_height(&s->outputs[i]);if(oh>0)height=MIN(height,MAX(1,oh-24));
 }
 if(height==s->height)return;
 int width=MAX(1,s->width);s->bar_height=height;s->requested_h=height;s->requested_w=width;
 s->configured=false;zwlr_layer_surface_v1_set_size(s->layer,width,height);wl_surface_commit(s->surface);wl_display_flush(s->display);
}
uint64_t sangui_shm_input_open(int32_t height){return open_layer_for(CLAMP(height,160,560),220,NULL,0,680,0,NULL,false,0);}
void sangui_shm_input_resize(uint64_t h,int32_t height){
 struct host*s=host(h);if(!s||s->mode!=220||!s->layer||!s->surface)return;
 height=CLAMP(height,160,560);bool entered=false;
 for(int i=0;i<OUTPUT_COUNT;i++)if(s->outputs[i].wl&&s->outputs[i].entered)entered=true;
 for(int i=0;i<OUTPUT_COUNT;i++)if(s->outputs[i].wl&&(!entered||s->outputs[i].entered)){
    int oh=logical_height(&s->outputs[i]);if(oh>0)height=MIN(height,MAX(1,oh-24));
 }
 if(height==s->height)return;
 int width=MAX(1,s->width);s->bar_height=height;s->requested_h=height;s->requested_w=width;
 s->configured=false;zwlr_layer_surface_v1_set_size(s->layer,width,height);wl_surface_commit(s->surface);wl_display_flush(s->display);
}
uint64_t sangui_shm_shortcuts_open(void){return open_layer_for(600,150,NULL,0,840,0,NULL,false,0);}
uint64_t sangui_shm_overview_open(void){
 const char*name=ipc_overview_focused_monitor();
 return ipc_overview_supported()?open_layer_for(640,85,NULL,0,1040,0,*name?name:NULL,false,0):0;
}
int32_t sangui_shm_runner_finish(uint64_t h,int32_t anchor,int32_t top,int32_t bottom,int32_t exclusive){
 struct host*s=host(h);
 if(!s||s->mode!=2||!s->runner_prepared||!s->layer||!s->surface||
    (anchor!=0&&anchor!=ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP&&anchor!=ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM)||
    top<0||bottom<0||(exclusive!=0&&exclusive!=-1))return 0;
 s->runner_prepared=false;
 zwlr_layer_surface_v1_set_size(s->layer,s->requested_w,s->requested_h);
 zwlr_layer_surface_v1_set_anchor(s->layer,anchor);
 zwlr_layer_surface_v1_set_exclusive_zone(s->layer,exclusive);
 zwlr_layer_surface_v1_set_margin(s->layer,top,0,bottom,0);
 layer_initial_commit(s);return 1;
}
static uint64_t open_layer_target(int32_t height,int mode,struct host*parent,int left,int width,uint32_t output_id){return open_layer_for(height,mode,parent,left,width,output_id,NULL,false,0);}
static uint64_t open_layer_named(int32_t height,int mode,struct host*parent,int left,int width,const char*connector){return open_layer_for(height,mode,parent,left,width,0,connector,false,0);}
static uint64_t open_layer(int32_t height,int mode,struct host*parent,int left,int width){
 return open_layer_target(height,mode,parent,left,width,0);
}
/* Private screenshot child only. A probe does not create a surface. Each
 * overlay has its own existing host and Wayland connection, and is polled
 * together below; the daemon/panel event loop is not involved. */
struct shot_group {struct host *probe,*views[OUTPUT_COUNT];int slots[OUTPUT_COUNT],count;};
uint64_t sangui_shm_shot_group(void){
 struct shot_group*g=calloc(1,sizeof *g);struct host*p=calloc(1,sizeof *p);
 if(!g||!p){free(g);free(p);return 0;}g->probe=p;p->mode=7;p->scale=1;
 p->display=wl_display_connect(NULL);if(!p->display)goto fail;
 p->registry=wl_display_get_registry(p->display);
 if(!p->registry||wl_registry_add_listener(p->registry,&registry_listener,p)!=0||
    wl_display_roundtrip(p->display)<0||wl_display_roundtrip(p->display)<0||wl_display_roundtrip(p->display)<0)goto fail;
 for(int i=0;i<OUTPUT_COUNT;i++)if(p->outputs[i].wl){
   struct output*o=&p->outputs[i];
   if(!o->logical_position_known||o->logical_w<=0||o->logical_h<=0||o->logical_w>16384||o->logical_h>16384)goto fail;
   g->slots[g->count++]=i;
 }
 if(!g->count)goto fail;
 for(int i=0;i<g->count;i++){
   struct output*o=&p->outputs[g->slots[i]];
   g->views[i]=host(open_layer_target(1,7,NULL,0,0,o->name));if(!g->views[i])goto fail;
 }
 return (uintptr_t)g;
fail:
 for(int i=0;i<g->count;i++)if(g->views[i])destroy(g->views[i]);
 destroy(p);free(g);return 0;
}
void sangui_shm_shot_close(uint64_t group){
 struct shot_group*g=(void*)(uintptr_t)group;
 if(!g)return;for(int i=0;i<g->count;i++)destroy(g->views[i]);destroy(g->probe);free(g);
}
int32_t sangui_shm_shot_count(uint64_t group){return ((struct shot_group*)(uintptr_t)group)->count;}
uint64_t sangui_shm_shot_handle(uint64_t group,int32_t i){
 struct shot_group*g=(void*)(uintptr_t)group;return i>=0&&i<g->count?(uintptr_t)g->views[i]:0;
}
int32_t sangui_shm_shot_output(uint64_t group,int32_t i,int32_t field){
 struct shot_group*g=(void*)(uintptr_t)group;if(i<0||i>=g->count)return 0;
 struct output*o=&g->probe->outputs[g->slots[i]];
 switch(field){case 0:return o->logical_x;case 1:return o->logical_y;case 2:return o->logical_w;case 3:return o->logical_h;case 4:return (int32_t)o->name;default:return 0;}
}
int32_t sangui_shm_shot_wait(uint64_t group){
 struct shot_group*g=(void*)(uintptr_t)group;struct pollfd fds[OUTPUT_COUNT+1];
 for(int i=0;i<g->count;i++){
   struct host*s=g->views[i];fds[i]=(struct pollfd){.fd=wl_display_get_fd(s->display),.events=POLLIN};
   if(wl_display_flush(s->display)<0){if(errno!=EAGAIN)return -1;fds[i].events|=POLLOUT;}
 }
 fds[g->count]=(struct pollfd){.fd=wl_display_get_fd(g->probe->display),.events=POLLIN};
 int rc;do{rc=poll(fds,g->count+1,-1);}while(rc<0&&errno==EINTR);
 if(rc<0)return -1;
 for(int i=0;i<g->count;i++)if(fds[i].revents&(POLLERR|POLLHUP|POLLNVAL))return -1;
 if(fds[g->count].revents)return -1; /* topology may have changed; never crop stale geometry */
 return 0;
}
uint64_t sangui_shm_shot_target(int32_t id){return open_layer_target(1,7,NULL,0,0,(uint32_t)id);}
int32_t sangui_shm_start_limit(uint64_t h){int height=output_height(host(h));return height>0?MAX(160,height-60):465;}
uint64_t sangui_shm_agent_drawer(int32_t origin,int32_t side){return open_layer_for(680,71,NULL,0,432,(uint32_t)origin,NULL,side==1,0);}
int32_t sangui_shm_agent_choose(uint64_t h,const uint8_t*path,uint64_t n){
 struct host*s=host(h);if(!s||s->mode!=71||s->settings_chooser||n>=256||memchr(path,0,n)||!g_utf8_validate((const char*)path,(gssize)n,NULL))return 0;
 char current[256];memcpy(current,path,n);current[n]=0;bool native=cfg_file_picker_provider()!=0;
 s->settings_chooser=native?(file_chooser_begin_native?file_chooser_begin_native(FILE_CHOOSE_DIRECTORY,current,"Choose project directory",""):NULL):(file_chooser_begin?file_chooser_begin(FILE_CHOOSE_DIRECTORY,current,"Choose project directory",""):NULL);
 if(!s->settings_chooser)return 0;paste_cancel(s);s->agent_pressed=false;s->pending|=REDRAW;return 1;
}
void sangui_shm_agent_choose_cancel(uint64_t h){struct host*s=host(h);if(s&&s->mode==71){settings_picker_cancel(s);s->pending|=REDRAW;}}
int32_t sangui_shm_agent_choose_state(uint64_t h){struct host*s=host(h);return s&&s->settings_chooser&&file_chooser_state?file_chooser_state(s->settings_chooser):0;}
int32_t sangui_shm_agent_choose_result(uint64_t h,uint8_t*out,uint64_t cap){
 struct host*s=host(h);if(!s||!s->settings_chooser||!file_chooser_state)return 0;int state=file_chooser_state(s->settings_chooser);if(state==FILE_CHOOSE_PENDING)return 0;
 const char*p=state==FILE_CHOOSE_SELECTED?file_chooser_path(s->settings_chooser):NULL;size_t n=p?strlen(p):0;
 int result=state==FILE_CHOOSE_CANCELLED?-1:state==FILE_CHOOSE_UNAVAILABLE?-2:-3;
 if(p&&n>0&&n<256&&n<=cap&&g_path_is_absolute(p)&&g_utf8_validate(p,(gssize)n,NULL)&&g_file_test(p,G_FILE_TEST_IS_DIR)){memcpy(out,p,n);result=(int)n;}
 settings_picker_cancel(s);s->pending|=REDRAW;return result;
}
void sangui_shm_agent_choose_draw(uint64_t h){
 struct host*s=host(h);if(!s||!s->cr||!s->settings_chooser)return;
 cairo_save(s->cr);cairo_reset_clip(s->cr);
 if(settings_picker_native(s)&&file_chooser_native_draw){uint32_t c[]={cfg_color(C_BG),cfg_color(C_CARD),cfg_color(C_LINE),cfg_color(C_TEXT),cfg_color(C_MUTED),cfg_color(C_ACCENT),cfg_color(C_BG),cfg_color(C_HOVER)};
 int w=MIN(s->width-16,560),ht=MIN(s->height-24,624);cairo_save(s->cr);cairo_set_source_rgba(s->cr,0,0,0,.50);cairo_paint(s->cr);cairo_restore(s->cr);if(w>0&&ht>0)file_chooser_native_draw(s->settings_chooser,s->cr,(s->width-w)/2,(s->height-ht)/2,w,ht,c);}
 else {ui_fill(s->cr,16,MAX(16,s->height/2-48),MAX(1,s->width-32),96,10,cfg_color(C_CARD));ui_center(s->cr,"Waiting for the system file dialog",16,MAX(16,s->height/2-40),s->width-32,40,13,1,cfg_color(C_TEXT));ui_center(s->cr,"Esc to cancel",16,MAX(48,s->height/2+4),s->width-32,28,12,0,cfg_color(C_MUTED));}
 cairo_restore(s->cr);
}
/* Gallery transport: Blood owns layout, visibility and input decisions. */
uint64_t sangui_shm_gallery_open(void){return open_layer_for(640,230,NULL,0,900,0,NULL,false,0);}
int32_t sangui_shm_gallery_init(uint64_t h,const uint8_t*path,uint64_t n){
 struct host*s=host(h);if(!s||s->gallery||n>4095||(n&&memchr(path,0,n)))return -1;
 s->gallery=wallpaper_session_new();char*root=n?g_strndup((const char*)path,n):cfg_wallpaper_gallery_root();
 int rc=root?wallpaper_session_scan(s->gallery,root):-1;g_free(root);return rc;
}
int32_t sangui_shm_gallery_status(uint64_t h){return wallpaper_session_status(host(h)->gallery);}
int32_t sangui_shm_gallery_count(uint64_t h){return (int32_t)wallpaper_catalog_count(wallpaper_session_catalog(host(h)->gallery));}
uint64_t sangui_shm_gallery_number(uint64_t h,int32_t i,int32_t field){
 const struct wallpaper_item_meta*m=wallpaper_catalog_item(wallpaper_session_catalog(host(h)->gallery),(size_t)i);
 return m?(field==0?m->id:field==1?m->stamp:field==2?(uint64_t)m->kind:m->size):0;
}
int32_t sangui_shm_gallery_text(uint64_t h,int32_t i,int32_t field,uint8_t*out,uint64_t cap){
 struct wallpaper_session*g=host(h)->gallery;const struct wallpaper_item_meta*m=wallpaper_catalog_item(wallpaper_session_catalog(g),(size_t)i);
 char*current=field==3?cfg_wallpaper_path():NULL;const char*t=field==2?wallpaper_session_root(g):field==3?current:m?(field==0?m->name:m->path):NULL;
 size_t n=t?strlen(t):0;if(n>cap)n=0;if(n)memcpy(out,t,n);g_free(current);return (int32_t)n;
}
int32_t sangui_shm_gallery_scale(uint64_t h){return host(h)->scale;}
int32_t sangui_shm_gallery_truncated(uint64_t h){return wallpaper_catalog_truncated(wallpaper_session_catalog(host(h)->gallery));}
int32_t sangui_shm_gallery_thumb_state(uint64_t h,uint64_t id,uint64_t stamp,int32_t w,int32_t ht){return wallpaper_thumb_state(wallpaper_session_thumbs(host(h)->gallery),(struct wallpaper_thumb_key){id,stamp,w,ht});}
int32_t sangui_shm_gallery_thumb_request(uint64_t h,uint64_t id,uint64_t stamp,int32_t w,int32_t ht){
 struct wallpaper_session*g=host(h)->gallery;return wallpaper_thumb_request(wallpaper_session_thumbs(g),wallpaper_session_catalog(g),wallpaper_session_generation(g),(struct wallpaper_thumb_key){id,stamp,w,ht});
}
int32_t sangui_shm_gallery_thumb_draw(uint64_t h,uint64_t id,uint64_t stamp,int32_t tw,int32_t th,int32_t x,int32_t y,int32_t w,int32_t ht){
 struct host*s=host(h);return wallpaper_thumb_draw(wallpaper_session_thumbs(s->gallery),(struct wallpaper_thumb_key){id,stamp,tw,th},s->cr,x,y,w,ht);
}
int32_t sangui_shm_gallery_choose(uint64_t h){
 struct host*s=host(h);if(!s||!s->gallery||s->settings_chooser||!s->display)return 0;
 const char*root=wallpaper_session_root(s->gallery);bool native=cfg_file_picker_provider()!=0;
 s->settings_chooser=native?(file_chooser_begin_native?file_chooser_begin_native(FILE_CHOOSE_DIRECTORY,root,"Choose wallpaper folder",""):NULL):(file_chooser_begin?file_chooser_begin(FILE_CHOOSE_DIRECTORY,root,"Choose wallpaper folder",""):NULL);
 if(!s->settings_chooser)return 0;s->pointer_pressed=false;paste_cancel(s);s->pending|=REDRAW;return 1;
}
int32_t sangui_shm_gallery_choose_finish(uint64_t h){
 struct host*s=host(h);if(!s||!s->settings_chooser||!file_chooser_state)return 0;
 int state=file_chooser_state(s->settings_chooser);if(state==FILE_CHOOSE_PENDING)return 0;
 const char*root=state==FILE_CHOOSE_SELECTED?file_chooser_path(s->settings_chooser):NULL;
 int rc=root&&wallpaper_session_scan(s->gallery,root)==0?1:state==FILE_CHOOSE_CANCELLED?-1:-2;
 settings_picker_cancel(s);s->pending|=REDRAW;return rc;
}
static bool gallery_output_unique(struct host*s,int i){
 if(i<0||i>=OUTPUT_COUNT||!s->outputs[i].wl||!s->outputs[i].connector[0])return false;
 for(int j=0;j<OUTPUT_COUNT;j++)if(i!=j&&s->outputs[j].wl&&!strcmp(s->outputs[i].connector,s->outputs[j].connector))return false;
 return true;
}
static const char*gallery_output_target(struct host*s,uint32_t token){
 if(!token)return "";for(int i=0;i<OUTPUT_COUNT;i++)if(gallery_output_unique(s,i)&&s->outputs[i].connector_token==token)return s->outputs[i].connector;
 return NULL;
}
static int gallery_output_sync(struct host*s){const char*names[OUTPUT_COUNT];int n=0;for(int i=0;i<OUTPUT_COUNT;i++)if(gallery_output_unique(s,i))names[n++]=s->outputs[i].connector;cfg_video_outputs(names,n);return n;}
int32_t sangui_shm_gallery_output_count(uint64_t h){struct host*s=host(h);int n=0;for(int i=0;i<OUTPUT_COUNT;i++)if(gallery_output_unique(s,i))n++;return n;}
uint32_t sangui_shm_gallery_output_id(uint64_t h,int32_t at){struct host*s=host(h);for(int i=0;i<OUTPUT_COUNT;i++)if(gallery_output_unique(s,i)){if(!at--)return s->outputs[i].connector_token;}return 0;}
int32_t sangui_shm_gallery_output_label(uint64_t h,uint32_t token,uint8_t*out,uint64_t cap){const char*t=gallery_output_target(host(h),token);if(!t)return 0;size_t n=strlen(t);if(n>cap)return 0;if(n)memcpy(out,t,n);return (int32_t)n;}
int32_t sangui_shm_gallery_target_fit(uint64_t h,uint32_t target,int32_t kind){struct host*s=host(h);const char*output=gallery_output_target(s,target);if(!output)return 0;return kind==2&&*output?cfg_wallpaper_video_fit(output):cfg_wallpaper_output_fit(output);}
int32_t sangui_shm_gallery_current(uint64_t h,uint32_t target,int32_t kind,uint8_t*out,uint64_t cap){struct host*s=host(h);const char*output=gallery_output_target(s,target);if(!output)return 0;gallery_output_sync(s);char*p=NULL;
 if(kind==1){if(!*output||!cfg_video_enabled(output))p=cfg_wallpaper_output_path(output);}else if(kind==2&&*output&&cfg_video_enabled(output))p=cfg_video_path(output,0);
 size_t n=p?strlen(p):0;if(n>cap)n=0;if(n)memcpy(out,p,n);g_free(p);return (int32_t)n;}
int32_t sangui_shm_gallery_apply_target(uint64_t h,uint64_t id,uint64_t stamp,int32_t tw,int32_t th,uint32_t target,int32_t fit){
 struct host*s=host(h);struct wallpaper_session*g=s->gallery;const struct wallpaper_catalog*c=wallpaper_session_catalog(g);
 const char*output=gallery_output_target(s,target);if(!output||fit<0||fit>2)return -1;
 int fd=wallpaper_catalog_open(c,id,stamp);if(fd<0)return -1;
 char*path=NULL;int kind=0;for(size_t i=0;i<wallpaper_catalog_count(c);i++){const struct wallpaper_item_meta*m=wallpaper_catalog_item(c,i);if(m->id==id&&m->stamp==stamp){kind=m->kind;path=g_strdup(m->path);break;}}
 if(!path||((kind!=1&&kind!=2)|| (kind==1&&wallpaper_thumb_state(wallpaper_session_thumbs(g),(struct wallpaper_thumb_key){id,stamp,tw,th})!=1))){g_free(path);close(fd);return -1;}
 /* Refresh disk settings, then reconcile actual named connectors before applying. */
 cfg_load();gallery_output_sync(s);int rc=cfg_wallpaper_gallery_apply(output,kind,path,fit);g_free(path);close(fd);if(rc)return -1;
 int notified=ctl_send("reload")==0;return cfg_wallpaper_managed()&&notified?1:cfg_wallpaper_managed()?2:3;
}
int32_t sangui_shm_gallery_apply(uint64_t h,uint64_t id,uint64_t stamp,int32_t tw,int32_t th){return sangui_shm_gallery_apply_target(h,id,stamp,tw,th,0,0);}
int32_t sangui_shm_gallery_palette(uint64_t h,uint32_t target){struct host*s=host(h);const char*output=gallery_output_target(s,target);if(!output)return -1;cfg_load();gallery_output_sync(s);if(cfg_wallpaper_gallery_palette(output))return -1;ctl_send("reload");return 0;}
void sangui_shm_wallhaven_cancel(uint64_t h){wallhaven_fetch_cancel(host(h)->wallhaven);}
void sangui_shm_wallhaven_reset(uint64_t h){struct host*s=host(h);if(!s->wallhaven)s->wallhaven=wallhaven_fetch_new();else wallhaven_fetch_cancel(s->wallhaven);for(int i=0;i<24;i++){if(s->wallhaven_thumbs[i].surface)cairo_surface_destroy(s->wallhaven_thumbs[i].surface);s->wallhaven_thumbs[i]=(struct wallhaven_thumb){0};}}
int32_t sangui_shm_wallhaven_start(uint64_t h,uint64_t serial,const uint8_t*u,uint64_t n,int32_t w,int32_t ht){struct host*s=host(h);if(!s->wallhaven||!u||!n||n>1024||memchr(u,0,n))return -1;char*url=g_strndup((const char*)u,n);int rc;
#ifdef SANGUI_WALLHAVEN_UI_TEST
 const char*fixture=g_getenv("SANGUI_WALLHAVEN_FIXTURE");if(!fixture||!g_path_is_absolute(fixture)){g_free(url);return -1;}rc=wallhaven_fetch_ui_fixture(s->wallhaven,serial,url,fixture,g_get_user_data_dir(),w,ht);
#else
 rc=w>0&&ht>0?wallhaven_fetch_download(s->wallhaven,serial,url,g_get_user_data_dir(),w,ht):wallhaven_fetch_start(s->wallhaven,serial,url);
#endif
 g_free(url);return rc;}
int32_t sangui_shm_wallhaven_busy(uint64_t h){return wallhaven_fetch_busy(host(h)->wallhaven);}
int32_t sangui_shm_wallhaven_result(uint64_t h,uint64_t serial,uint8_t*out,uint64_t cap){size_t n=0;uint8_t*b=wallhaven_fetch_take(host(h)->wallhaven,serial,&n);if(!b||n>cap){g_free(b);return -1;}memcpy(out,b,n);g_free(b);return (int32_t)n;}
struct wallhaven_reader {const uint8_t*data;size_t left;};
static cairo_status_t wallhaven_read(void*d,unsigned char*out,unsigned int n){struct wallhaven_reader*r=d;if(n>r->left)return CAIRO_STATUS_READ_ERROR;memcpy(out,r->data,n);r->data+=n;r->left-=n;return CAIRO_STATUS_SUCCESS;}
static struct wallhaven_thumb*wallhaven_find(struct host*s,uint64_t key){for(int i=0;i<24;i++)if(s->wallhaven_thumbs[i].key==key)return &s->wallhaven_thumbs[i];return NULL;}
int32_t sangui_shm_wallhaven_thumb_state(uint64_t h,uint64_t key){struct host*s=host(h);struct wallhaven_thumb*t=wallhaven_find(s,key);if(!t)return 0;t->used=++s->wallhaven_used;return t->surface?1:-1;}
int32_t sangui_shm_wallhaven_thumb_take(uint64_t h,uint64_t serial,uint64_t key){struct host*s=host(h);size_t n=0;uint8_t*b=wallhaven_fetch_take(s->wallhaven,serial,&n);cairo_surface_t*surface=NULL;if(b&&n<=1024*1024){struct wallhaven_reader reader={b,n};surface=cairo_image_surface_create_from_png_stream(wallhaven_read,&reader);if(cairo_surface_status(surface)!=CAIRO_STATUS_SUCCESS||cairo_image_surface_get_width(surface)>512||cairo_image_surface_get_height(surface)>320){cairo_surface_destroy(surface);surface=NULL;}}g_free(b);
 struct wallhaven_thumb*t=wallhaven_find(s,key);if(!t){int oldest=0;for(int i=0;i<24;i++){if(!s->wallhaven_thumbs[i].key){oldest=i;break;}if(s->wallhaven_thumbs[i].used<s->wallhaven_thumbs[oldest].used)oldest=i;}t=&s->wallhaven_thumbs[oldest];}if(t->surface)cairo_surface_destroy(t->surface);*t=(struct wallhaven_thumb){key,++s->wallhaven_used,surface};return surface?1:-1;}
void sangui_shm_wallhaven_thumb_draw(uint64_t h,uint64_t key,int32_t x,int32_t y,int32_t w,int32_t ht){struct host*s=host(h);struct wallhaven_thumb*t=wallhaven_find(s,key);if(!t||!t->surface||w<=0||ht<=0)return;int iw=cairo_image_surface_get_width(t->surface),ih=cairo_image_surface_get_height(t->surface);double scale=MIN((double)w/iw,(double)ht/ih);cairo_save(s->cr);cairo_rectangle(s->cr,x,y,w,ht);cairo_clip(s->cr);cairo_translate(s->cr,x+(w-iw*scale)/2,y+(ht-ih*scale)/2);cairo_scale(s->cr,scale,scale);cairo_set_source_surface(s->cr,t->surface,0,0);cairo_paint(s->cr);cairo_restore(s->cr);}
int32_t sangui_shm_wallhaven_saved(uint64_t h,uint64_t serial,uint32_t target,int32_t fit,int32_t apply){struct host*s=host(h);size_t n=0;uint8_t*b=wallhaven_fetch_take(s->wallhaven,serial,&n);if(!b||!n||n>4095||memchr(b,0,n)){g_free(b);return -1;}char*path=g_strndup((const char*)b,n);g_free(b);int rc=1;if(apply){const char*output=gallery_output_target(s,target);if(!output||fit<0||fit>2){g_free(path);return -1;}cfg_load();gallery_output_sync(s);if(cfg_wallpaper_gallery_apply(output,1,path,fit))rc=-1;else {int notified=ctl_send("reload")==0;rc=cfg_wallpaper_managed()&&notified?1:cfg_wallpaper_managed()?2:3;}}g_free(path);return rc;}
void sangui_shm_gallery_wait(uint64_t h){struct wallpaper_session*g=host(h)->gallery;while(wallpaper_session_busy(g))g_main_context_iteration(NULL,TRUE);}
/* A fullscreen overlay would cover the system portal. Temporarily lower
 * this editor only and relinquish its exclusive keyboard while Save As waits. */
static bool shot_portal_layer(struct host*s,bool lower){
 if(!s->layer||wl_proxy_get_version((struct wl_proxy*)s->layer)<ZWLR_LAYER_SURFACE_V1_SET_LAYER_SINCE_VERSION)return false;
 if(s->frame_callback){wl_callback_destroy(s->frame_callback);s->frame_callback=NULL;}
 s->shot_frame_waiting=false;
 zwlr_layer_surface_v1_set_keyboard_interactivity(s->layer,lower?ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_NONE:ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_EXCLUSIVE);
 zwlr_layer_surface_v1_set_layer(s->layer,lower?ZWLR_LAYER_SHELL_V1_LAYER_BOTTOM:ZWLR_LAYER_SHELL_V1_LAYER_OVERLAY);
 wl_surface_commit(s->surface);s->shot_portal_lowered=lower;
 if(wl_display_flush(s->display)<0&&errno!=EAGAIN){s->pending|=CLOSED;return false;}
 return true;
}
static char*shot_suggested_path(void){
 char*dir=cfg_screenshot_directory();
 if(!dir||!g_file_test(dir,G_FILE_TEST_IS_DIR)){
   g_free(dir);const char*pictures=g_get_user_special_dir(G_USER_DIRECTORY_PICTURES);
   char*base=pictures?g_strdup(pictures):g_build_filename(g_get_home_dir(),"Pictures",NULL);
   dir=g_build_filename(base,"Screenshots",NULL);
   if(!g_file_test(dir,G_FILE_TEST_IS_DIR)){g_free(dir);dir=g_file_test(base,G_FILE_TEST_IS_DIR)?g_strdup(base):g_strdup(g_get_home_dir());}
   g_free(base);
 }
 GDateTime*now=g_date_time_new_now_local();char*date=g_date_time_format(now,"%Y%m%d-%H%M%S");g_date_time_unref(now);
 char*name=g_strdup_printf("Sangui-%s.png",date),*path=g_build_filename(dir,name,NULL);g_free(date);g_free(name);g_free(dir);return path;
}
int32_t sangui_shm_editor_choose(uint64_t h){
 struct host*s=host(h);if(!s||s->mode!=7||s->settings_chooser||s->editor_entry_active||!s->display)return 0;
 bool native=cfg_file_picker_provider()!=0;
 if(!file_chooser_state||!file_chooser_path||!file_chooser_free||!file_chooser_cancel)return 0;
 if(!native&&(!file_chooser_begin||!shot_portal_layer(s,true)))return 0;
 char*path=shot_suggested_path();
 s->settings_chooser=native?(file_chooser_begin_native?file_chooser_begin_native(FILE_CHOOSE_SAVE_PNG,path,"Save screenshot as",""):NULL):file_chooser_begin(FILE_CHOOSE_SAVE_PNG,path,"Save screenshot as","");
 g_free(path);
 if(!s->settings_chooser){if(s->shot_portal_lowered)shot_portal_layer(s,false);return 0;}
 paste_cancel(s);s->editor_down=false;s->editor_head=s->editor_tail=0;s->settings_native_down=false;s->pending|=REDRAW;return 1;
}
int32_t sangui_shm_editor_choose_result(uint64_t h,uint8_t*out,uint64_t cap){
 struct host*s=host(h);if(!s||s->mode!=7||!s->settings_chooser||!file_chooser_state)return 0;
 int state=file_chooser_state(s->settings_chooser);if(state==FILE_CHOOSE_PENDING)return 0;
 const char*p=state==FILE_CHOOSE_SELECTED?file_chooser_path(s->settings_chooser):NULL;
 size_t n=p?strlen(p):0;int result=state==FILE_CHOOSE_CANCELLED?-1:state==FILE_CHOOSE_UNAVAILABLE?-2:-3;
 if(p&&n>0&&n<4096&&n<=cap&&g_path_is_absolute(p)&&g_utf8_validate(p,(gssize)n,NULL)){memcpy(out,p,n);result=(int)n;}
 settings_picker_cancel(s);s->editor_down=false;s->editor_head=s->editor_tail=0;
 if(s->shot_portal_lowered&&!shot_portal_layer(s,false))result=-3;
 s->pending|=REDRAW;return result;
}
int32_t sangui_shm_agent_motion(void){return cfg_animation_enabled(MOTION_AGENT);}
uint64_t sangui_shm_panel_probe(void){
 if(panel_probe_host)return 0;struct host*s=calloc(1,sizeof *s);if(!s)return 0;
 s->mode=-1;s->scale=1;s->hover_zone=-1;s->popup_x=-1;panel_probe_host=s;s->night=night_gamma_new();
 s->display=wl_display_connect(NULL);if(!s->display){destroy(s);return 0;}
 s->registry=wl_display_get_registry(s->display);
 if(!s->registry||wl_registry_add_listener(s->registry,&registry_listener,s)!=0||
    wl_display_roundtrip(s->display)<0||wl_display_roundtrip(s->display)<0||wl_display_roundtrip(s->display)<0||!s->layer_shell||!s->compositor){destroy(s);return 0;}
 clipboard_sync(s);return (uintptr_t)s;
}
uint32_t sangui_shm_panel_output_key(uint64_t h,int32_t i){
 struct host*s=host(h);return s&&i>=0&&i<OUTPUT_COUNT&&s->outputs[i].wl?s->outputs[i].panel_token:0;
}
extern int32_t sangui_shm_runner_target_pick(const int32_t*,uint64_t,int32_t,double,double,int32_t,int32_t);
static int runner_target_for(struct host*s,bool cursor,double x,double y){
 if(!s||s!=panel_probe_host)return -1;
 int32_t rects[OUTPUT_COUNT*6]={0};int focused=-1,primary=-1;const char*focus=ipc_overview_focused_monitor();
 for(int i=0;i<OUTPUT_COUNT;i++){struct output*o=&s->outputs[i];if(!o->wl||!o->panel_token)continue;
   if(o->entered)primary=i;if(*focus&&!strcmp(o->connector,focus))focused=i;
   int32_t *r=&rects[i*6];r[0]=1;r[1]=o->logical_x;r[2]=o->logical_y;r[3]=o->logical_w;r[4]=o->logical_h;r[5]=o->logical_position_known;
 }
 return sangui_shm_runner_target_pick(rects,OUTPUT_COUNT*6,cursor,x,y,focused,primary);
}
int32_t sangui_shm_runner_target(uint64_t h){
 double x=0,y=0;bool known=ipc_cursor_position(&x,&y)!=0;
 return runner_target_for(host(h),known,x,y);
}
int32_t sangui_shm_runner_target_geometry(uint64_t h,int32_t slot,int32_t*out,uint64_t cap){
 struct host*s=host(h);if(s!=panel_probe_host||!out||cap<2||slot<0||slot>=OUTPUT_COUNT||!s->outputs[slot].wl)return 0;
 struct output*o=&s->outputs[slot];out[0]=o->logical_w>0?o->logical_w:((o->transform&1)?o->mode_h:o->mode_w)/MAX(1,o->scale);out[1]=logical_height(o);
 return out[0]>0&&out[1]>0;
}
uint64_t sangui_shm_runner_target_open(uint64_t h,int32_t slot,uint32_t token,int32_t height,int32_t width){
 struct host*s=host(h);if(s!=panel_probe_host||slot<0||slot>=OUTPUT_COUNT||!s->outputs[slot].wl||s->outputs[slot].panel_token!=token||!token||width<=0||width>580)return 0;
 struct output*o=&s->outputs[slot];return open_layer_for(height,2,NULL,0,width,o->name,*o->connector?o->connector:NULL,false,0);
}
int32_t sangui_shm_panel_preferred(uint8_t*out,uint64_t cap){
 char*p=cfg_panel_primary();size_t n=strlen(p);if(n>=cap)n=0;if(n)memcpy(out,p,n);g_free(p);return (int32_t)n;
}
int32_t sangui_shm_panel_all(void){return cfg_panel_all_outputs();}
uint64_t sangui_shm_panel_open(uint64_t h,int32_t i,int32_t height){
 struct host*s=host(h);if(s!=panel_probe_host||i<0||i>=OUTPUT_COUNT||!s->outputs[i].wl)return 0;
 int slot=0;while(slot<OUTPUT_COUNT&&panel_surfaces[slot])slot++;if(slot==OUTPUT_COUNT)return 0;
 uint64_t result=open_layer_target(height,0,NULL,0,0,s->outputs[i].name);
 if(result)panel_surfaces[slot]=host(result);return result;
}
#include "desktop_widgets.inc"
void sangui_shm_panel_primary_mark(uint64_t h,int32_t i){
 struct host*s=host(h);if(s!=panel_probe_host)return;
 for(int j=0;j<OUTPUT_COUNT;j++)s->outputs[j].entered=j==i&&s->outputs[j].wl;
}
uint64_t sangui_shm_open(int32_t height){return open_layer(height,0,NULL,0,0);}
uint64_t sangui_shm_menu(int32_t height,int32_t mode){return open_layer(height,mode,NULL,0,0);}
uint64_t sangui_shm_menu_at(uint64_t parent,int32_t height,int32_t mode,int32_t left,int32_t width){return open_layer(height,mode,host(parent),left,width);}
void sangui_shm_close(uint64_t h) { if(host(h)==cc_osd_host)cc_osd_host=NULL;destroy(host(h)); }
void sangui_shm_cc_osd_track(uint64_t h){cc_osd_host=host(h);}
int32_t sangui_shm_cc_osd_enabled(void){return cfg_cc_osd();}
void sangui_shm_resize_popup(uint64_t h,int32_t w,int32_t height,int32_t left){
 struct host*s=host(h);if(!s->layer||s->mode==2||w<=0||height<=0||height>1024)return;
 if(s->requested_w==w&&s->requested_h==height&&s->popup_left==left)return;
 bool resize=s->requested_w!=w||s->requested_h!=height;s->requested_w=w;s->requested_h=height;s->bar_height=height;s->popup_left=left;
 zwlr_layer_surface_v1_set_size(s->layer,w,height);
 if(notice_mode(s))zwlr_layer_surface_v1_set_margin(s->layer,s->mode==81?cfg_notification_margin(0):0,s->mode==81?cfg_notification_margin(1):0,s->mode==80?cfg_notification_margin(0):0,s->mode==80?left:0);else zwlr_layer_surface_v1_set_margin(s->layer,0,0,6,left);
 if(resize)s->configured=false;
 wl_surface_commit(s->surface);wl_display_flush(s->display);
}
struct chooser_poll {GMainContext*ctx;GPollFD glib[32];int n,priority,base;bool acquired;};
static void chooser_poll_prepare(struct chooser_poll*g,struct pollfd*fds,int*count,int*timeout,bool active){
 memset(g,0,sizeof *g);if(!active)return;g->ctx=g_main_context_default();g->acquired=g_main_context_acquire(g->ctx);if(!g->acquired)return;
 int gt=-1;bool ready=g_main_context_prepare(g->ctx,&g->priority);g->base=*count;g->n=g_main_context_query(g->ctx,g->priority,&gt,g->glib,32);
 if(g->n>=0&&g->n<=32){for(int i=0;i<g->n;i++)fds[(*count)++]=(struct pollfd){.fd=g->glib[i].fd,.events=g->glib[i].events};}else g->n=0;
 if(ready)*timeout=0;else if(gt>=0&&(*timeout<0||gt<*timeout))*timeout=gt;
}
static void chooser_poll_done(struct chooser_poll*g,struct pollfd*fds,int result){
 if(!g->acquired)return;if(result>=0){for(int i=0;i<g->n;i++)g->glib[i].revents=fds[g->base+i].revents;if(g_main_context_check(g->ctx,g->priority,g->glib,g->n))g_main_context_dispatch(g->ctx);}g_main_context_release(g->ctx);
}
static bool chooser_bus_pending(void){return file_chooser_pending&&file_chooser_pending()!=0;}
static int update_timeout(struct host*s,int timeout){
 if(s&&s->google_settings){if(google_settings_ui_tick(s->google_settings)){google_present_invalidate(s);s->pending|=REDRAW;}if(google_settings_ui_busy(s->google_settings)&&(timeout<0||timeout>80))timeout=80;}
 if(!s||s->mode!=3||s->settings_tab!=SG_UPDATES||settings_content_hidden(s))return timeout;
 uint64_t now=millis(),rev=updates_revision();
 if(rev!=s->update_revision){s->update_revision=rev;s->pending|=REDRAW;}
 if(!updates_busy())return timeout;
 if(now-s->update_frame>=80){s->update_frame=now;s->pending|=REDRAW;}
 return timeout<0||timeout>80?80:timeout;
}
static int avatar_timeout(struct host*s,int timeout){
 if(s->avatar_job){if(profile_media_ready(s->avatar_job)){int rc=profile_media_commit(s->avatar_job);profile_media_drop(s->avatar_job);s->avatar_job=NULL;if(!rc){profile_avatar_clear();s->notice[0]=0;config_revision++;}else snprintf(s->notice,sizeof s->notice,"Avatar import failed. Choose local media ≤8 MiB; animation needs FFmpeg.");s->pending|=REDRAW;}else if(timeout<0||timeout>40)timeout=40;}
 if(!s->avatar_due)return timeout;
 if(cfg_animation_scheme()>=2||(s->mode==3&&(s->settings_tab!=SG_PROFILE||settings_content_hidden(s)))||s->launcher_closing){s->avatar_due=0;return timeout;}
 uint64_t now=millis();if(now>=s->avatar_due){s->avatar_due=0;s->pending|=REDRAW;return 0;}
 int delay=(int)(s->avatar_due-now);return timeout<0||timeout>delay?delay:timeout;
}
static int32_t host_poll(uint64_t h,uint64_t acp,int32_t timeout) {
    struct host *s = host(h);
    if(s->embedded_guard_owner&&(s->mode!=3||s->settings_tab!=SG_PHYSICAL_DISPLAYS||settings_content_hidden(s)))embedded_display_guard_close(s);
    if(s->mode!=3||s->settings_tab!=SG_INPUT){if(s->input_load_task)embedded_input_cancel_load(s);embedded_input_leave(s);}
    embedded_input_load_tick(s);embedded_input_edit_tick(s);if((s->input_load_task||s->input_edit_task)&&(timeout<0||timeout>50))timeout=50;
    embedded_display_guard_tick(s);if(s->embedded_guard_owner&&(timeout<0||timeout>100))timeout=100;
    select_output_view(s);
    if(session_owner(s))clipboard_sync(s);
    if (wl_display_dispatch_pending(s->display) < 0) return CLOSED;
    paste_attach(s);paste_step(s);
    if(session_owner(s))clipboard_sync(s);
    clipboard_thumbnail_step(s);
    caret_tick(s);
    if(session_owner(s)){
      ipc_view_output(NULL);int changed=ipc_events()|tray_events();
      for(int i=0;i<cfg_nmodules();i++)if(cfg_module(i)==M_WM_LAYOUT){changed|=ipc_layout_tick();break;}
      if(changed)s->pending|=REDRAW;
    }
    if(s->mode==85){
      if(ipc_events()||window_preview_ready())s->pending|=REDRAW;
      if(!ipc_overview_supported())return CLOSED;
    }
    timeout=avatar_timeout(s,update_timeout(s,timeout));
    if (!s->pending) {
        struct pollfd fds[40] = {{ .fd = wl_display_get_fd(s->display), .events = POLLIN }};
        struct pollfd*fd=&fds[0];int nf=1;if(acp)nf+=acp_poll_prepare(acp,&fds[1],&timeout);
        nf+=(int)paste_transport_poll(s->paste,&fds[nf],&timeout,millis());
        int thumb_fd=(session_owner(s)||s->mode==72)?clip_thumb_fd():-1;if(thumb_fd>=0)fds[nf++]=(struct pollfd){.fd=thumb_fd,.events=POLLIN};
        if (wl_display_flush(s->display) < 0) {
            if (errno != EAGAIN) return CLOSED;
            fd->events |= POLLOUT;
        }
        if(s->mode==85){
          int d=ipc_fd();if(d>=0)fds[nf++]=(struct pollfd){.fd=d,.events=POLLIN};
          d=window_preview_fd();if(d>=0)fds[nf++]=(struct pollfd){.fd=d,.events=POLLIN};
        }
        struct chooser_poll gp;chooser_poll_prepare(&gp,fds,&nf,&timeout,chooser_bus_pending()||s->mode==85||s->mode==170||s->mode==171||wallpaper_session_busy(s->gallery)||wallhaven_fetch_busy(s->wallhaven)||sangui_shm_weather_fetch_busy());
        if((plugin_settings_pending(s->plugin_settings)||plugin_panel_pending())&&(timeout<0||timeout>50))timeout=50;
        int ready = poll(fds,nf,caret_timeout(s,timeout));chooser_poll_done(&gp,fds,ready);
        if (ready < 0 && errno != EINTR) return CLOSED;
        if (ready > 0) {
            if (fd->revents & (POLLERR | POLLHUP | POLLNVAL)) return CLOSED;
            if ((fd->revents & POLLIN) && wl_display_dispatch(s->display) < 0) return CLOSED;
            if ((fd->revents & POLLOUT) && wl_display_flush(s->display) < 0 && errno != EAGAIN) return CLOSED;
        }
    }
    paste_step(s);
    if(plugin_settings_step(s->plugin_settings)){settings_scroll_cancel_press(s);s->pending&=~CLICK;s->pending|=REDRAW;}
    if(session_owner(s)&&plugin_panel_step())s->pending|=REDRAW;
    if(chooser_bus_pending()&&file_chooser_dispatch)file_chooser_dispatch();
    if(s->settings_chooser&&file_chooser_state&&file_chooser_state(s->settings_chooser)!=FILE_CHOOSE_PENDING)s->pending|=REDRAW;
    if(session_owner(s))clipboard_sync(s);
    clipboard_thumbnail_step(s);
    caret_tick(s);embedded_input_load_tick(s);embedded_display_guard_tick(s);update_timeout(s,timeout);avatar_timeout(s,timeout);
    if(s->mode==85){
      if(ipc_events()||window_preview_ready())s->pending|=REDRAW;
      if(!ipc_overview_supported())s->pending|=CLOSED;
    }
    uint64_t wr=wallhaven_fetch_revision(s->wallhaven);if(wr!=s->wallhaven_revision){s->wallhaven_revision=wr;s->pending|=REDRAW;}
    uint64_t gr=wallpaper_session_revision(s->gallery);if(gr!=s->gallery_revision){s->gallery_revision=gr;s->pending|=REDRAW;}
    unsigned pending = s->pending;
    s->pending = 0;
    return (int32_t)pending;
}
int32_t sangui_shm_poll(uint64_t h,int32_t timeout){return host_poll(h,0,timeout);}
int32_t sangui_shm_agent_poll(uint64_t h,uint64_t proc,int32_t timeout){return host_poll(h,proc,timeout);}
int32_t sangui_shm_width(uint64_t h) { return host(h)->width; }
int32_t sangui_shm_height(uint64_t h) { return host(h)->height; }
int32_t sangui_shm_click_x(uint64_t h) { return host(h)->click_x; }
int32_t sangui_shm_click_y(uint64_t h) { return host(h)->click_y; }
int32_t sangui_shm_widget_left_click(uint64_t h){return host(h)->click_button==0x110;}
int32_t sangui_shm_clock_date(void){return cfg_clock_date();}
int32_t sangui_shm_clock_date_format(void){return cfg_clock_date_format();}
void sangui_shm_widget_clip(uint64_t h,int32_t x,int32_t w){struct host*s=host(h);cairo_save(s->cr);cairo_rectangle(s->cr,x,0,w,s->height);cairo_clip(s->cr);}
void sangui_shm_widget_unclip(uint64_t h){cairo_restore(host(h)->cr);}
int32_t sangui_shm_begin(uint64_t h) {
    struct host *s = host(h);s->settings_drawn=false;s->tray_drawn=false;select_output_view(s);
    if (!s->configured) return 0;
    if(s->mode==7&&s->display&&s->frame_callback){s->shot_frame_waiting=true;return 0;}
    if(s->mode==74&&s->agenda_scroll_frames&&s->display&&s->frame_callback)return 0;
    if(notice_mode(s)&&s->notice_frames&&s->display&&s->frame_callback)return 0;
    if((s->mode==4||s->mode==6)&&s->tray_scroll_active&&s->display&&s->frame_callback)return 0;
    if(s->mode==71&&s->agent_scroll_frames&&s->display&&s->frame_callback)return 0;
    if((cc_input_active(s)||s->mode==DESKTOP_EDITOR_MODE||s->mode==230||s->mode==77)&&s->cc_frames&&s->display&&s->frame_callback)return 0;
    if(s->mode==3&&(s->widget_scroll_active||s->settings_nav_frames||s->setting_dropdown_scroll_active||settings_list_frames(s)||plugin_scroll_frames(s)||s->dropdown_motion.active||s->settings_icons.drop_motion.active)&&s->display&&s->frame_callback)return 0;
    if (s->cr) return -1;
    int w = s->width * s->scale, height = s->height * s->scale;
    struct buffer *b = NULL;
    for (int i = 0; i < BUFFER_COUNT; ++i) if (!s->buffers[i].busy) {
        struct buffer *candidate=&s->buffers[i];
        if(!b||(s->display&&b==s->shown))b=candidate;
        if(candidate->w==w&&candidate->h==height&&candidate->alpha==(s->mode!=7&&s->mode!=9)&&candidate->image&&
           (!s->display||candidate!=s->shown)){b=candidate;break;}
    }
    if (!b) { s->waiting = true; return 0; }
    if (b->w != w || b->h != height || b->alpha!=(s->mode!=7&&s->mode!=9) || !b->image) {
        if(b==s->shown)s->shown=NULL;
        free_buffer(b);
        if (!new_buffer(s, b, w, height)) return -1;
    }
    s->drawing = b;
    s->workspace_drawn=false;
    s->cr = cairo_create(b->image);
    if (cairo_status(s->cr) != CAIRO_STATUS_SUCCESS) { cairo_destroy(s->cr); s->cr = NULL; s->drawing = NULL; return -1; }
    cairo_scale(s->cr, s->scale, s->scale);s->avatar_due=0;s->cursor_hit_count=0;s->control_tip_seen=false;s->drag_visual_frames=false;for(int i=0;i<64;i++)s->drag_visuals[i].seen=false;opening_step(s);
    if(s->mode==3)setting_dropdown_step(s);
    if(s->mode==3&&s->settings_tab==SG_ICONS)semantic_live_prepare_preview(s->scale);else semantic_live_prepare(s->scale);
    return 1;
}
static void color(cairo_t *cr, uint32_t rgb) { cairo_set_source_rgb(cr, ((rgb >> 16) & 255) / 255.0, ((rgb >> 8) & 255) / 255.0, (rgb & 255) / 255.0); }
static void material_shape(cairo_t*cr,double x,double y,double w,double h,double r){
 if(r>h/2)r=h/2;if(r>w/2)r=w/2;
 if(r<=0){cairo_rectangle(cr,x,y,w,h);return;}
 cairo_new_sub_path(cr);cairo_arc(cr,x+w-r,y+r,r,-1.57079632679,0);cairo_arc(cr,x+w-r,y+h-r,r,0,1.57079632679);
 cairo_arc(cr,x+r,y+h-r,r,1.57079632679,3.14159265359);cairo_arc(cr,x+r,y+r,r,3.14159265359,4.71238898038);cairo_close_path(cr);
}
static void prepare_material(struct host*s,int radius,int inset){
 int extent=s->mode==2&&s->runner_visual>0?MIN(s->height,s->runner_visual):s->height;int top=s->mode==2&&runner_bottom(s)?s->height-extent:0;
 if(s->material_path&&s->material_w==s->width&&s->material_h==s->height&&s->material_radius==radius&&s->material_inset==inset&&s->material_y==top&&s->material_extent==extent)return;
 if(s->material_path)cairo_path_destroy(s->material_path);
 s->material_w=s->width;s->material_h=s->height;s->material_radius=radius;s->material_inset=inset;s->material_y=top;s->material_extent=extent;s->input_dirty=true;
 cairo_new_path(s->cr);material_shape(s->cr,inset+.5,top+inset+.5,s->width-2*inset-1,extent-2*inset-1,radius);s->material_path=cairo_copy_path(s->cr);cairo_new_path(s->cr);
}
void sangui_shm_fill(uint64_t h,uint32_t rgb){
    struct host*s=host(h);cairo_t*cr=s->cr;s->opacity=s->mode==70?100:cfg_surface_opacity(s->mode==71?3:s->mode);
    int radius=s->mode==0||s->mode==3||s->mode==7||s->mode==9||s->mode==70||s->mode==71?0:10;
    prepare_material(s,radius,0);
    cairo_save(cr);cairo_set_operator(cr,CAIRO_OPERATOR_SOURCE);cairo_set_source_rgba(cr,0,0,0,0);cairo_paint(cr);
    cairo_set_source_rgba(cr,(rgb>>16&255)/255.,(rgb>>8&255)/255.,(rgb&255)/255.,s->opacity/100.);
    if(!radius){cairo_paint(cr);cairo_restore(cr);return;}
    cairo_append_path(cr,s->material_path);cairo_fill_preserve(cr);cairo_restore(cr);cairo_clip(cr);
}
void sangui_shm_agent_scroll_frames(uint64_t h,int32_t active){struct host*s=host(h);if(s&&s->mode==71)s->agent_scroll_frames=active!=0;}
void sangui_shm_agent_scroll_area(uint64_t h,int32_t top,int32_t bottom){struct host*s=host(h);if(s&&s->mode==71){s->agent_scroll_top=CLAMP(top,0,s->height);s->agent_scroll_bottom=CLAMP(bottom,s->agent_scroll_top,s->height);}}
void sangui_shm_agent_fill(uint64_t h,int32_t shift,uint32_t rgb,uint64_t revision){
    struct host*s=host(h);cairo_t*cr=s->cr;s->agent_shift=CLAMP(shift,0,s->width);s->agent_render_revision=revision;s->opacity=cfg_surface_opacity(3);s->material_radius=0;s->material_inset=0;
    cairo_save(cr);cairo_set_operator(cr,CAIRO_OPERATOR_SOURCE);cairo_set_source_rgba(cr,0,0,0,0);cairo_paint(cr);cairo_restore(cr);
    cairo_translate(cr,s->agent_left?-s->agent_shift:s->agent_shift,0);cairo_set_source_rgba(cr,(rgb>>16&255)/255.,(rgb>>8&255)/255.,(rgb&255)/255.,s->opacity/100.);cairo_rectangle(cr,0,0,s->width,s->height);cairo_fill(cr);
}
void sangui_shm_rect(uint64_t h, int32_t x, int32_t y, int32_t w, int32_t height, uint32_t rgb) {
    cairo_t *cr = host(h)->cr;
    color(cr, rgb); cairo_rectangle(cr, x, y, w, height); cairo_fill(cr);
}
static bool text_setup(cairo_t *cr, const uint8_t *text, uint64_t len, int size, int bold, char out[256]) {
    if (len >= 256 || memchr(text, '\0', (size_t)len)) return false;
    memcpy(out, text, (size_t)len); out[len] = '\0';
    ui_font(cr,size,bold,0);
    return true;
}
int32_t sangui_shm_text_width(uint64_t h, const uint8_t *text, uint64_t len, int32_t size, int32_t bold) {
    cairo_t *cr = host(h)->cr;
    char buf[256]; cairo_text_extents_t ext;
    if (!text_setup(cr, text, len, size, bold, buf)) return 0;
    cairo_text_extents(cr, buf, &ext);
    return (int32_t)(ext.x_advance + 0.999);
}
void sangui_shm_text(uint64_t h, const uint8_t *text, uint64_t len, int32_t x, int32_t y, int32_t height, int32_t size, int32_t bold, uint32_t rgb) {
    cairo_t *cr = host(h)->cr;
    char buf[256]; cairo_font_extents_t ext;
    if (!text_setup(cr, text, len, size, bold, buf)) return;
    cairo_font_extents(cr, &ext);
    color(cr, rgb); cairo_move_to(cr, x, y + (height - ext.ascent - ext.descent) / 2.0 + ext.ascent);
    cairo_show_text(cr, buf);
}
struct damage {int x,y,w,h;};
static struct damage frame_damage(const struct buffer *before,const struct buffer *after){
    if(!before||before==after||before->w!=after->w||before->h!=after->h)
        return (struct damage){0,0,after->w,after->h};
    int x0=after->w,y0=after->h,x1=-1,y1=-1;
    for(int y=0;y<after->h;y++){
        const uint32_t*a=(const uint32_t*)((const char*)before->pixels+y*before->stride);
        const uint32_t*b=(const uint32_t*)((const char*)after->pixels+y*after->stride);
        if(!memcmp(a,b,(size_t)after->w*4))continue;
        for(int x=0;x<after->w;x++)if(a[x]!=b[x]){
            if(x<x0)x0=x;if(x>x1)x1=x;if(y<y0)y0=y;if(y>y1)y1=y;
        }
    }
    return x1<0?(struct damage){0,0,0,0}:(struct damage){x0,y0,x1-x0+1,y1-y0+1};
}
static void region_rounded(struct wl_region*region,int x,int y,int w,int h,int radius){
 int r=MIN(radius,MIN(w,h)/2);
 if(w<=0||h<=0)return;
 if(h>2*r)wl_region_add(region,x,y+r,w,h-2*r);
 for(int j=0;j<r;j++){int dx=(int)ceil(r-sqrt(r*r-(r-j-.5)*(r-j-.5)));if(w>2*dx){wl_region_add(region,x+dx,y+j,w-2*dx,1);wl_region_add(region,x+dx,y+h-j-1,w-2*dx,1);}}
}
static void local_window_capture_painted(struct host*s){
 if(s->mode==2){s->runner_presented_gen=s->runner_painted_gen;s->runner_presented_selected=s->selected;s->runner_presented_offset=s->runner_scroll_painted;}
 if(s->mode!=2||s->local_provider_kind!=4||!ipc_task_snapshot_valid()||s->local_window_revision!=ipc_task_revision()){s->local_window_painted_valid=false;return;}
 s->local_window_painted_revision=s->local_window_revision;s->local_window_painted_selected=s->selected;
 g_strlcpy(s->local_window_painted_query,s->query,sizeof s->local_window_painted_query);memset(s->local_window_painted_value,0,sizeof s->local_window_painted_value);
 for(int j=0;j<s->runner_hit_count;j++){
   int i=s->runner_hits[j].index;if(i>=0&&i<s->local_provider_count&&s->runner_hits[j].h>=42){const char*v=s->local_provider_rows[i].value;
     if(v&&strlen(v)<sizeof s->local_window_painted_value[i])g_strlcpy(s->local_window_painted_value[i],v,sizeof s->local_window_painted_value[i]);}
 }
 s->local_window_painted_valid=true;
}
static bool local_window_pick_valid(struct host*s,int i,bool keyboard){
 if(!s->display&&!s->local_window_fixture_guard)return true;
 return ipc_task_snapshot_valid()&&s->local_window_painted_valid&&s->local_window_painted_revision==ipc_task_revision()&&s->local_window_revision==s->local_window_painted_revision
  &&!strcmp(s->local_window_painted_query,s->query)&&i>=0&&i<s->local_provider_count&&i<7&&s->local_window_painted_value[i][0]
  &&(!keyboard||s->local_window_painted_selected==i)&&!strcmp(s->local_window_painted_value[i],s->local_provider_rows[i].value);
}
int32_t sangui_shm_present(uint64_t h) {
    struct host *s = host(h);
    if (!s->cr || !s->drawing) {workspace_invalidate(s);games_invalidate(s);return -1;}
    control_tip_draw(s);for(int i=0;i<64;i++)if(!s->drag_visuals[i].seen)s->drag_visuals[i].id=0;
    if(s->open_group){cairo_pop_group_to_source(s->cr);cairo_paint_with_alpha(s->cr,s->open_alpha);s->open_group=false;}
    cairo_status_t status = cairo_status(s->cr);
    cairo_destroy(s->cr); s->cr = NULL;
    struct buffer *b = s->drawing; s->drawing = NULL;
    cairo_surface_flush(b->image);
    if (status != CAIRO_STATUS_SUCCESS || cairo_surface_status(b->image) != CAIRO_STATUS_SUCCESS) {workspace_invalidate(s);games_invalidate(s);return -1;}
    if (!s->display) {workspace_present(s);if(workspace_page(s))cursor_update(s);settings_mark_presented(s);tray_mark_presented(s);local_window_capture_painted(s);return 0;} /* preview uses the same buffer and draw code */
    cursor_update(s);
    struct damage d=(s->mode==9||(s->mode==7&&!s->editor_entry_active))?(struct damage){0,0,b->w,b->h}:frame_damage(s->shown_scale==s->scale?s->shown:NULL,b);
    bool recording_frame=recording_frame_due(s,millis());
    bool animate=recording_frame||(((s->animating&&cfg_animation_enabled(transition_component(s)))||s->start_scroll_active||s->agenda_scroll_frames||s->tray_scroll_active||s->widget_scroll_active||settings_list_frames(s)||s->runner_scroll_active||s->home_scroll_active||s->group_scroll_active||s->home_drag_time||s->drag_visual_frames||feedback_frames(s)||s->open_animating||s->notice_frames||s->runner_frames||s->task_frames||s->agent_shift||s->agent_scroll_frames||s->cc_frames||s->settings_nav_frames||s->setting_dropdown_scroll_active||plugin_scroll_frames(s)||s->dropdown_motion.active||s->settings_icons.drop_motion.active||clipboard_frames(s))&&!s->frame_callback);
    if(s->input_context!=s->app_context||s->input_context_x!=s->context_x||s->input_context_y!=s->context_y||s->input_context_w!=s->context_w||s->input_context_h!=s->context_h)s->input_dirty=true;
    if(s->mode==71&&s->agent_input_shift!=s->agent_shift)s->input_dirty=true;
    if(!d.w&&!animate&&!s->input_dirty){embedded_input_mark_painted(s);embedded_display_mark_painted(s);workspace_present(s);if(workspace_page(s))cursor_update(s);settings_mark_presented(s);tray_mark_presented(s);local_window_capture_painted(s);return 0;}
    wl_surface_set_buffer_scale(s->surface,s->scale);
    if(s->mode==71&&s->agent_input_shift!=s->agent_shift){s->input_dirty=true;s->agent_input_shift=s->agent_shift;}
    if(s->input_dirty){
      if(s->launcher_closing){struct wl_region*r=wl_compositor_create_region(s->compositor);if(r){wl_surface_set_input_region(s->surface,r);wl_region_destroy(r);}}
      else if(s->settings_chooser&&(s->mode==1||s->mode==2)){struct wl_region*r=wl_compositor_create_region(s->compositor);if(r){wl_region_add(r,0,0,s->width,s->height);wl_surface_set_input_region(s->surface,r);wl_region_destroy(r);}}
      else if(s->mode==71&&s->agent_shift){struct wl_region*r=wl_compositor_create_region(s->compositor);if(r){wl_surface_set_input_region(s->surface,r);wl_region_destroy(r);}}
      else if(s->mode==81){struct wl_region*r=wl_compositor_create_region(s->compositor);if(r){for(int i=0;i<s->notice_region_count;i++)region_rounded(r,s->notice_regions[i].x,s->notice_regions[i].y,s->notice_regions[i].w,s->notice_regions[i].h,6);wl_surface_set_input_region(s->surface,r);wl_region_destroy(r);}}
      else if(s->mode==DESKTOP_EDITOR_MODE){wl_surface_set_input_region(s->surface,NULL);}
      else if(s->mode==DESKTOP_SURFACE_MODE){struct wl_region*r=wl_compositor_create_region(s->compositor);if(r){if(s->desktop_edit)region_rounded(r,0,0,s->width,s->height,10);else for(int i=0;i<3;i++)if(s->desktop_controls&(4<<i))wl_region_add(r,58+i*68,100,48,42);wl_surface_set_input_region(s->surface,r);wl_region_destroy(r);}}
      else if(s->mode==9||s->mode==10||s->mode==84){struct wl_region*r=wl_compositor_create_region(s->compositor);if(r){wl_surface_set_input_region(s->surface,r);wl_region_destroy(r);}}
      else if(s->material_radius||s->material_inset){
        int inset=s->material_inset,r=s->material_radius,w=s->width-2*inset,height=s->material_extent-2*inset,top=s->material_y;
        struct wl_region*input=wl_compositor_create_region(s->compositor);
        if(input){region_rounded(input,inset,top+inset+s->open_offset,w,height,r);
          if(s->app_context)region_rounded(input,s->context_x,s->context_y+s->open_offset,s->context_w,s->context_h,10);
          wl_surface_set_input_region(s->surface,input);wl_region_destroy(input);}
      }else wl_surface_set_input_region(s->surface,NULL);
      s->input_context=s->app_context;s->input_context_x=s->context_x;s->input_context_y=s->context_y;s->input_context_w=s->context_w;s->input_context_h=s->context_h;s->input_dirty=false;
    }
    if(s->opacity==100&&!s->agent_shift&&!s->material_radius&&!s->material_inset&&(s->opaque_w!=s->width||s->opaque_h!=s->height)){
      struct wl_region*r=wl_compositor_create_region(s->compositor);if(r){wl_region_add(r,0,0,s->width,s->height);wl_surface_set_opaque_region(s->surface,r);wl_region_destroy(r);s->opaque_w=s->width;s->opaque_h=s->height;}
    }else if((s->opacity!=100||s->agent_shift||s->material_radius||s->material_inset)&&s->opaque_w){wl_surface_set_opaque_region(s->surface,NULL);s->opaque_w=s->opaque_h=0;}
    if(d.w){
        wl_surface_attach(s->surface,b->wl,0,0);
        if(wl_proxy_get_version((struct wl_proxy*)s->surface)>=4)wl_surface_damage_buffer(s->surface,d.x,d.y,d.w,d.h);
        else wl_surface_damage(s->surface,d.x/s->scale,d.y/s->scale,
             (d.x+d.w+s->scale-1)/s->scale-d.x/s->scale,(d.y+d.h+s->scale-1)/s->scale-d.y/s->scale);
        s->shown=b;s->shown_scale=s->scale;b->busy=true;
    }
    if((s->mode==7||recording_frame||(s->animating&&cfg_animation_enabled(transition_component(s)))||s->start_scroll_active||s->agenda_scroll_frames||s->tray_scroll_active||s->widget_scroll_active||settings_list_frames(s)||s->runner_scroll_active||s->home_scroll_active||s->group_scroll_active||s->home_drag_time||s->drag_visual_frames||feedback_frames(s)||s->open_animating||s->notice_frames||s->runner_frames||s->task_frames||s->agent_shift||s->agent_scroll_frames||s->cc_frames||s->settings_nav_frames||s->setting_dropdown_scroll_active||plugin_scroll_frames(s)||s->dropdown_motion.active||s->settings_icons.drop_motion.active||clipboard_frames(s))&&!s->frame_callback){
      if(s->mode==171){s->recording_request_epoch=s->recording_arm_epoch;s->recording_frame_requested_at=millis();}
      s->frame_callback=wl_surface_frame(s->surface);if(s->frame_callback)wl_callback_add_listener(s->frame_callback,&frame_listener,s);
    }
    wl_surface_commit(s->surface);
    embedded_input_mark_painted(s);embedded_display_mark_painted(s);
    if(s->mode==3&&s->settings_tab==SG_PHYSICAL_DISPLAYS&&!settings_content_hidden(s)&&s->embedded_guard_owner&&s->embedded_display[19]==ED_CONFIRM&&!s->embedded_display[21]){s->embedded_display[21]=1;s->pending|=REDRAW;}
    if(s->focus_manager&&!s->focus_grab&&!s->settings_chooser&&!s->launcher_closing)s->focus_grab=focus_grab_start(s->focus_manager,s->surface,grab_cleared,s);
    if (wl_display_flush(s->display) < 0 && errno != EAGAIN) {workspace_invalidate(s);games_invalidate(s);return -1;}
    workspace_present(s);if(workspace_page(s))cursor_update(s);settings_mark_presented(s);tray_mark_presented(s);local_window_capture_painted(s);return 0;
}

/* Offscreen preview uses the same Cairo/memfd buffer and Blood layout, without
 * connecting to any compositor. It also makes the renderer measurable in CI. */
uint64_t sangui_shm_preview_scaled(int32_t w, int32_t height,int32_t scale) {
    if (w <= 0 || w > 16384 || height <= 0 || height > 16384||scale<1||scale>4) return 0;
    struct host *s = calloc(1, sizeof(*s));
    if (!s) return 0;
    s->width = w; s->height = height; s->scale = scale; s->hover_zone=-1;s->widget_zone=-1;s->configured = true;
    return (uint64_t)(uintptr_t)s;
}
void sangui_shm_preview_resize(uint64_t h,int32_t w,int32_t height){struct host*s=host(h);if(!s->display&&!s->drawing&&w>0&&height>0){if(s->width!=w||s->height!=height){google_present_invalidate(s);games_invalidate(s);}s->width=w;s->height=height;}}
uint64_t sangui_shm_preview(int32_t w,int32_t h){return sangui_shm_preview_scaled(w,h,1);}
int32_t sangui_shm_save(uint64_t h, const uint8_t *path, uint64_t len) {
    struct host *s = host(h);
    if (s->display || s->cr || len == 0 || len >= 4096 || memchr(path, '\0', (size_t)len)) return -1;
    char name[4096]; memcpy(name, path, (size_t)len); name[len] = '\0';
    for (int i = 0; i < BUFFER_COUNT; ++i) if (s->buffers[i].image) {
        return cairo_surface_write_to_png(s->buffers[i].image, name) == CAIRO_STATUS_SUCCESS ? 0 : -1;
    }
    return -1;
}

static gint app_compare(gconstpointer a,gconstpointer b){return g_utf8_collate(g_app_info_get_display_name((GAppInfo*)a),g_app_info_get_display_name((GAppInfo*)b));}
static bool app_eligible(struct host*s,GAppInfo*a){
 const char*id=g_app_info_get_id(a);return cfg_valid_desktop_id(id)&&g_app_info_should_show(a)&&!(s->mode==1&&cfg_shortcut_hidden(id));
}
static int start_launch(struct host*s,const char*id){
 int rc=taskbar_launch(id);if(!rc&&cfg_valid_desktop_id(id))snprintf(s->home_launched,sizeof s->home_launched,"%s",id);
 return rc;
}
static int runner_extra_index(const struct host*s,int view){for(int i=0;i<s->runner_extra_count;i++)if(s->runner_extras[i].position==view)return i;return -1;}
static int runner_app_index(const struct host*s,int view){for(int i=0;i<s->runner_extra_count;i++){if(s->runner_extras[i].position==view)return -1;}int app=view;for(int i=0;i<s->runner_extra_count;i++)if(s->runner_extras[i].position<view)app--;return app;}
static int runner_app_total(const struct host*s){return s->result_count+s->runner_extra_count;}
static bool runner_row_identity(const struct host*s,int view,int*kind,int*setting,char*out,size_t cap){
 *kind=0;*setting=-1;out[0]=0;if(view<0||view>=runner_app_total(s)||s->provider_id[0]||s->local_provider_kind||s->query[0]=='>')return false;
 int extra=runner_extra_index(s,view);const char*value=NULL;
 if(extra>=0){*kind=s->runner_extras[extra].kind;*setting=s->runner_extras[extra].setting;value=s->runner_extras[extra].value;if(*kind==6&&settings_search_page(*setting)<0)return false;}
 else{int app=runner_app_index(s,view);if(app<0||app>=s->result_count||!s->results[app])return false;*kind=7;value=g_app_info_get_id(s->results[app]);if(!value||!*value)return false;}
 if(!value||strlen(value)>=cap)return false;g_strlcpy(out,value,cap);return true;
}
static bool runner_painted_identity(struct host*s,int pick,bool full){
 if(!s->filter_valid||s->filter_revision!=config_revision||strcmp(s->filtered_query,s->query)||s->runner_presented_gen!=s->runner_generation||s->runner_painted_gen!=s->runner_generation)return false;
 char identity[1024];int kind,setting;if(!runner_row_identity(s,pick,&kind,&setting,identity,sizeof identity))return false;
 for(int j=0;j<s->runner_hit_count;j++){const struct runner_hit*r=&s->runner_hits[j];if(r->index==pick&&(!full||r->h>=42)&&r->kind==kind&&r->setting==setting&&!strcmp(r->identity,identity))return true;}
 return false;
}
static void app_page(struct host*s){int total=s->local_provider_kind?s->local_provider_count:s->provider_id[0]?1:s->result_count+s->folder_count+s->runner_extra_count;if(s->selected>=total)s->selected=total?total-1:0;if(s->mode==1){start_scroll_clamp(s);s->offset=0;return;}if(s->mode==2){int max=runner_scroll_limit(s);s->runner_scroll=CLAMP(s->runner_scroll,0,max);s->runner_scroll_target=CLAMP(s->runner_scroll_target,0,max);s->offset=0;return;}int page=s->runner_capacity>0?s->runner_capacity:7;s->offset=(s->selected/page)*page;}
int32_t sangui_shm_catalog_prepare(uint64_t h){
 struct host*s=host(h);
 if(s->filter_revision!=config_revision&&s->catalog_tokens){g_hash_table_remove_all(s->catalog_tokens);s->catalog_token_bytes=0;}
 if(s->filter_valid&&s->filter_revision==config_revision&&!strcmp(s->filtered_query,s->query)&&!strcmp(s->filtered_folder,s->folder)&&(s->local_provider_kind!=4||s->local_window_revision==ipc_task_revision())){app_page(s);return -1;}
 if(s->mode==2){s->runner_hit_count=0;runner_scroll_invalidate(s);if(strcmp(s->filtered_query,s->query))runner_scroll_set(s,0,true);s->pending|=REDRAW;}
 snprintf(s->filtered_query,sizeof s->filtered_query,"%s",s->query);snprintf(s->filtered_folder,sizeof s->filtered_folder,"%s",s->folder);
 if(s->mode==1){s->start_painted_valid=false;s->start_press_active=false;}s->filter_valid=true;s->filter_revision=config_revision;s->provider_id[0]=s->provider_label[0]=0;local_provider_clear(s);s->local_window_revision=ipc_task_revision();
 if(s->mode==2&&(!s->query[0]||s->query[0]=='>')){s->result_count=s->candidate_count=s->folder_count=0;s->selected=s->offset=0;return 0;}
 if(!s->apps)s->apps=g_list_sort(g_app_info_get_all(),app_compare);
 for(int i=0;i<s->folder_count;i++)g_free(s->folders[i]);s->folder_count=0;s->result_count=0;s->candidate_count=0;
 if(s->mode==1&&!s->query[0]&&!s->folder[0]){char**fs=cfg_folders();if(fs){for(int i=0;fs[i]&&s->folder_count<32;i++)if(strlen(fs[i])<sizeof s->folder)s->folders[s->folder_count++]=g_strdup(fs[i]);g_strfreev(fs);}}
 if(s->mode==1&&s->folder[0]&&!s->query[0]){
   char**apps=cfg_folder_apps(s->folder);if(apps){for(int i=0;apps[i]&&s->candidate_count<512;i++)for(GList*l=s->apps;l;l=l->next){
     GAppInfo*a=l->data;const char*id=g_app_info_get_id(a);if(id&&!strcmp(id,apps[i])&&app_eligible(s,a)){
       bool duplicate=false;for(int j=0;j<s->candidate_count;j++)if(s->candidates[j]==a)duplicate=true;
       if(!duplicate)s->candidates[s->candidate_count++]=a;break;
     }
   }}
   g_strfreev(apps);
 }else for(GList*l=s->apps;l&&s->candidate_count<2048;l=l->next){GAppInfo*a=l->data;if(app_eligible(s,a))s->candidates[s->candidate_count++]=a;}
 return s->candidate_count;
}
static size_t folded_bytes(const char*text,uint8_t*out,size_t cap){
 char*f=search_fold(text);size_t n=strlen(f);if(n>cap){n=cap;while(n&&((unsigned char)f[n]&0xc0)==0x80)n--;}memcpy(out,f,n);g_free(f);return n;
}
int32_t sangui_shm_provider_raw(uint64_t h,uint8_t*out,uint64_t cap){struct host*s=host(h);if(s->mode!=2)return -1;size_t n=strlen(s->query);if(n>cap)return -1;memcpy(out,s->query,n);return (int32_t)n;}
int32_t sangui_shm_provider_manifest(uint8_t*out,uint64_t cap){const char*p=cfg_runner_manifest();size_t n=p?strlen(p):0;if(n>cap)return 0;if(n)memcpy(out,p,n);return (int32_t)n;}
int32_t sangui_shm_provider_enabled(const uint8_t*id,uint64_t n){if(!n||n>32||memchr(id,0,n))return 0;char key[33];memcpy(key,id,n);key[n]=0;return cfg_runner_provider_enabled(key);}
int32_t sangui_shm_provider_set(uint64_t h,const uint8_t*id,uint64_t n,const uint8_t*label,uint64_t ln){
 struct host*s=host(h);if(s->mode!=2||!sangui_shm_provider_enabled(id,n)||!ln||ln>128||memchr(label,0,ln)||!g_utf8_validate((const char*)label,ln,NULL))return 0;
 memcpy(s->provider_id,id,n);s->provider_id[n]=0;memcpy(s->provider_label,label,ln);s->provider_label[ln]=0;s->selected=s->offset=0;return 1;
}
static bool local_provider_text(const uint8_t*p,uint64_t n,uint64_t limit){
 if(!p||!n||n>limit||memchr(p,0,n)||!g_utf8_validate((const char*)p,n,NULL))return false;
 for(uint64_t i=0;i<n;i++)if(p[i]<32||p[i]==127)return false;return true;
}
static const char*local_provider_id(int kind){switch(kind){case 1:return "calculator";case 2:return "units";case 3:return "emoji";case 4:return "windows";case 5:return "files";default:return "";}}
int32_t sangui_shm_runner_extra_add(uint64_t h,int32_t position,int32_t kind,int32_t setting,const uint8_t*value,uint64_t n){
 struct host*s=host(h);if(!s||s->mode!=2||s->query[0]=='>'||s->provider_id[0]||s->runner_extra_count>=7||position<0||position>=519||runner_extra_index(s,position)>=0)return 0;
 if(kind==6){if(settings_search_page(setting)<0||n)return 0;}else if((kind!=1&&kind!=2)||!cfg_runner_provider_enabled(local_provider_id(kind))||!local_provider_text(value,n,127))return 0;
 int i=s->runner_extra_count++;s->runner_extras[i].position=position;s->runner_extras[i].kind=kind;s->runner_extras[i].setting=setting;
 if(n)memcpy(s->runner_extras[i].value,value,n);s->runner_extras[i].value[n]=0;return 1;
}
int32_t sangui_shm_local_provider_begin(uint64_t h,int32_t kind){
 struct host*s=host(h);const char*id=local_provider_id(kind);
 if(!s||s->mode!=2||!*id||!cfg_runner_provider_enabled(id))return 0;
 local_provider_clear(s);s->local_provider_kind=kind;g_strlcpy(s->provider_id,id,sizeof s->provider_id);s->selected=s->offset=0;return 1;
}
int32_t sangui_shm_local_provider_add(uint64_t h,const uint8_t*label,uint64_t ln,const uint8_t*value,uint64_t vn){
 struct host*s=host(h);if(!s||!s->local_provider_kind||s->local_provider_count>=7||!local_provider_text(label,ln,255)||!local_provider_text(value,vn,4095))return 0;
 int i=s->local_provider_count++;s->local_provider_rows[i].label=g_strndup((const char*)label,ln);s->local_provider_rows[i].value=g_strndup((const char*)value,vn);return 1;
}
int32_t sangui_shm_local_provider_kind(uint64_t h){return host(h)->local_provider_kind;}
int32_t sangui_shm_local_provider_record(uint64_t h,int32_t i,int32_t field,uint8_t*out,uint64_t cap){
 struct host*s=host(h);if(i<0||i>=s->local_provider_count)return -1;const char*t=field?s->local_provider_rows[i].label:s->local_provider_rows[i].value;
 size_t n=strlen(t);if(n>cap)return -1;memcpy(out,t,n);return (int32_t)n;
}
static bool local_file_visible(int fd,const char*name){
 if(!name||!*name||*name=='.'||strchr(name,'/')||!local_provider_text((const uint8_t*)name,strlen(name),255)||(strlen(name)>=8&&!g_ascii_strcasecmp(name+strlen(name)-8,".desktop")))return false;
 struct stat st;if(fstatat(fd,name,&st,AT_SYMLINK_NOFOLLOW))return false;
 return S_ISDIR(st.st_mode)||(S_ISREG(st.st_mode)&&!(st.st_mode&0111));
}
static char*local_file_scope(void){
 char*root=cfg_runner_file_root();if(!root)return NULL;char*real=realpath(root,NULL);
 bool good=real&&!strcmp(real,root);free(real);if(!good)g_clear_pointer(&root,g_free);return root;
}
static int local_file_scan(struct host*s){
 if(s->local_file_names&&s->local_file_revision==config_revision)return (int)s->local_file_names->len;
 g_clear_pointer(&s->local_file_root,g_free);g_clear_pointer(&s->local_file_names,g_ptr_array_unref);
 s->local_file_names=g_ptr_array_new_with_free_func(g_free);s->local_file_revision=config_revision;s->local_file_root=local_file_scope();
 if(!s->local_file_root)return 0;int fd=open(s->local_file_root,O_RDONLY|O_DIRECTORY|O_CLOEXEC|O_NOFOLLOW);if(fd<0)return 0;
 DIR*dir=fdopendir(fd);if(!dir){close(fd);return 0;}struct dirent*ent;
 for(int seen=0;seen<2048&&(ent=readdir(dir));seen++)if(local_file_visible(fd,ent->d_name))g_ptr_array_add(s->local_file_names,g_strdup(ent->d_name));
 closedir(dir);return (int)s->local_file_names->len;
}
int32_t sangui_shm_local_candidate_count(uint64_t h,int32_t kind){
 struct host*s=host(h);if(!s||s->local_provider_kind!=kind)return 0;
 return kind==4?(ipc_task_snapshot_valid()?MIN(256,ipc_task_count()):0):kind==5?local_file_scan(s):0;
}
int32_t sangui_shm_local_candidate(uint64_t h,int32_t kind,int32_t i,int32_t field,uint8_t*out,uint64_t cap){
 struct host*s=host(h);if(!s||s->local_provider_kind!=kind||i<0)return -1;
 const char*t=NULL;char*allocated=NULL;
 if(kind==4&&i<ipc_task_count())t=field==0?ipc_task_title(i):field==1?ipc_task_address(i):ipc_task_class(i);
 else if(kind==5&&s->local_file_names&&i<(int)s->local_file_names->len){const char*name=g_ptr_array_index(s->local_file_names,i);if(field==1){allocated=g_build_filename(s->local_file_root,name,NULL);t=allocated;}else t=field==0?name:"";}
 size_t n=t?strlen(t):0;if(n>cap){n=cap;while(n&&((unsigned char)t[n]&0xc0)==0x80)n--;}
 if(n&&!local_provider_text((const uint8_t*)t,n,4095))n=0;if(n)memcpy(out,t,n);g_free(allocated);return (int)n;
}
static bool local_file_open(struct host*s,const char*path){
 char*root=local_file_scope();if(!root||!s->local_file_root||strcmp(root,s->local_file_root)){g_free(root);return false;}
 size_t len=strlen(root);bool within=g_str_has_prefix(path,root)&&path[len]=='/'&&path[len+1];
 int fd=within?open(root,O_RDONLY|O_DIRECTORY|O_CLOEXEC|O_NOFOLLOW):-1;
 bool allowed=fd>=0&&local_file_visible(fd,path+len+1);if(fd>=0)close(fd);g_free(root);if(!allowed)return false;
 gchar*argv[]={"xdg-open",(char*)path,NULL};return g_spawn_async(NULL,argv,NULL,G_SPAWN_SEARCH_PATH|G_SPAWN_STDOUT_TO_DEV_NULL|G_SPAWN_STDERR_TO_DEV_NULL,NULL,NULL,NULL,NULL);
}
int32_t sangui_shm_local_provider_dispatch(uint64_t h,int32_t kind){
 struct host*s=host(h);if(!s||s->mode!=2||s->local_provider_kind!=kind||kind<1||kind>5||!cfg_runner_provider_enabled(local_provider_id(kind))||s->selected<0||s->selected>=s->local_provider_count)return -1;
 const char*value=s->local_provider_rows[s->selected].value;
 if(kind==4){
   if(s->display||s->local_window_fixture_guard){if(ipc_events()&&panel_probe_host)panel_probe_host->pending|=REDRAW;if(!local_window_pick_valid(s,s->selected,false)){s->local_window_painted_valid=false;s->filter_valid=false;s->pending|=REDRAW;return -1;}}
   if(ipc_task_focus_address(value)==0)return 0;g_strlcpy(s->notice,"Window unavailable",sizeof s->notice);return -1;
 }
 if(kind==5){if(local_file_open(s,value))return 0;g_strlcpy(s->notice,"File unavailable or outside selected folder",sizeof s->notice);return -1;}
 gchar*argv[]={"wl-copy","--type","text/plain;charset=utf-8","--",(char*)value,NULL};
 bool ok=g_spawn_async(NULL,argv,NULL,G_SPAWN_SEARCH_PATH|G_SPAWN_STDOUT_TO_DEV_NULL|G_SPAWN_STDERR_TO_DEV_NULL,NULL,NULL,NULL,NULL);
 if(!ok)g_strlcpy(s->notice,"Copy unavailable · install wl-clipboard",sizeof s->notice);return ok?0:-1;
}
int32_t sangui_shm_provider_id(uint64_t h,uint8_t*out,uint64_t cap){struct host*s=host(h);size_t n=strlen(s->provider_id);if(n>cap)return 0;memcpy(out,s->provider_id,n);return (int32_t)n;}
int32_t sangui_shm_provider_dispatch(uint64_t h,const uint8_t*args,uint64_t n){
 struct host*s=host(h);if(s->mode!=2||!s->provider_id[0]||!cfg_runner_provider_enabled(s->provider_id))return -1;
 int rc=runner_provider_spawn(args,n);if(rc)snprintf(s->notice,sizeof s->notice,"Could not open this action");return rc;
}
int32_t sangui_shm_catalog_query(uint64_t h,uint8_t*out,uint64_t cap){return folded_bytes(host(h)->query,out,cap);}
uint32_t sangui_shm_catalog_record(uint64_t h,int32_t i,uint8_t*out,uint64_t cap){
 struct host*s=host(h);if(i<0||i>=s->candidate_count||cap<1024)return 0;
 GAppInfo*a=s->candidates[i];const char*id=g_app_info_get_id(a);char*custom=cfg_shortcut_field(id,0);
 size_t n=folded_bytes(custom?custom:g_app_info_get_display_name(a),out,512),d=folded_bytes(id,out+n,512);g_free(custom);return (uint32_t)n|((uint32_t)d<<16);
}
int32_t sangui_shm_catalog_aliases(uint64_t h,int32_t i,uint8_t*out,uint64_t cap){
 struct host*s=host(h);if(i<0||i>=s->candidate_count||!cap)return 0;char**v=cfg_shortcut_aliases(g_app_info_get_id(s->candidates[i]));size_t n=0;
 for(int j=0;v&&v[j]&&n+1<cap;j++){n+=folded_bytes(v[j],out+n,cap-n-1);out[n++]=0;}g_strfreev(v);return (int32_t)n;
}
int32_t sangui_shm_catalog_token_get(uint64_t h,int32_t i,uint8_t*out,uint64_t cap){
 struct host*s=host(h);if(!s->catalog_tokens||i<0||i>=s->candidate_count)return -1;
 GBytes*b=g_hash_table_lookup(s->catalog_tokens,s->candidates[i]);if(!b)return -1;gsize n=0;const void*p=g_bytes_get_data(b,&n);if(n>cap)return -1;if(n)memcpy(out,p,n);return (int32_t)n;
}
void sangui_shm_catalog_token_set(uint64_t h,int32_t i,const uint8_t*data,uint64_t n){
 struct host*s=host(h);if(i<0||i>=s->candidate_count||n>4096||s->catalog_token_bytes+n+64>512*1024)return;
 if(!s->catalog_tokens)s->catalog_tokens=g_hash_table_new_full(g_direct_hash,g_direct_equal,NULL,(GDestroyNotify)g_bytes_unref);
 if(g_hash_table_contains(s->catalog_tokens,s->candidates[i]))return;
 g_hash_table_insert(s->catalog_tokens,s->candidates[i],g_bytes_new(data,n));s->catalog_token_bytes+=n+64;
}
int32_t sangui_shm_catalog_result(uint64_t h,int32_t i,uint8_t*out,uint64_t cap){
 struct host*s=host(h);if(i<0||i>=s->result_count)return -1;const char*id=g_app_info_get_id(s->results[i]);size_t n=strlen(id);if(n>cap)return -1;memcpy(out,id,n);return (int32_t)n;
}
void sangui_shm_catalog_commit(uint64_t h,const int32_t*indices,uint64_t n){
 struct host*s=host(h);s->result_count=0;
 for(uint64_t i=0;i<n&&i<512;i++)if(indices[i]>=0&&indices[i]<s->candidate_count)s->results[s->result_count++]=s->candidates[indices[i]];
 if(s->mode==1&&s->home_view<0&&!s->app_context&&!s->settings_chooser)home_resize(s,start_content_height(s->home_base_height,s->query[0]!=0,s->result_count+s->folder_count));
 app_page(s);
}
static void label(uint64_t h,const char*t,int x,int y,int height,int size,int bold,uint32_t color){
    if(!t || !g_utf8_validate(t,-1,NULL))return;
    sangui_shm_text(h,(const uint8_t*)t,strlen(t),x,y,height,size,bold,color);
}
static void separator(struct host*s,int y){ui_fill(s->cr,16,y,s->width-32,1,0,cfg_color(C_LINE));}
static void input_layout(struct host*s,const char*text,int size,bool mono){
 if(s->input_n&&s->input_size==size&&s->input_mono==mono&&!strcmp(s->input_cache,text))return;
 snprintf(s->input_cache,sizeof s->input_cache,"%s",text);s->input_size=size;s->input_mono=mono;s->input_n=1;s->input_offsets[0]=0;s->input_advances[0]=0;
 ui_font(s->cr,size,0,mono);
 for(const char*p=text;*p&&s->input_n<256;){p=g_utf8_next_char(p);int len=p-text;char buf[256];memcpy(buf,text,len);buf[len]=0;cairo_text_extents_t ext;cairo_text_extents(s->cr,buf,&ext);s->input_offsets[s->input_n]=len;s->input_advances[s->input_n++]=ext.x_advance;}
}
static double input_advance(struct host*s,int byte){for(int i=1;i<s->input_n;i++)if(s->input_offsets[i]>=byte)return byte==s->input_offsets[i]?s->input_advances[i]:s->input_advances[i-1];return s->input_advances[s->input_n-1];}
static void draw_input(struct host*s,int field,int start,int x,int y,int w,int h,int size,bool mono,const char*placeholder,bool active){
 char*t=input_value(s,field);int n=strlen(t);int cur=CLAMP((int)s->cursor[field],start,n)-start,anchor=CLAMP((int)s->anchor[field],start,n)-start;
 input_layout(s,t+start,size,mono);double pos=input_advance(s,cur),other=input_advance(s,anchor),end=s->input_advances[s->input_n-1];
 s->input_shift=MAX(0,MIN(s->input_shift,(int)MAX(0,end-w+4)));
 if(pos-s->input_shift>w-4)s->input_shift=(int)ceil(pos-w+4);else if(pos<s->input_shift)s->input_shift=(int)pos;
 cairo_save(s->cr);cairo_rectangle(s->cr,x,y,w,h);cairo_clip(s->cr);
 int left=x-s->input_shift;uint32_t fg=cfg_color(C_TEXT);
 if(active&&cur!=anchor)ui_fill(s->cr,left+MIN(pos,other),y+3,fabs(pos-other),h-6,3,cfg_color(C_SELECTED));
 if(* (t+start)){if(mono)ui_mono(s->cr,t+start,left,y,h,size,0,fg);else ui_text(s->cr,t+start,left,y,h,size,0,fg);}
 else ui_text(s->cr,placeholder,x+(active?4:0),y,h,size,0,cfg_color(C_MUTED));
 if(active&&cur==anchor&&((!s->display&&!s->preview_caret_explicit)||(s->focused&&(!cfg_motion()||s->caret_on))))ui_fill(s->cr,left+pos,y+(h-size-5)/2,1.3,size+5,0,fg);
 cairo_restore(s->cr);
 if(active||(!field&&(s->mode==1||s->mode==2||s->mode==72)&&s->app_context==0)){s->input_field=field;s->input_start=start;s->input_x=x;s->input_y=y;s->input_w=w;s->input_h=h;}
}
void sangui_shm_shortcuts_entry(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t height){
 struct host*s=host(h);if(s&&s->mode==150&&s->cr&&w>0)draw_input(s,0,0,x,y,w,height,14,false,"Search keys, actions or submaps…",true);
}
void sangui_shm_agent_entry(uint64_t handle,const uint8_t*text,uint64_t n,int32_t x,int32_t y,int32_t w,int32_t h){
 struct host*s=host(handle);if(!s->display&&n<sizeof s->query){memcpy(s->query,text,n);s->query[n]=0;s->cursor[0]=s->anchor[0]=n;}
 if(s->mode==71||!s->display)draw_input(s,0,0,x,y,w,h,13,false,"Type here…",true);
}
static bool input_click(struct host*s,int x,int y){
 if(!(s->mode==150||((s->mode==1||s->mode==2||s->mode==72)&&s->app_context!=1)||((s->mode==7||s->mode==71||s->mode==74||s->mode==230||s->mode==77)&&s->editor_entry_active)||(s->mode==3&&(s->setting_edit||s->settings_search_focus))))return false;
 if((s->app_context==2||(s->mode==3&&!s->settings_search_focus))&&s->input_field!=1)return false;
 if(s->mode==3&&s->settings_search_focus&&s->input_field!=0)return false;
 if(s->mode==74&&(s->agenda_repeat_open||s->input_field!=s->edit_field))return false;
 if(s->app_context==0&&s->mode!=3&&s->mode!=74&&s->input_field!=0)return false;
 if(x<s->input_x||x>=s->input_x+s->input_w||y<s->input_y||y>=s->input_y+s->input_h||!s->input_n)return false;
 double p=x-s->input_x+s->input_shift;int i=0;
 while(i+1<s->input_n&&p>(s->input_advances[i]+s->input_advances[i+1])/2)i++;
 bool extend=s->keys&&xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_SHIFT,XKB_STATE_MODS_EFFECTIVE)>0;
 if(!s->input_field)s->entry_focus=true;
 queue_edit(s,s->input_field,10,extend,s->input_start+s->input_offsets[i],NULL,0);return true;
}

static void footer(struct host*s,const char*help){
 separator(s,s->height-34);ui_text(s->cr,help,20,s->height-30,26,12,0,cfg_color(C_MUTED));
}
static void app_icon(struct host*s,GIcon*icon,const char*n,int x,int y,int size){
 if(icon_draw(s->cr,icon,x,y,size))return;
 ui_fill(s->cr,x,y,size,size,size/4,cfg_color(C_LINE));
 if(n&&*n&&g_utf8_validate(n,-1,NULL)){char*first=g_utf8_substring(n,0,1);ui_center(s->cr,first,x,y,size,size,size/2,1,cfg_color(C_TEXT));g_free(first);}
}
#include "app_preferences_host.inc"
static void start_icon(struct host*s,GIcon*icon,const char*n,int x,int y,int size){if(icon_draw(s->cr,icon,x,y,size))return;uint32_t color=cfg_color(C_MUTED);ui_outline(s->cr,x+size*.2,y+size*.2,size*.6,size*.6,5,1.3,color);if(n&&*n&&g_utf8_validate(n,-1,NULL)){char*first=g_utf8_substring(n,0,1);ui_center(s->cr,first,x,y,size,size,size/3,0,color);g_free(first);}}
static void edit_shortcut_field(struct host*s,int field){
 s->edit_field=field;char*v=cfg_shortcut_field(s->context_id,field);
 snprintf(s->edit_value,sizeof s->edit_value,"%s",v?v:"");g_free(v);s->cursor[1]=strlen(s->edit_value);s->anchor[1]=0;s->input_shift=0;caret_reset(s);
}
static void open_app_context(struct host*s,const char*id,int x,int y){
 if(!cfg_valid_desktop_id(id))return;snprintf(s->context_id,sizeof s->context_id,"%s",id);
 s->app_context=1;s->context_selection=0;s->context_anchor_x=x;s->context_anchor_y=y;
 if(s->mode==1&&s->layer&&s->height<340){int limit=output_height(s);home_resize(s,limit>0?MIN(MAX(s->home_base_height,340),MAX(160,limit-60)):MAX(s->home_base_height,340));}
 context_place(s);s->pending|=REDRAW;
}
static bool shortcut_picker_begin(struct host*s){
 if(s->settings_chooser||s->app_context!=2)return false;bool native=cfg_file_picker_provider()!=0;
 if(native&&(s->width<316||s->height<324)){snprintf(s->notice,sizeof s->notice,"Native picker needs a larger surface. Choose System file dialog or type a path.");return false;}
 if(!native&&s->layer&&wl_proxy_get_version((struct wl_proxy*)s->layer)<2){snprintf(s->notice,sizeof s->notice,"System dialog unavailable on this layer version. Choose Sangui picker or type a path.");return false;}
 edit_shortcut_field(s,1);const char*current=g_path_is_absolute(s->edit_value)?s->edit_value:NULL;
 s->settings_chooser=native?(file_chooser_begin_native?file_chooser_begin_native(FILE_CHOOSE_ICON,current,"Choose shortcut icon",""):NULL):(file_chooser_begin?file_chooser_begin(FILE_CHOOSE_ICON,current,"Choose shortcut icon",""):NULL);
 if(!s->settings_chooser){snprintf(s->notice,sizeof s->notice,"File chooser unavailable. Type an icon name or path.");return false;}
 g_strlcpy(s->shortcut_chooser_id,s->context_id,sizeof s->shortcut_chooser_id);paste_cancel(s);s->pointer_pressed=false;s->input_dirty=true;s->pending|=REDRAW;
 if(!native&&s->layer){focus_grab_destroy(s->focus_grab);s->focus_grab=NULL;s->shortcut_chooser_lowered=true;zwlr_layer_surface_v1_set_layer(s->layer,ZWLR_LAYER_SHELL_V1_LAYER_BOTTOM);zwlr_layer_surface_v1_set_keyboard_interactivity(s->layer,ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_NONE);wl_surface_commit(s->surface);wl_display_flush(s->display);}
 return true;
}
static int shortcut_picker_finish(struct host*s){
 if(!s->settings_chooser||!file_chooser_state)return 0;int state=file_chooser_state(s->settings_chooser);if(state==FILE_CHOOSE_PENDING)return 0;
 const char*p=state==FILE_CHOOSE_SELECTED?file_chooser_path(s->settings_chooser):NULL;
 if(p&&strlen(p)<sizeof s->edit_value&&g_path_is_absolute(p)&&g_utf8_validate(p,-1,NULL)&&s->app_context==2&&s->edit_field==1&&!strcmp(s->context_id,s->shortcut_chooser_id)){g_strlcpy(s->edit_value,p,sizeof s->edit_value);s->cursor[1]=s->anchor[1]=strlen(s->edit_value);snprintf(s->notice,sizeof s->notice,"Icon selected · Save field to apply");}
 else if(state==FILE_CHOOSE_UNAVAILABLE)snprintf(s->notice,sizeof s->notice,"System dialog unavailable. Choose Sangui picker in Settings.");
 else if(state==FILE_CHOOSE_SELECTED||state==FILE_CHOOSE_ERROR)snprintf(s->notice,sizeof s->notice,"Invalid or too-long icon path.");
 settings_picker_cancel(s);s->input_dirty=true;caret_reset(s);
 if(s->shortcut_chooser_lowered&&s->layer){s->shortcut_chooser_lowered=false;zwlr_layer_surface_v1_set_layer(s->layer,ZWLR_LAYER_SHELL_V1_LAYER_TOP);zwlr_layer_surface_v1_set_keyboard_interactivity(s->layer,wl_proxy_get_version((struct wl_proxy*)s->layer)>=4?ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_ON_DEMAND:ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_EXCLUSIVE);wl_surface_commit(s->surface);wl_display_flush(s->display);}
 s->pending|=REDRAW;return 3;
}
static void alias_chips(struct host*s,int x,int y,int w,int h){
 char**aliases=cfg_shortcut_aliases(s->context_id);uint32_t fg=cfg_color(C_TEXT),muted=cfg_color(C_MUTED);int at=x+4,end=x+w-4;
 if(!aliases||!aliases[0])ui_text_fit(s->cr,"Add search aliases",at+2,y,end-at-4,h,12,0,muted);
 for(int j=0;aliases&&aliases[j]&&j<8;j++){
   int cw=MIN(112,(int)ceil(ui_width(s->cr,aliases[j],11,0))+25);if(cw>end-at){char more[16];snprintf(more,sizeof more,"+%d",(int)g_strv_length(aliases)-j);ui_text_fit(s->cr,more,at,y,end-at,h,11,0,muted);break;}
   int ch=MIN(h-4,20),cy=y+(h-ch)/2;ui_fill(s->cr,at,cy,cw,ch,5,cfg_color(C_HOVER));ui_text_fit(s->cr,aliases[j],at+5,cy,cw-22,ch,11,0,fg);
   int bx=at+cw-16;bool hot=hover(s,bx,cy,16,ch);if(hot)ui_fill(s->cr,bx,cy,16,ch,4,cfg_color(C_SELECTED));
   int mx=bx+8,my=cy+ch/2;color(s->cr,hot?fg:muted);cairo_set_line_width(s->cr,1.3);cairo_move_to(s->cr,mx-3,my-3);cairo_line_to(s->cr,mx+3,my+3);cairo_move_to(s->cr,mx+3,my-3);cairo_line_to(s->cr,mx-3,my+3);cairo_stroke(s->cr);
   if(s->alias_hit_count<8){int i=s->alias_hit_count++;s->alias_hits[i].x=bx;s->alias_hits[i].y=cy;s->alias_hits[i].w=16;s->alias_hits[i].h=ch;s->alias_hits[i].index=j;}
   at+=cw+4;
 }
 g_strfreev(aliases);
}
int32_t sangui_shm_host_context_meta(uint64_t h,int32_t kind,int32_t field,uint8_t*out,uint64_t cap){
 struct host*s=host(h);GDesktopAppInfo*a=NULL;char*custom=NULL;const char*t="";
 if(kind==0){a=g_desktop_app_info_new(s->context_id);custom=cfg_shortcut_field(s->context_id,0);t=custom?custom:a?g_app_info_get_display_name(G_APP_INFO(a)):s->context_id;}
 else if(kind==1&&field>=0&&field<4){custom=cfg_shortcut_field(s->context_id,field);t=custom?custom:"";}
 else if(kind==2)t=s->notice;
 size_t n=t?strlen(t):0;if(n>cap)n=0;if(n)memcpy(out,t,n);g_free(custom);if(a)g_object_unref(a);return (int32_t)n;
}
void sangui_shm_host_context_mask(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t ht){struct host*s=host(h);material_shape(s->cr,x,y,w,ht,10);cairo_clip(s->cr);}
void sangui_shm_host_context_entry(uint64_t h,int32_t field,int32_t x,int32_t y,int32_t w,int32_t ht){draw_input(host(h),1,0,x,y,w,ht,12,false,field==3?"e.g. телега, тг":"Desktop default",true);}
void sangui_shm_host_context_aliases(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t ht){alias_chips(host(h),x,y,w,ht);}
static void draw_app_context(struct host*s){
 if(!s->app_context)return;context_place(s);s->alias_hit_count=0;s->cursor_hit_count=0;
 int32_t state[]={s->app_context,s->context_x,s->context_y,s->context_w,s->context_h,s->context_selection,s->edit_field,cfg_is_pin(s->context_id),s->folder[0]!=0,cfg_shortcut_hidden(s->context_id)};
 cairo_save(s->cr);cairo_reset_clip(s->cr);sangui_shm_host_paint_context((uintptr_t)s,state,G_N_ELEMENTS(state));cairo_restore(s->cr);
 if(s->settings_chooser)sangui_shm_agent_choose_draw((uintptr_t)s);
}
static int app_context_event(struct host*s,int event){
 if(s->settings_chooser)return shortcut_picker_finish(s);
 int x=s->click_x-s->context_x,y=s->click_y-s->context_y;
 if(s->app_context==1){
   int pick=-1;if(event&KEY){if(s->keycode==1)pick=s->context_selection;else if(s->keycode==2&&s->context_selection>0)s->context_selection--;else if(s->keycode==3&&s->context_selection<3)s->context_selection++;}
   if(event&CLICK){if(x<0||x>=s->context_w||y<0||y>=s->context_h){s->app_context=0;s->filter_valid=false;s->pending|=REDRAW;return 0;}if(s->click_button==0x110)pick=context_pick(s,s->click_x,s->click_y);}
   if(pick==0){s->app_context=0;return start_launch(s,s->context_id)==0?1:0;}
   if(pick==1){s->app_context=0;if(!cfg_toggle_pin(s->context_id)){taskbar_invalidate();return 3;}return 0;}
   if(pick==2){s->app_context=0;int r=s->folder[0]?cfg_remove_from_folder(s->folder,s->context_id):cfg_shortcut_hide(s->context_id,!cfg_shortcut_hidden(s->context_id));if(!r){s->filter_valid=false;return 3;}return 0;}
   if(pick==3){s->app_context=2;context_place(s);edit_shortcut_field(s,0);}
 }else{
   bool save=(event&KEY)&&s->keycode==1;
   if(event&CLICK&&s->click_button==0x110){
     if(context_icon_browse(s,s->click_x,s->click_y)){shortcut_picker_begin(s);return 3;}
     if(x<0||x>=s->context_w||y<0||y>=s->context_h){s->app_context=1;context_place(s);return 0;}
     int remove=alias_remove_at(s,s->click_x,s->click_y);
     if(remove>=0){if(!cfg_shortcut_remove_alias(s->context_id,remove)){s->filter_valid=false;config_revision++;snprintf(s->notice,sizeof s->notice,"Alias removed");return 3;}return 0;}
     int field=context_edit_pick(s,s->click_x,s->click_y);
     if(field>=0&&field!=s->edit_field){edit_shortcut_field(s,field);s->notice[0]=0;}
     else {int button=sangui_shm_host_context_button(s->context_x,s->context_y,s->context_w,s->context_h,s->click_x,s->click_y);if(button==1){s->app_context=1;context_place(s);s->notice[0]=0;return 0;}if(button==2)save=true;}
   }
   if(save){if(cfg_shortcut_set(s->context_id,s->edit_field,s->edit_value)){snprintf(s->notice,sizeof s->notice,"Invalid value");return 0;}
     s->anchor[1]=s->cursor[1];caret_reset(s);s->filter_valid=false;config_revision++;taskbar_invalidate();snprintf(s->notice,sizeof s->notice,"Saved");return 3;}
 }
 return 0;
}
int32_t sangui_shm_runner_count(uint64_t h){struct host*s=host(h);return !s->query[0]?0:s->local_provider_kind?MAX(1,s->local_provider_count):s->query[0]=='>'||s->provider_id[0]?1:MAX(1,runner_app_total(s));}
int32_t sangui_shm_runner_geometry(uint64_t h,int32_t*out,uint64_t cap){
 struct host*s=host(h);if(!s||!out||cap<4)return 0;
 out[0]=s->mode;out[1]=s->requested_h?s->requested_h:s->height;
 out[2]=s->mode==2?s->runner_output_height:output_height(s);
 out[3]=s->mode==2?s->runner_position:cfg_runner_position();
 return 1;
}
int32_t sangui_shm_runner_bottom(uint64_t h){return runner_bottom(host(h));}
int32_t sangui_shm_runner_motion(void){return cfg_animation_enabled(MOTION_RUNNER_RESULTS);}
int32_t sangui_shm_runner_visible(uint64_t h){struct host*s=host(h);return s->runner_visual>0?MIN(s->height,s->runner_visual):s->height;}
void sangui_shm_runner_frame(uint64_t h,int32_t height,int32_t animate){struct host*s=host(h);s->runner_visual=height;s->runner_frames=animate!=0;}
int32_t sangui_shm_launcher_closing(uint64_t h){return host(h)->launcher_closing;}
int32_t sangui_shm_launcher_done(uint64_t h){struct host*s=host(h);return s->launcher_closing&&!s->open_animating;}
int32_t sangui_shm_launcher_dismiss(uint64_t h){
 struct host*s=host(h);if(!launcher_mode(s)||!s->display||!s->layer||!s->open_started||s->settings_chooser||!cfg_animation_enabled(opening_component(s))||cfg_animation_scheme()==3)return 0;
 if(s->launcher_closing)return 1;
 struct wl_region*r=wl_compositor_create_region(s->compositor);if(!r)return 0;
 s->launcher_closing=true;s->open_animating=true;s->runner_frames=false;
 s->pending&=~(CLICK|KEY|DISMISS);s->pending|=REDRAW;s->focused=s->inside=s->pointer_pressed=s->control_down=false;
 s->start_press_active=s->start_scroll_drag=false;home_drag_cancel(s);paste_cancel(s);pointer_cursor_leave(&s->pointer_cursor);
 s->edit_head=s->edit_tail;focus_grab_destroy(s->focus_grab);s->focus_grab=NULL;
 zwlr_layer_surface_v1_set_keyboard_interactivity(s->layer,ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_NONE);
 wl_surface_set_input_region(s->surface,r);wl_region_destroy(r);wl_surface_commit(s->surface);
 return wl_display_flush(s->display)>=0||errno==EAGAIN;
}
int32_t sangui_shm_runner_capacity(uint64_t h){int n=host(h)->runner_capacity;return n>0?n:7;}
void sangui_shm_runner_set_capacity(uint64_t h,int32_t n){struct host*s=host(h);s->runner_capacity=CLAMP(n,1,7);app_page(s);}
int32_t sangui_shm_runner_offset(uint64_t h){struct host*s=host(h);runner_scroll_tick(s);s->runner_painted_gen=s->runner_generation;return s->runner_scroll_painted;}
void sangui_shm_runner_entry(uint64_t h,int32_t y){
 struct host*s=host(h);s->runner_hit_count=0;bool command=s->query[0]=='>';
 if(command)ui_mono(s->cr,">",20,y,60,19,1,cfg_color(C_ACCENT));else ui_search(s->cr,20,y+22,cfg_color(C_MUTED));
 draw_input(s,0,command?1:0,46,y+8,s->width-108,44,17,command,command?"Type a command":"Search apps and actions…",s->entry_focus&&s->app_context==0);
 ui_fill(s->cr,s->width-52,y+18,36,24,5,cfg_color(C_CARD));ui_center(s->cr,"Esc",s->width-52,y+18,36,24,11,0,cfg_color(C_MUTED));
 if(s->query[0]&&sangui_shm_runner_visible(h)>60)ui_fill(s->cr,12,runner_bottom(s)?y:y+59,s->width-24,1,0,cfg_color(C_LINE));
}
static bool local_emoji_icon(cairo_t*c,const char*emoji,int x,int y,int size,uint32_t fg){
 if(!emoji||!*emoji||!g_utf8_validate(emoji,-1,NULL))return false;
 const char*fonts[]={"Noto Color Emoji","Noto Emoji","DejaVu Sans",NULL};int bytes=(int)(g_utf8_next_char(emoji)-emoji);
 for(int i=0;fonts[i];i++){
   cairo_save(c);cairo_select_font_face(c,fonts[i],CAIRO_FONT_SLANT_NORMAL,CAIRO_FONT_WEIGHT_NORMAL);cairo_set_font_size(c,size);
   cairo_glyph_t*g=NULL;int n=0;cairo_status_t rc=cairo_scaled_font_text_to_glyphs(cairo_get_scaled_font(c),0,0,emoji,bytes,&g,&n,NULL,NULL,NULL);
   bool ok=rc==CAIRO_STATUS_SUCCESS&&n==1&&g[0].index!=0;
   if(ok){cairo_text_extents_t e;cairo_glyph_extents(c,g,n,&e);ok=e.width>0&&e.height>0;if(ok){g[0].x=x+(size-e.width)/2.0-e.x_bearing;g[0].y=y+(size-e.height)/2.0-e.y_bearing;color(c,fg);cairo_show_glyphs(c,g,n);}}
   cairo_glyph_free(g);cairo_restore(c);if(ok)return true;
 }
 return false;
}
void sangui_shm_runner_row(uint64_t h,int32_t i,int32_t y,int32_t height){
 struct host*s=host(h);int visible=sangui_shm_runner_visible(h),field=runner_bottom(s)?s->height-60:0,cap=(s->runner_capacity>0?s->runner_capacity:7)*42,span=MIN(cap,MAX(0,visible-60)),top=runner_bottom(s)?field-span:60,bottom=top+span,w=s->width;
 if(y+height<=top||y>=bottom)return;
 bool command=s->query[0]=='>',provider=s->provider_id[0]!=0,empty=(!command&&!provider&&!runner_app_total(s))||(s->local_provider_kind&&!s->local_provider_count),selected=i==s->selected;
 if(s->runner_hit_count<8&&!empty){int k=s->runner_hit_count++;s->runner_hits[k].index=i;s->runner_hits[k].y=MAX(y,top);s->runner_hits[k].h=MIN(y+height,bottom)-MAX(y,top);if(!runner_row_identity(s,i,&s->runner_hits[k].kind,&s->runner_hits[k].setting,s->runner_hits[k].identity,sizeof s->runner_hits[k].identity))s->runner_hits[k].kind=0;}
 if(!empty&&(selected||(s->py>=top&&s->py<bottom&&hover(s,8,y,w-16,height))))ui_fill(s->cr,8,y+2,w-16,height-4,7,cfg_color(C_HOVER));
 uint32_t fg=cfg_color(C_TEXT),muted=cfg_color(C_MUTED);
 if(command){
   char**argv=NULL;int argc=0;bool valid=g_shell_parse_argv(s->query+1,&argc,&argv,NULL)&&argc>0;g_strfreev(argv);
   ui_mono(s->cr,">_",18,y,height,16,1,cfg_color(C_ACCENT));ui_text(s->cr,s->notice[0]?s->notice:valid?"Run local command":"Type a command",56,y,height,14,1,valid?fg:muted);ui_text(s->cr,"Enter",w-60,y,height,11,0,muted);return;
 }
 if(s->local_provider_kind){
   if(empty){const char*t=s->local_provider_kind==1?"Enter a valid expression":s->local_provider_kind==2?"Use: unit 1 km to m":s->local_provider_kind==5&&!s->local_file_root?"Choose a file search folder in Settings":"No matching results";ui_text_fit(s->cr,t,20,y,w-40,height,13,0,muted);return;}
   if(i<0||i>=s->local_provider_count)return;
   bool emoji=s->local_provider_kind==3&&local_emoji_icon(s->cr,s->local_provider_rows[i].value,17,y+(height-24)/2,24,fg);
   if(!emoji&&!semantic_live_draw(s->cr,s->local_provider_kind==4?"window":s->local_provider_kind==5?"folder":"copy",20,y+(height-18)/2,18,muted))ui_outline(s->cr,20,y+(height-14)/2,14,14,3,1.3,muted);
   const char*row=s->local_provider_rows[i].label;if(s->local_provider_kind==3){const char*sep=strstr(row,"  ");if(sep)row=sep+2;}
   ui_text_fit(s->cr,s->notice[0]?s->notice:row,56,y,w-126,height,14,0,fg);
   if(selected)ui_text(s->cr,s->local_provider_kind==4?"Focus":s->local_provider_kind==5?"Open":"Copy",w-64,y,height,11,0,muted);return;
 }
 if(provider){
   int ix=20,iy=y+(height-18)/2;ui_outline(s->cr,ix,iy+3,14,14,3,1.3,muted);color(s->cr,fg);cairo_set_line_width(s->cr,1.6);cairo_move_to(s->cr,ix+6,iy+12);cairo_line_to(s->cr,ix+17,iy+1);cairo_line_to(s->cr,ix+11,iy+1);cairo_move_to(s->cr,ix+17,iy+1);cairo_line_to(s->cr,ix+17,iy+7);cairo_stroke(s->cr);
   ui_text_fit(s->cr,s->notice[0]?s->notice:s->provider_label,56,y,w-126,height,14,0,fg);ui_text(s->cr,"Enter",w-60,y,height,11,0,muted);return;
 }
 int extra=runner_extra_index(s,i);
 if(extra>=0){int kind=s->runner_extras[extra].kind,id=s->runner_extras[extra].setting;
   if(kind==6&&settings_search_page(id)>=0){semantic_live_draw(s->cr,"settings",20,y+11,20,muted);ui_text_fit(s->cr,sg_items[id].label,56,y+1,w-128,22,14,0,fg);ui_text_fit(s->cr,sg_pages[sg_items[id].page].title,56,y+21,w-128,17,11,0,muted);if(selected)ui_text(s->cr,"Open",w-64,y,height,11,0,muted);}
   else{semantic_live_draw(s->cr,"copy",20,y+11,20,muted);ui_text_fit(s->cr,s->runner_extras[extra].value,56,y,w-126,height,14,0,fg);if(selected)ui_text(s->cr,"Copy",w-64,y,height,11,0,muted);}return;
 }
 i=runner_app_index(s,i);
 if(empty){ui_text(s->cr,"No matching applications",20,y,height,13,0,muted);return;}
 if(i<0||i>=s->result_count)return;
 GAppInfo*a=s->results[i];const char*id=g_app_info_get_id(a);char*name=cfg_shortcut_field(id,0);const char*n=name?name:g_app_info_get_display_name(a);GIcon*icon=icon_override(id);
 app_icon(s,icon?icon:g_app_info_get_icon(a),n,18,y+8,26);if(icon)g_object_unref(icon);
 cairo_save(s->cr);cairo_rectangle(s->cr,56,y,w-(selected?132:70),height);cairo_clip(s->cr);ui_text(s->cr,n,56,y,height,14,0,fg);cairo_restore(s->cr);
 if(selected)ui_text(s->cr,"Enter",w-66,y,height,11,0,muted);g_free(name);
}
void sangui_shm_runner_context(uint64_t h){draw_app_context(host(h));}
void sangui_shm_preview_runner_context(uint64_t h){struct host*s=host(h);if(s->result_count)open_app_context(s,g_app_info_get_id(s->results[0]),s->width-24,runner_bottom(s)?s->height-80:90);}
void sangui_shm_preview_runner_aliases(uint64_t h){struct host*s=host(h);sangui_shm_preview_runner_context(h);if(s->app_context==1){s->app_context=2;edit_shortcut_field(s,0);context_place(s);}}
static int runner_event(struct host*s,int event){
 int pick=-1,total=s->local_provider_kind?s->local_provider_count:s->query[0]=='>'||s->provider_id[0]?1:runner_app_total(s);
 if(event&KEY){if(s->keycode==1)pick=s->selected;else if(s->keycode==2||s->keycode==3){int delta=s->keycode==2?-1:1;if(runner_bottom(s))delta=-delta;s->selected=CLAMP(runner_keyboard_start(s,total)+delta,0,MAX(0,total-1));runner_scroll_reveal(s);}}
 if(event&CLICK){int field_y=runner_bottom(s)?s->height-60:0;if(s->click_button==0x110&&s->click_x>=s->width-52&&s->click_x<s->width-16&&s->click_y>=field_y+18&&s->click_y<field_y+42)return 1;if(s->click_x>=8&&s->click_x<s->width-8)for(int j=0;j<s->runner_hit_count;j++)if(s->click_y>=s->runner_hits[j].y&&s->click_y<s->runner_hits[j].y+s->runner_hits[j].h){pick=s->runner_hits[j].index;break;}}
 if(pick<0||pick>=total||!s->query[0])return 0;
 if((event&KEY)&&s->query[0]!='>'&&!s->provider_id[0]&&pick!=s->runner_presented_selected){s->pending|=REDRAW;return 0;}
 if(s->display&&(event&CLICK)&&(s->runner_click_gen!=s->runner_generation||s->runner_click_index!=pick))return 0;
 if(s->provider_id[0]){if(!s->filter_valid||s->filter_revision!=config_revision||strcmp(s->filtered_query,s->query))return 0;if((event&KEY)||(event&CLICK&&s->click_button==0x110)){
   if(s->local_provider_kind==4&&!local_window_pick_valid(s,pick,(event&KEY)!=0)){s->pending|=REDRAW;return 0;}
   s->selected=pick;return 4;}return 0;}
 int extra=runner_extra_index(s,pick);
 if(extra>=0){
   if((event&CLICK)&&s->click_button!=0x110)return 0;
   if(!runner_painted_identity(s,pick,true)){s->pending|=REDRAW;return 0;}
   s->selected=pick;int kind=s->runner_extras[extra].kind;
   if(kind==6)return settings_search_page(s->runner_extras[extra].setting)>=0?7:0;
   if(!cfg_runner_provider_enabled(local_provider_id(kind)))return 0;
   gchar*argv[]={"wl-copy","--type","text/plain;charset=utf-8","--",s->runner_extras[extra].value,NULL};
   bool ok=g_spawn_async(NULL,argv,NULL,G_SPAWN_SEARCH_PATH|G_SPAWN_STDOUT_TO_DEV_NULL|G_SPAWN_STDERR_TO_DEV_NULL,NULL,NULL,NULL,NULL);
   if(!ok)g_strlcpy(s->notice,"Copy unavailable · install wl-clipboard",sizeof s->notice);return ok?1:0;
 }
 if(s->query[0]!='>'){if(!runner_painted_identity(s,pick,(event&KEY)!=0)){s->pending|=REDRAW;return 0;}pick=runner_app_index(s,pick);if(pick<0||pick>=s->result_count)return 0;}
 if(s->click_button==0x111&&(event&CLICK)&&s->query[0]!='>'){open_app_context(s,g_app_info_get_id(s->results[pick]),s->click_x,s->click_y);return 0;}
 if((event&CLICK)&&s->click_button!=0x110)return 0;
 if(s->query[0]=='>'){GError*err=NULL;gchar**argv=NULL;gint argc=0;bool ok=g_shell_parse_argv(s->query+1,&argc,&argv,&err)&&argc>0&&g_spawn_async(NULL,argv,NULL,G_SPAWN_SEARCH_PATH,NULL,NULL,NULL,&err);g_strfreev(argv);if(err){snprintf(s->notice,sizeof s->notice,"Could not run command: %.130s",err->message);g_error_free(err);}return ok?1:0;}
 return start_launch(s,g_app_info_get_id(s->results[pick]))==0?1:0;
}
void sangui_shm_local_window_fixture_guard(uint64_t h,int32_t drain){struct host*s=host(h);if(!s||s->display||s->mode!=2)return;s->local_window_fixture_guard=true;if(drain)ipc_events();}
int32_t sangui_shm_local_provider_fixture_pick(uint64_t h,int32_t index){struct host*s=host(h);if(s->display||s->mode!=2||!s->local_provider_kind||index<0||index>=s->local_provider_count)return 0;s->selected=index;s->keycode=1;return runner_event(s,KEY);}
int32_t sangui_shm_provider_fixture_click(uint64_t h){struct host*s=host(h);if(s->display||s->mode!=2||!s->provider_id[0])return 0;s->keycode=1;return runner_event(s,KEY);}
void sangui_shm_start_search_icon(uint64_t h,int32_t x,int32_t y){ui_search(host(h)->cr,x,y,cfg_color(C_MUTED));}
void sangui_shm_start_entry(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t height){struct host*s=host(h);draw_input(s,0,0,x,y,w,height,13,false,"Search apps",s->app_context==0&&s->entry_focus);}
int32_t sangui_shm_start_pointer_over(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t height){return hover(host(h),x,y,w,height);}
void sangui_shm_start_back_glyph(uint64_t h,int32_t x,int32_t y){cairo_t*c=host(h)->cr;color(c,cfg_color(C_TEXT));cairo_new_path(c);cairo_set_line_width(c,1.5);cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);cairo_move_to(c,x+7,y);cairo_line_to(c,x,y+7);cairo_line_to(c,x+7,y+14);cairo_stroke(c);}
void sangui_shm_start_grid_meta(uint64_t h,int32_t*out,uint64_t len){
 struct host*s=host(h);if(len<6)return;start_scroll_tick(s);s->start_scroll_painted=start_scroll_pixel(s);s->start_painted_selected=s->selected;s->start_painted_valid=true;
 out[0]=s->result_count+s->folder_count;out[1]=s->query[0]!=0;out[2]=s->selected;out[3]=s->entry_focus;out[4]=s->start_scroll_painted;out[5]=s->start_scroll_drag||start_scrollbar_hit(s,s->px,s->py);
}
void sangui_shm_start_clip(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t height){cairo_t*c=host(h)->cr;cairo_save(c);cairo_rectangle(c,x,y,w,height);cairo_clip(c);}
void sangui_shm_start_unclip(uint64_t h){cairo_restore(host(h)->cr);}
int32_t sangui_shm_start_hot(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t height,int32_t top,int32_t viewport){struct host*s=host(h);return s->py>=top&&s->py<top+viewport&&hover(s,x,y,w,height);}
static const char*start_item_name(struct host*s,int i,char**owned){
 if(i<0||i>=s->folder_count+s->result_count)return "";
 if(i<s->folder_count)return s->folders[i];
 GAppInfo*a=s->results[i-s->folder_count];*owned=cfg_shortcut_field(g_app_info_get_id(a),0);return *owned?*owned:g_app_info_get_display_name(a);
}
void sangui_shm_start_item_icon(uint64_t h,int32_t i,int32_t x,int32_t y,int32_t size){
 struct host*s=host(h);if(i<0||i>=s->folder_count+s->result_count)return;char*custom_name=NULL;const char*n=start_item_name(s,i,&custom_name);GIcon*owned=NULL,*icon=NULL;
 if(i<s->folder_count)icon=owned=g_themed_icon_new("folder");else{GAppInfo*a=s->results[i-s->folder_count];owned=icon_override(g_app_info_get_id(a));icon=owned?owned:g_app_info_get_icon(a);}
 start_icon(s,icon,n,x,y,size);if(owned)g_object_unref(owned);g_free(custom_name);
}
void sangui_shm_start_item_text(uint64_t h,int32_t i,int32_t x,int32_t y,int32_t w,int32_t height,int32_t size,int32_t two){
 struct host*s=host(h);char*custom_name=NULL;const char*n=start_item_name(s,i,&custom_name);
 if(two)ui_two_lines(s->cr,n,x,y,w,height,size,cfg_color(C_TEXT));else ui_text_fit(s->cr,n,x,y,w,height,size,0,cfg_color(C_TEXT));g_free(custom_name);
}
void sangui_shm_start_notice_text(uint64_t h,const uint8_t*t,uint64_t n,int32_t x,int32_t y,int32_t w,int32_t height,int32_t size){char*text=g_strndup((const char*)t,n);ui_text_fit(host(h)->cr,text,x,y,w,height,size,0,cfg_color(C_MUTED));g_free(text);}
void sangui_shm_start_context(uint64_t h){draw_app_context(host(h));}

int32_t sangui_shm_menu_event(uint64_t h,int32_t event){
    struct host*s=host(h);if(s->app_context&&s->settings_chooser)return shortcut_picker_finish(s);
    if(!(event&(KEY|CLICK)))return 0;
    if(s->app_context)return app_context_event(s,event);
    if(s->mode==2)return runner_event(s,event);
    if(s->mode==1&&((event&KEY)&&s->keycode==6)){s->entry_focus=!s->entry_focus;if(!s->entry_focus)start_scroll_focus(s);s->pending|=REDRAW;return 3;}
    if(s->mode==1&&(event&CLICK)&&s->click_button==0x110&&s->click_x>=s->width-52&&s->click_x<s->width-12&&s->click_y>=12&&s->click_y<50){home_view_set(s,0);return 3;}
    int pick=-1;
    int total=s->result_count+s->folder_count,step=s->mode==1?start_cols(s):1;
    int old_selected=s->selected;
    if(event&KEY){if(s->keycode==1)pick=s->selected;else if(s->mode==1)s->selected=start_grid_selection(start_layout(s),s->selected,s->keycode);
      else if(s->keycode==2&&s->selected>=step)s->selected-=step;else if(s->keycode==3&&s->selected<total-1)s->selected=MIN(total-1,s->selected+step);else if(s->keycode==4&&s->selected>0)s->selected--;else if(s->keycode==5&&s->selected+1<total)s->selected++;}


    if(s->selected!=old_selected){s->last_selected=old_selected;if(s->mode==1&&event&KEY)start_scroll_ensure(s);else transition(s);}
    if((event&CLICK)&&(s->click_button==0x110||s->click_button==0x111)){
      if(s->mode==1&&start_grid_pick(s,s->click_x,s->click_y)>=0)pick=start_grid_pick(s,s->click_x,s->click_y);
      else if(s->mode!=1&&s->click_x>=16&&s->click_x<424&&s->click_y>=146&&s->click_y<461)pick=s->offset+(s->click_y-146)/35;
    }
    if(s->mode==1&&pick>=0){bool keyboard=(event&KEY)!=0;StartGrid grid=start_layout(s);if(!s->start_painted_valid||(keyboard&&(s->start_scroll_active||pick!=s->start_painted_selected||start_grid_ensure(grid,start_scroll_hit_pixel(s),pick)!=start_scroll_hit_pixel(s)))){s->pending|=REDRAW;return 0;}}
    if((event&CLICK)&&s->click_button==0x111){
      if(pick>=s->folder_count&&pick<s->folder_count+s->result_count){open_app_context(s,g_app_info_get_id(s->results[pick-s->folder_count]),s->click_x,s->click_y);s->pending|=REDRAW;}
      return 0;
    }
    if(pick>=0&&pick<s->folder_count){snprintf(s->folder,sizeof s->folder,"%s",s->folders[pick]);s->query[0]=0;s->cursor[0]=s->anchor[0]=0;s->selected=0;start_scroll_reset(s);s->pending|=REDRAW;return 0;}
    pick-=s->folder_count;
    if(pick>=0 && pick<s->result_count){
        return start_launch(s,g_app_info_get_id(s->results[pick]))==0?1:0;
    }return 0;
}

/* Headless synthetic fixture: real pointer callbacks/event routing, never launches applications. */
int32_t sangui_shm_start_scroll_fixture(uint64_t h,int32_t offset){
 struct host*s=host(h);StartGrid g=start_layout(s);if(s->display||s->mode!=1||start_home_active(s)||g.max_scroll<80)return -1;
 start_scroll_reset(s);s->inside=true;s->px=16;s->py=g.top+10;s->pending=0;
 pointer_axis(s,NULL,0,WL_POINTER_AXIS_VERTICAL_SCROLL,wl_fixed_from_int(9));if(start_scroll_pixel(s)!=27||s->start_scroll_active||start_scroll_hit_pixel(s)!=0)return -2;
 s->start_scroll_painted=start_scroll_pixel(s);
 int pick=start_grid_pick(s,s->px,s->py);if(pick<0)return -3;
 pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_PRESSED);pointer_axis(s,NULL,0,WL_POINTER_AXIS_VERTICAL_SCROLL,wl_fixed_from_int(25));s->pending=0;
 pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_RELEASED);if(s->pending&CLICK)return -4;
 s->px=s->width-8;s->py=g.top+g.viewport-1;pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_PRESSED);
 if(!s->start_scroll_drag)return -5;pointer_motion(s,NULL,0,wl_fixed_from_int(s->px),wl_fixed_from_int(g.top+g.viewport-1));s->pending=0;
 pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_RELEASED);if(s->start_scroll_drag||s->pending&CLICK||start_scroll_pixel(s)!=g.max_scroll)return -6;
 start_scroll_reset(s);s->selected=0;s->entry_focus=false;s->keycode=11;sangui_shm_menu_event(h,KEY);if(s->selected!=g.count-1||start_scroll_pixel(s)!=g.max_scroll)return -7;s->keycode=1;if(sangui_shm_menu_event(h,KEY)!=0)return -9;
 if(start_grid_pick(s,16,g.top-1)>=0||start_grid_pick(s,16,g.top+g.viewport)>=0)return -8;
 start_scroll_set(s,offset,true);s->inside=false;s->entry_focus=true;s->selected=0;s->pending=0;return 0;
}
static int home_raw(uint8_t*out,uint64_t cap,const char*value){
 size_t n=value?strlen(value):0;if(n>cap){n=cap;while(n&&((unsigned char)value[n]&0xc0)==0x80)n--;}
 if(n)memcpy(out,value,n);return (int)n;
}
void sangui_shm_home_round(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t ht,int32_t r,int32_t role,int32_t outline){struct host*s=host(h);if(!s->cr)return;if(outline)ui_outline(s->cr,x,y,w,ht,r,1.2,cfg_color(role));else ui_fill(s->cr,x,y,w,ht,r,cfg_color(role));}
void sangui_shm_home_center(uint64_t h,const uint8_t*t,uint64_t n,int32_t x,int32_t y,int32_t w,int32_t ht,int32_t size,int32_t role){struct host*s=host(h);if(!s->cr||n>512)return;char*v=g_strndup((const char*)t,n);ui_two_lines(s->cr,v,x,y,w,ht,size,cfg_color(role));g_free(v);}
void sangui_shm_home_vector(uint64_t h,int32_t k,int32_t x,int32_t y,int32_t role){struct host*s=host(h);if(!s->cr)return;cairo_t*c=s->cr;uint32_t col=cfg_color(role);const char*names[]={"text","folder","search","profile","lock","logout","power","save","settings","apps",NULL,"forward","redo","back"};
 if(k>=0&&k<(int)G_N_ELEMENTS(names)&&names[k]&&semantic_live_draw(c,names[k],x,y,18,col))return;
 cairo_save(c);cairo_new_path(c);cairo_translate(c,x,y);color(c,col);cairo_set_line_width(c,1.5);cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);cairo_set_line_join(c,CAIRO_LINE_JOIN_ROUND);
 if(k==2){ui_search(c,0,0,col);}
 else if(k==3){cairo_arc(c,9,5,3.2,0,6.283185307);cairo_stroke(c);cairo_arc(c,9,16,6.2,3.25,6.16);cairo_stroke(c);}
 else if(k==4){cairo_rectangle(c,3,8,12,8);cairo_stroke(c);cairo_arc(c,9,8,4,3.141592654,6.283185307);cairo_stroke(c);}
 else if(k==5){cairo_move_to(c,8,2);cairo_line_to(c,2,2);cairo_line_to(c,2,16);cairo_line_to(c,8,16);cairo_move_to(c,7,9);cairo_line_to(c,16,9);cairo_move_to(c,12,5);cairo_line_to(c,16,9);cairo_line_to(c,12,13);cairo_stroke(c);}
 else if(k==6){cairo_arc(c,9,9,6.5,-0.75,4.0);cairo_stroke(c);cairo_move_to(c,9,1);cairo_line_to(c,9,8);cairo_stroke(c);}
 else if(k==7){cairo_move_to(c,9,1);cairo_line_to(c,9,11);cairo_move_to(c,5,7);cairo_line_to(c,9,11);cairo_line_to(c,13,7);cairo_move_to(c,2,13);cairo_line_to(c,2,16);cairo_line_to(c,16,16);cairo_line_to(c,16,13);cairo_stroke(c);}
 else if(k==8){cairo_arc(c,9,9,5.1,0,6.283185307);cairo_stroke(c);cairo_arc(c,9,9,2,0,6.283185307);cairo_stroke(c);for(int i=0;i<8;i++){double a=i*0.785398163; cairo_move_to(c,9+cos(a)*5.1,9+sin(a)*5.1);cairo_line_to(c,9+cos(a)*7,9+sin(a)*7);}cairo_stroke(c);}
 else if(k==13){cairo_move_to(c,12,3);cairo_line_to(c,6,9);cairo_line_to(c,12,15);cairo_stroke(c);}
 else if(k==12){cairo_arc(c,9,9,6.1,-.8,4.2);cairo_stroke(c);cairo_move_to(c,15,2);cairo_line_to(c,15,7);cairo_line_to(c,10,7);cairo_stroke(c);}
 else if(k==11){cairo_move_to(c,6,3);cairo_line_to(c,12,9);cairo_line_to(c,6,15);cairo_stroke(c);}
 else if(k==10){cairo_move_to(c,1,8);cairo_line_to(c,9,1);cairo_line_to(c,17,8);cairo_move_to(c,4,7);cairo_line_to(c,4,16);cairo_line_to(c,14,16);cairo_line_to(c,14,7);cairo_stroke(c);}
 else if(k==0){cairo_rectangle(c,4,1,11,16);cairo_move_to(c,7,6);cairo_line_to(c,12,6);cairo_move_to(c,7,10);cairo_line_to(c,12,10);cairo_stroke(c);}
 else if(k==1){cairo_move_to(c,1,5);cairo_line_to(c,7,5);cairo_line_to(c,9,7);cairo_line_to(c,17,7);cairo_line_to(c,17,16);cairo_line_to(c,1,16);cairo_close_path(c);cairo_stroke(c);}
 else {for(int i=0;i<4;i++){cairo_rectangle(c,2+(i%2)*8,2+(i/2)*8,6,6);cairo_stroke(c);}}
 cairo_new_path(c);cairo_restore(c);}
static bool home_scene_current(struct host*s){return s->home_painted_generation&&s->home_painted_revision==config_revision&&s->home_painted_view==s->home_view&&s->home_painted_scroll==s->home_scroll&&s->home_painted_pending==s->home_pending&&s->home_painted_focus==s->home_focus&&s->home_painted_w==s->width&&s->home_painted_h==s->height;}
void sangui_shm_home_presented(uint64_t h){struct host*s=host(h);if(!home_scene_current(s)){if(!++s->home_painted_generation)s->home_painted_generation=1;s->home_painted_revision=config_revision;s->home_painted_view=s->home_view;s->home_painted_scroll=s->home_scroll;s->home_painted_pending=s->home_pending;s->home_painted_focus=s->home_focus;s->home_painted_w=s->width;s->home_painted_h=s->height;}}
int32_t sangui_shm_home_activation_current(uint64_t h){struct host*s=host(h);return home_scene_current(s)&&s->home_activation_generation==s->home_painted_generation;}
static void home_places_refresh(struct host*s){g_strfreev(s->home_place_ids);s->home_place_ids=cfg_start_places_enabled()?cfg_start_places_ids():g_new0(char*,1);s->home_places_revision=config_revision;}
int32_t sangui_shm_home_places(uint64_t h){struct host*s=host(h);if(!s->home_place_ids||s->home_places_revision!=config_revision)home_places_refresh(s);return (int)g_strv_length(s->home_place_ids);}
int32_t sangui_shm_home_place_label(uint64_t h,int32_t i,uint8_t*out,uint64_t cap){struct host*s=host(h);int n=sangui_shm_home_places(h);if(i<0||i>=n)return 0;char*l=cfg_start_place_label(s->home_place_ids[i]);int len=home_raw(out,cap,l);g_free(l);return len;}
int32_t sangui_shm_home_places_enable(uint64_t h,int32_t enable){struct host*s=host(h);int rc=cfg_start_places_set_enabled(enable);if(!rc){config_revision++;home_places_refresh(s);}return rc;}
int32_t sangui_shm_home_grid_rows(void){return cfg_start_grid_rows();}
int32_t sangui_shm_home_places_enabled(void){return cfg_start_places_enabled();}
int32_t sangui_shm_home_places_fixture_change(uint64_t h,int32_t kind){
 struct host*s=host(h);if(!s||s->display||s->mode!=1)return 0;
 if(kind==0){if(!semantic_live_set_pack("gear"))return 0;config_revision++;return 1;}
 if(kind==1){char**ids=cfg_start_places_ids();int n=(int)g_strv_length(ids);bool ok=n>=3&&!strcmp(ids[0],"home")&&!strcmp(ids[2],"documents");if(ok){char*t=ids[0];ids[0]=ids[2];ids[2]=t;ok=cfg_start_places_set_ids((const char*const*)ids,n)==0;}g_strfreev(ids);if(ok)config_revision++;return ok;}
 return 0;
}
static const char*place_semantic_role(const char*id){return !strcmp(id,"home")?"place-home":!strcmp(id,"downloads")?"place-downloads":!strcmp(id,"documents")?"place-documents":NULL;}
static int place_icon_draw(struct host*s,const char*id,int x,int y,int size,uint32_t fg){
 const char*role=place_semantic_role(id);if(role)return semantic_live_draw(s->cr,role,x,y,size,fg);
 char*name=cfg_start_place_icon(id);GIcon*icon=NULL;
 if(name&&g_path_is_absolute(name)&&g_file_test(name,G_FILE_TEST_IS_REGULAR)){GFile*f=g_file_new_for_path(name);icon=g_file_icon_new(f);g_object_unref(f);}
 else if(name&&!g_path_is_absolute(name))icon=g_themed_icon_new_with_default_fallbacks(name);
 int ok=icon&&icon_draw(s->cr,icon,x,y,size);if(icon)g_object_unref(icon);g_free(name);
 return ok||semantic_live_draw(s->cr,"folder",x,y,size,fg);
}
void sangui_shm_home_place_icon(uint64_t h,int32_t i,int32_t x,int32_t y,int32_t size){
 struct host*s=host(h);if(!s->cr||i<0||i>=sangui_shm_home_places(h))return;
 const char*id=s->home_place_ids[i];if(place_icon_draw(s,id,x,y,size,cfg_color(C_MUTED)))return;
 int glyph=!strcmp(id,"home")?10:!strcmp(id,"downloads")?7:!strcmp(id,"documents")?0:1;
 sangui_shm_home_vector(h,glyph,x+(size-18)/2,y+(size-18)/2,C_MUTED);
}

/* Profile Settings owns writes. Weak hooks allow the independent Start preview to consume the same keys until merged. */
static void home_profile_load(struct host*s){if(s->home_profile_name)return;s->home_profile_name=cfg_profile_name();if(!s->home_profile_name||!*s->home_profile_name){g_free(s->home_profile_name);s->home_profile_name=g_strdup(s->display?g_get_user_name():"Profile");}}
int32_t sangui_shm_home_profile_name(uint64_t h,uint8_t*out,uint64_t cap){struct host*s=host(h);home_profile_load(s);return home_raw(out,cap,s->home_profile_name);}
int32_t sangui_shm_home_profile_width(uint64_t h){struct host*s=host(h);home_profile_load(s);if(s->cr)s->home_profile_width=CLAMP((int)ceil(ui_width(s->cr,s->home_profile_name,12,0))+39,36,124);return s->home_profile_width?s->home_profile_width:76;}
static int profile_avatar_paint(struct host*s,int x,int y,int size){
 double x1,y1,x2,y2;cairo_clip_extents(s->cr,&x1,&y1,&x2,&y2);bool visible=x+size>x1&&y+size>y1&&x<x2&&y<y2;
 uint64_t now=millis();bool motion=visible&&s->display&&cfg_animation_scheme()<2&&!s->launcher_closing;
 unsigned frame=(unsigned)sangui_shm_cfg_avatar_frame(now,motion);
 int drawn=profile_avatar_draw_frame(s->cr,x,y,size,frame);
 if(drawn==2&&motion)s->avatar_due=now+(unsigned)sangui_shm_cfg_avatar_delay(now);
 return drawn;
}
void sangui_shm_home_avatar(uint64_t h,int32_t x,int32_t y,int32_t size){struct host*s=host(h);if(!profile_avatar_paint(s,x,y,size)){ui_fill(s->cr,x,y,size,size,size/2.,cfg_color(C_CARD));sangui_shm_home_vector(h,3,x+(size-18)/2,y+(size-18)/2,C_TEXT);}}
int32_t sangui_shm_home_power_mask(uint64_t h){struct host*s=host(h);if(s->home_power_mask)return s->home_power_mask;if(!s->display)return 30;int mask=1;if(cfg_lock_setting(8))mask|=1<<1;const char*session=g_getenv("XDG_SESSION_ID");GDBusConnection*bus=g_bus_get_sync(G_BUS_TYPE_SYSTEM,NULL,NULL);if(bus){if(session&&*session)mask|=1<<2;const char*methods[]={"CanPowerOff","CanReboot"};for(int i=0;i<2;i++){GVariant*r=g_dbus_connection_call_sync(bus,"org.freedesktop.login1","/org/freedesktop/login1","org.freedesktop.login1.Manager",methods[i],NULL,G_VARIANT_TYPE("(s)"),G_DBUS_CALL_FLAGS_NONE,450,NULL,NULL);if(r){const char*v;g_variant_get(r,"(&s)",&v);if(!strcmp(v,"yes")||!strcmp(v,"challenge"))mask|=1<<(3+i);g_variant_unref(r);}}g_object_unref(bus);}s->home_power_mask=mask;return mask;}
void sangui_shm_profile_settings(uint64_t h){struct host*s=host(h);s->settings_tab=10;s->settings_scroll=0;s->selected=0;s->pending|=REDRAW;}
void sangui_shm_home_drag_reset(uint64_t h){struct host*s=host(h);if(!s->home_drag_armed)s->home_drag_count=0;else if(s->home_drag_revision!=config_revision||s->home_drag_width!=s->width||s->home_drag_height!=s->height){s->home_drag_suppress=true;home_drag_cancel(s);s->home_drag_count=0;}home_drag_visual(s);}
void sangui_shm_home_drag_register(uint64_t h,int32_t item,int32_t x,int32_t y,int32_t w,int32_t height,int32_t focus){struct host*s=host(h);if(s->home_drag_armed||s->home_drag_count>=32)return;int i=s->home_drag_count++;s->home_drag_cells[i].item=item;s->home_drag_cells[i].x=x;s->home_drag_cells[i].y=y;s->home_drag_cells[i].w=w;s->home_drag_cells[i].h=height;s->home_drag_cells[i].focus=focus;}
int32_t sangui_shm_home_drag_offset(uint64_t h,int32_t item,int32_t field){struct host*s=host(h);if(!s->home_drag_active)return 0;for(int i=0;i<s->home_drag_count;i++)if(s->home_drag_cells[i].item==item){if(field==0)return i==s->home_drag_source?1:i==s->home_drag_target&&s->home_drag_mode?2:0;if(field==1)return lround(s->home_drag_cells[i].dx);if(field==2)return lround(s->home_drag_cells[i].dy);}return 0;}
int32_t sangui_shm_home_drag_ghost(uint64_t h,int32_t field){struct host*s=host(h);if(!s->home_drag_active)return -1;if(field==3)return s->home_drag_mode;if(field==4)return s->home_drag_target<0?-1:s->home_drag_cells[s->home_drag_target].item;return field==0?s->home_drag_cells[s->home_drag_source].item:field==1?(s->home_drag_keyboard?s->home_drag_x:s->px):s->home_drag_keyboard?s->home_drag_y:s->py;}
int32_t sangui_shm_home_drag_fixture(uint64_t h,int32_t phase){
 struct host*s=host(h);if(s->display||s->mode!=1||s->home_drag_count<3||g_strcmp0(g_getenv("SANGUI_START_DRAG_FIXTURE"),"1"))return -1;
 int a=1,b=2;__typeof__(s->home_drag_cells[0])*r=&s->home_drag_cells[a],*t=&s->home_drag_cells[b];
 if(phase==0){s->inside=true;s->px=r->x+r->w/2;s->py=r->y+r->h/2;
 pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_PRESSED);
 pointer_motion(s,NULL,0,wl_fixed_from_int(t->x+3),wl_fixed_from_int(t->y+t->h/2));return s->home_drag_active&&s->home_drag_target==b&&s->home_drag_mode==0?0:-2;}
 if(phase==1){pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_RELEASED);return !s->home_drag_active&&!(s->pending&CLICK)&&s->home_revision!=config_revision?0:-3;}
 if(phase==2){s->inside=true;s->px=r->x+r->w/2;s->py=r->y+r->h/2;pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_PRESSED);pointer_motion(s,NULL,0,wl_fixed_from_int(1),wl_fixed_from_int(1));pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_RELEASED);return !s->home_drag_active&&!(s->pending&CLICK)&&s->home_revision==config_revision?0:-4;}
 if(phase==3){int f=-1;for(int i=0;i<s->home_drag_count;i++)if(s->home_drag_cells[i].item>=1000){f=i;break;}if(f<0)return -5;t=&s->home_drag_cells[f];s->inside=true;s->px=r->x+r->w/2;s->py=r->y+r->h/2;pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_PRESSED);pointer_motion(s,NULL,0,wl_fixed_from_int(t->x+t->w/2),wl_fixed_from_int(t->y+t->h/2));return s->home_drag_active&&s->home_drag_mode==1?0:-6;}
 if(phase==4){pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_RELEASED);return !s->home_drag_active&&!(s->pending&CLICK)&&s->home_revision!=config_revision?0:-7;}
 if(phase==5||phase==6||phase==7){s->home_focus=r->focus;if(!home_drag_key(s,XKB_KEY_space,true,false)||!s->home_drag_active)return -8;
 if(!home_drag_key(s,XKB_KEY_Right,false,false)||s->home_drag_target!=b)return -9;
 if(phase==7){home_drag_key(s,XKB_KEY_Escape,false,false);return !s->home_drag_active&&s->home_revision==config_revision?0:-10;}
 if(phase==6){config_revision++;home_drag_key(s,XKB_KEY_Return,false,false);return !s->home_drag_active&&s->home_ready?0:-11;}
 home_drag_key(s,XKB_KEY_Return,true,false);return !s->home_drag_active&&s->home_revision!=config_revision?0:-12;}
 return -13;
}
int32_t sangui_shm_home_hover(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t height){struct host*s=host(h);return s->inside&&s->px>=x&&s->px<x+w&&s->py>=y&&s->py<y+height?(s->pointer_pressed?2:1):0;}
int32_t sangui_shm_home_tip(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t height){struct host*s=host(h);return s->home_tip_ready&&hover(s,x,y,w,height);}
int32_t sangui_shm_home_scroll_fixture(uint64_t h,int32_t axis){struct host*s=host(h);if(s->display||s->mode!=1||s->home_view<0)return -1;pointer_enter(s,NULL,0,s->surface,wl_fixed_from_int(20),wl_fixed_from_int(80));pointer_axis(s,NULL,0,WL_POINTER_AXIS_VERTICAL_SCROLL,wl_fixed_from_int(axis));return s->home_scroll;}
int32_t sangui_shm_home_fixture_click(uint64_t h,int32_t x,int32_t y){struct host*s=host(h);if(s->display||s->mode!=1)return 0;s->click_x=x;s->click_y=y;s->click_button=0x110;s->home_activation_generation=s->home_painted_generation;return CLICK;}
int32_t sangui_shm_home_fixture_key(uint64_t h,int32_t key){struct host*s=host(h);if(s->display||s->mode!=1||key<1||key>3)return 0;s->keycode=key;if(key==1)s->home_activation_generation=s->home_painted_generation;return KEY;}
int32_t sangui_shm_home_view(uint64_t h){return start_home_active(host(h))?host(h)->home_view:-1;}
void sangui_shm_home_set_view(uint64_t h,int32_t view){home_view_set(host(h),view);}
int32_t sangui_shm_home_state(uint64_t h,int32_t field){struct host*s=host(h);return field==0?s->home_scroll:field==1?s->home_pending:field==2?s->home_focus:field==3?s->keycode:field==4?s->click_button:0;}
void sangui_shm_home_set_state(uint64_t h,int32_t field,int32_t n){struct host*s=host(h);if(field==0)home_scroll_set(s,n,true);else if(field==1)s->home_pending=CLAMP(n,0,4);else if(field==2)s->home_focus=MAX(0,n);s->pending|=REDRAW;}
int32_t sangui_shm_home_catalog(uint64_t h){
 struct host*s=host(h);if(s->home_ready&&s->home_revision==config_revision)return s->home_count;
 if(!s->apps)s->apps=g_list_sort(g_app_info_get_all(),app_compare);
 if(s->home_ready&&s->home_revision!=config_revision){g_clear_pointer(&s->home_conf,g_free);g_clear_pointer(&s->home_history,g_free);}
 if(s->home_folders)g_hash_table_destroy(s->home_folders);
 s->home_folders=g_hash_table_new_full(g_str_hash,g_str_equal,g_free,g_free);
 char**folders=cfg_folders();if(folders){for(int i=0;folders[i]&&i<32;i++){
   char**entries=cfg_folder_apps(folders[i]);if(entries)for(int j=0;entries[j]&&j<1024;j++)if(!g_hash_table_contains(s->home_folders,entries[j]))g_hash_table_insert(s->home_folders,g_strdup(entries[j]),g_strdup(folders[i]));g_strfreev(entries);
 }}
 g_strfreev(folders);
 s->home_count=0;char**ordered=cfg_folders();for(int f=0;ordered&&ordered[f]&&f<32;f++){char**members=cfg_folder_apps(ordered[f]);for(int j=0;members&&members[j]&&s->home_count<1000;j++)for(GList*l=s->apps;l;l=l->next){GAppInfo*a=l->data;const char*id=g_app_info_get_id(a);if(id&&!strcmp(id,members[j])&&g_app_info_should_show(a)&&!cfg_shortcut_hidden(id)&&!g_strcmp0(g_hash_table_lookup(s->home_folders,id),ordered[f])){bool seen=false;for(int z=0;z<s->home_count;z++)if(s->home_apps[z]==a)seen=true;if(!seen)s->home_apps[s->home_count++]=a;break;}}g_strfreev(members);}g_strfreev(ordered);
 for(GList*l=s->apps;l&&s->home_count<1000;l=l->next){GAppInfo*a=l->data;const char*id=g_app_info_get_id(a);if(cfg_valid_desktop_id(id)&&g_app_info_should_show(a)&&!cfg_shortcut_hidden(id)&&!g_hash_table_contains(s->home_folders,id))s->home_apps[s->home_count++]=a;}
 char**rank=cfg_start_order();if(rank){GHashTable*by_token=g_hash_table_new(g_str_hash,g_str_equal);for(int z=0;rank[z]&&z<1024;z++)if(!g_hash_table_contains(by_token,rank[z]))g_hash_table_insert(by_token,rank[z],GINT_TO_POINTER(z+1));
 int32_t ranks[1024],perm[1024];for(int i=0;i<s->home_count;i++){char*t=home_order_token(s,i);ranks[i]=GPOINTER_TO_INT(g_hash_table_lookup(by_token,t))-1;g_free(t);}g_hash_table_destroy(by_token);
 int n=sangui_shm_start_blood_catalog_order(ranks,s->home_count,perm,1024);if(n==s->home_count){GAppInfo*sorted[1024];for(int i=0;i<n;i++)sorted[i]=s->home_apps[perm[i]];memcpy(s->home_apps,sorted,n*sizeof *sorted);}g_strfreev(rank);}
 s->home_ready=true;s->home_revision=config_revision;return s->home_count;
}
static const char*home_category(GAppInfo*a){
 const char*c=G_IS_DESKTOP_APP_INFO(a)?g_desktop_app_info_get_categories(G_DESKTOP_APP_INFO(a)):NULL;
 const char*keys[]={"AudioVideo;","Audio;","Video;","Development;","Education;","Game;","Graphics;","Network;","Office;","Science;","Settings;","System;","Utility;"};
 const char*labels[]={"Multimedia","Multimedia","Multimedia","Development","Education","Games","Graphics","Internet","Office","Science","Settings","System","Utilities"};
 if(c)for(unsigned i=0;i<sizeof keys/sizeof *keys;i++){const char*p=strstr(c,keys[i]);if(p&&(p==c||p[-1]==';'))return labels[i];}return "Other";
}
int32_t sangui_shm_home_record(uint64_t h,int32_t i,int32_t field,uint8_t*out,uint64_t cap){
 struct host*s=host(h);if(i<0||i>=s->home_count)return 0;GAppInfo*a=s->home_apps[i];const char*id=g_app_info_get_id(a);
 if(field==0)return home_raw(out,cap,id);
 if(field==2)return home_raw(out,cap,home_category(a));
 char*text=field==3?g_strdup(g_hash_table_lookup(s->home_folders,id)):cfg_shortcut_field(id,0);
 if(field==1&&!text)text=g_strdup(g_app_info_get_display_name(a));
 if(text)g_strdelimit(text,"\t\r\n",' ');int n=home_raw(out,cap,text);g_free(text);return n;
}
void sangui_shm_home_icon(uint64_t h,int32_t i,int32_t x,int32_t y,int32_t size){
 struct host*s=host(h);if(!s->cr||i<0||i>=s->home_count)return;GAppInfo*a=s->home_apps[i];const char*id=g_app_info_get_id(a);GIcon*override=icon_override(id);
 start_icon(s,override?override:g_app_info_get_icon(a),g_app_info_get_display_name(a),x,y,size);if(override)g_object_unref(override);
}
void sangui_shm_home_folder_icon(uint64_t h,int32_t i,int32_t x,int32_t y,int32_t size){struct host*s=host(h);if(!s->cr||i<0||i>=s->home_count)return;const char*id=g_app_info_get_id(s->home_apps[i]);const char*folder=g_hash_table_lookup(s->home_folders,id);if(!folder)return;
 ui_fill(s->cr,x+2,y,size*.45,6,3,cfg_color(C_LINE));ui_fill(s->cr,x,y+4,size,size-4,7,cfg_color(C_CARD));ui_outline(s->cr,x,y+4,size,size-4,7,1,cfg_color(C_LINE));int n=0,mini=MAX(10,(size-8)/2);
 for(int j=0;j<s->home_count&&n<4;j++){const char*other=g_app_info_get_id(s->home_apps[j]);if(g_strcmp0(g_hash_table_lookup(s->home_folders,other),folder))continue;GAppInfo*a=s->home_apps[j];GIcon*override=icon_override(other);start_icon(s,override?override:g_app_info_get_icon(a),g_app_info_get_display_name(a),x+4+(n%2)*mini,y+7+(n/2)*mini,mini-1);if(override)g_object_unref(override);n++;}}
void sangui_shm_home_folder_open(uint64_t h,int32_t view,int32_t x,int32_t y,int32_t focus){struct host*s=host(h);s->home_folder_x=x;s->home_folder_y=y;s->home_folder_restore_focus=focus;home_view_set(s,view);}
int32_t sangui_shm_home_folder_anim(uint64_t h){struct host*s=host(h);return s->animating&&s->home_folder_anim_view>=1000?s->home_folder_anim_view:0;}
void sangui_shm_home_clear_cursor(uint64_t h){host(h)->cursor_hit_count=0;}
void sangui_shm_home_folder_dim(uint64_t h){struct host*s=host(h);if(!s->cr)return;double p=1;if(s->animating&&s->home_folder_anim_view>=1000){p=motion_progress(s);if(!s->home_folder_opening)p=1-p;}cairo_save(s->cr);cairo_set_source_rgba(s->cr,0,0,0,.24*p);cairo_rectangle(s->cr,0,0,s->width,MAX(1,s->height-40));cairo_fill(s->cr);cairo_restore(s->cr);}
void sangui_shm_home_folder_begin(uint64_t h){struct host*s=host(h);if(!s->cr)return;cairo_save(s->cr);if(s->animating&&s->home_folder_anim_view>=1000){double p=motion_progress(s);if(!s->home_folder_opening)p=1-p;double scale=.22+.78*p;int x=s->home_folder_x?s->home_folder_x:s->width/2,y=s->home_folder_y?s->home_folder_y:s->height/2;cairo_translate(s->cr,x*(1-scale),y*(1-scale));cairo_scale(s->cr,scale,scale);}}
void sangui_shm_home_folder_end(uint64_t h){struct host*s=host(h);if(s->cr)cairo_restore(s->cr);}
int32_t sangui_shm_home_fetch(uint64_t h,int32_t history,uint8_t*out,uint64_t cap){
 struct host*s=host(h);char**data=history?&s->home_history:&s->home_conf;if(s->mode==0)g_clear_pointer(data,g_free);if(!*data)*data=start_home_read(history);return home_raw(out,cap,*data);
}
int32_t sangui_shm_home_store(uint64_t h,int32_t history,const uint8_t*text,uint64_t n){
 struct host*s=host(h);if(!s->display)return -1;char**data=history?&s->home_history:&s->home_conf;int rc=start_home_write(history,(const char*)text,n);
 if(!rc){g_free(*data);*data=g_strndup((const char*)text,n);}else snprintf(s->notice,sizeof s->notice,"Could not save Start preferences");return rc;
}
int32_t sangui_shm_home_clear(uint64_t h,int32_t explicit){struct host*s=host(h);if(!s->display)return 0;if(!explicit&&s->home_history)return 0;g_free(s->home_history);s->home_history=g_strdup("");int rc=start_home_clear();if(rc)snprintf(s->notice,sizeof s->notice,"Could not clear local history");return rc;}
int32_t sangui_shm_home_launched(uint64_t h,uint8_t*out,uint64_t cap){struct host*s=host(h);int n=home_raw(out,cap,s->home_launched);s->home_launched[0]=0;return n;}
int32_t sangui_shm_home_launch(uint64_t h,int32_t i){
 struct host*s=host(h);if(!s->display||i<0||i>=s->home_count)return -1;GAppInfo*a=s->home_apps[i];const char*id=g_app_info_get_id(a);if(!cfg_valid_desktop_id(id)||cfg_shortcut_hidden(id))return -1;
 GDesktopAppInfo*fresh=g_desktop_app_info_new(id);bool visible=fresh&&g_app_info_should_show(G_APP_INFO(fresh));if(fresh)g_object_unref(fresh);
 if(visible&&!start_launch(s,id))return 0;snprintf(s->notice,sizeof s->notice,"Could not launch this application");return -1;
}
int32_t sangui_shm_home_context(uint64_t h,int32_t i){struct host*s=host(h);if(i<0||i>=s->home_count)return -1;const char*id=g_app_info_get_id(s->home_apps[i]);home_view_set(s,-1);open_app_context(s,id,s->click_x,s->click_y);return 0;}
int32_t sangui_shm_home_place(uint64_t h,int32_t i){
 struct host*s=host(h);if(!s->display||!sangui_shm_home_activation_current(h)||i<0||i>=sangui_shm_home_places(h))return -1;char*path=cfg_start_place_path(s->home_place_ids[i]);
 int rc=start_place_open_path(path,start_place_launch_default,NULL);g_free(path);if(!rc)return 0;snprintf(s->notice,sizeof s->notice,"%s",rc==START_PLACE_NO_HANDLER?"No usable file manager is registered":rc==START_PLACE_LAUNCH_FAILED?"Could not open folder in file manager":"Selected folder is unavailable");return -1;
}
int32_t sangui_shm_home_session(uint64_t h,int32_t action){
 struct host*s=host(h);if(!s->display)return -1;
 if(action==1){if(cfg_lock_setting(8)){sangui_shm_notice_hide();if(!sangui_lock_launch())return 0;}snprintf(s->notice,sizeof s->notice,"Locker unavailable. Run sangui lock --check.");return -1;}
 if(action<2||action>4||s->home_pending!=action||!(sangui_shm_home_power_mask(h)&(1<<action)))return -1;
 const char*session=g_getenv("XDG_SESSION_ID");if(action==2&&(!session||!*session)){snprintf(s->notice,sizeof s->notice,"Session unavailable");return -1;}
 GDBusConnection*bus=g_bus_get_sync(G_BUS_TYPE_SYSTEM,NULL,NULL);if(!bus){snprintf(s->notice,sizeof s->notice,"Session service unavailable");return -1;}
 GVariant*args=action==2?g_variant_new("(s)",session):g_variant_new("(b)",TRUE);GError*err=NULL;
 GVariant*result=g_dbus_connection_call_sync(bus,"org.freedesktop.login1","/org/freedesktop/login1","org.freedesktop.login1.Manager",action==2?"TerminateSession":action==4?"Reboot":"PowerOff",args,NULL,G_DBUS_CALL_FLAGS_NONE,2500,NULL,&err);
 g_object_unref(bus);if(result){g_variant_unref(result);return 0;}if(err){snprintf(s->notice,sizeof s->notice,"Session action failed: %.130s",err->message);g_error_free(err);}return -1;
}
int32_t sangui_shm_home_notice(uint64_t h,uint8_t*out,uint64_t cap){return home_raw(out,cap,host(h)->notice);}

int32_t sangui_shm_ipc_open(void){return ipc_open();}
void sangui_shm_ipc_close(void){idle_manager_close();ipc_close();}
int32_t sangui_shm_layout_refresh(void){return ipc_layout_refresh();}
int32_t sangui_shm_workspace_count(void){return ipc_count();}
int32_t sangui_shm_workspace_focus(int32_t i){return ipc_focus(i);}
void sangui_shm_workspace(uint64_t h,int32_t i,int32_t x,int32_t y,int32_t width,int32_t height){
    sangui_shm_rect(h,x,y,width,height,ipc_active(i)?0xe4d8da:0x242126);
    const char*t=ipc_label(i);int tw=sangui_shm_text_width(h,(const uint8_t*)t,strlen(t),13,1);
    label(h,t,x+(width-tw)/2,y,height,13,1,ipc_active(i)?0x211c24:0xf4eef3);
}
void sangui_shm_layout(uint64_t h,int32_t x,int32_t y,int32_t width,int32_t height){
    struct host*s=host(h);cairo_save(s->cr);cairo_rectangle(s->cr,x,y,width,height);cairo_clip(s->cr);
    label(h,ipc_layout(),x,y,height,13,0,0xcac0ce);cairo_restore(s->cr);
}

void sangui_shm_ipc_preview(void){ipc_preview();}
void sangui_shm_title(uint64_t h,int32_t x,int32_t y,int32_t width,int32_t height){
    if(width<=0)return;struct host*s=host(h);cairo_save(s->cr);cairo_rectangle(s->cr,x,y,width,height);cairo_clip(s->cr);
    label(h,ipc_title(),x,y,height,13,0,0xcac0ce);cairo_restore(s->cr);
}
void sangui_shm_query(uint64_t h,const uint8_t*q,uint64_t n){
    struct host*s=host(h);paste_cancel(s);if(n<sizeof s->query&&g_utf8_validate((const char*)q,(gssize)n,NULL)){if(s->mode==1)home_view_set(s,-1);memcpy(s->query,q,n);s->query[n]=0;s->cursor[0]=s->anchor[0]=n;}
}

uint64_t sangui_shm_edit_pop(uint64_t h,uint8_t*out,uint64_t cap){
 struct host*s=host(h);s->applying_edit=false;if(cap<16)return 0;
 if(s->edit_head!=s->edit_tail){
   struct edit_packet*e=&s->edit_queue[s->edit_head];uint64_t code=e->code;int len=code>>16&255;
   if(len)memcpy(out,e->text,len);clip_wipe(e,sizeof *e);s->edit_head=(s->edit_head+1)%64;s->applying_edit=true;return code;
 }
 int field=focused_paste_field(s);
 if(field<0||field!=s->paste_field){paste_cancel(s);return 0;}
 int len=paste_transport_take(s->paste,out,cap);if(len<=0)return 0;
 s->paste_field=-1;
 if(settings_native_text(s)){char*t=g_strndup((const char*)out,len);settings_native_input(s,FILE_PICK_TEXT,t);g_free(t);return 0;}
 s->applying_edit=true;return 1u|((uint64_t)field<<8)|((uint64_t)len<<16);
}
int32_t sangui_shm_edit_read(uint64_t h,int32_t field,uint8_t*out,uint64_t cap){
 if(field<0||field>1)return 0;char*t=input_value(host(h),field);size_t n=strlen(t);if(n>cap)return 0;memcpy(out,t,n);return n;
}
uint64_t sangui_shm_edit_state(uint64_t h,int32_t field){struct host*s=host(h);return field>=0&&field<2?s->cursor[field]|((uint64_t)s->anchor[field]<<8):0;}
void sangui_shm_edit_write(uint64_t h,int32_t field,const uint8_t*t,uint64_t n,int32_t cursor,int32_t anchor){
 struct host*s=host(h);if(!s->applying_edit)paste_cancel(s);s->applying_edit=false;if(field<0||field>1||n>=256||cursor<0||anchor<0||cursor>(int)n||anchor>(int)n||(n&&(!t||!g_utf8_validate((const char*)t,n,NULL))))return;
 char*value=input_value(s,field);bool changed=strlen(value)!=n||(n&&memcmp(value,t,n));
 if(changed){if(s->mode==72){clip_wipe(value,256);s->clip_click_valid=false;s->clip_pressed=false;}if(n)memcpy(value,t,n);value[n]=0;if(!field){s->selected=0;s->filter_valid=false;if(s->mode==1)start_scroll_reset(s);if(s->mode==3){s->settings_search_index=s->settings_search_scroll=0;}if(s->mode==72&&s->clip_panel)clip_panel_query(s->clip_panel,value,n);}}
 s->cursor[field]=cursor;s->anchor[field]=anchor;caret_reset(s);
}
void sangui_shm_preview_caret_queue(uint64_t h){struct host*s=host(h);queue_edit(s,0,6,false,0,NULL,0);queue_edit(s,0,5,false,0,NULL,0);queue_edit(s,0,5,false,0,NULL,0);}
void sangui_shm_preview_caret_phase(uint64_t h,int32_t on){struct host*s=host(h);s->focused=true;s->preview_caret_explicit=true;s->caret_on=on!=0;}
static int night_sync(struct host*probe,struct host*settings,struct host*menu,int timeout){
 if(!probe||!probe->night)return timeout;
 int mode=cfg_night_value(0),temp=mode>0?cfg_night_value(1):0,start=-1,end=-1,minute=-1;
 struct tm local={0};
 if(mode==2&&temp>=3000&&temp<6500){start=cfg_night_value(2);end=cfg_night_value(3);time_t now=time(NULL);if(localtime_r(&now,&local))minute=local.tm_hour*60+local.tm_min;}
 int target=sangui_shm_night_target(mode,start,end,minute,temp);
 night_gamma_configure(probe->night,target);
 uint32_t rev=night_gamma_revision(probe->night);
 if(probe->night_revision!=rev){probe->night_revision=rev;if(settings&&settings_page(settings)==SG_NIGHT)settings->pending|=REDRAW;if(menu&&menu->mode==83)menu->pending|=REDRAW;}
 if(mode==2&&temp>=3000&&temp<6500&&start>=0&&end>=0&&start!=end&&minute>=0){int next=(60-CLAMP(local.tm_sec,0,59))*1000;if(timeout<0||timeout>next)timeout=next;}
 return timeout;
}
void sangui_shm_wait(uint64_t main_handle,uint64_t menu_handle,uint64_t settings_handle,uint64_t wallpaper_handle,uint64_t tooltip_handle,int32_t timeout){
    struct host*a=host(main_handle),*b=host(menu_handle);
    struct host*hosts[9+2*OUTPUT_COUNT+DESKTOP_SURFACES]={a,b,host(settings_handle),host(wallpaper_handle),host(tooltip_handle),notice_surfaces[0],notice_surfaces[1],cc_osd_host};struct pollfd fds[320];int n=0;
    for(int i=0;i<OUTPUT_COUNT;i++){hosts[8+i]=video_backgrounds[i];hosts[8+OUTPUT_COUNT+i]=panel_surfaces[i];}
    for(int i=0;i<DESKTOP_SURFACES;i++)hosts[8+2*OUTPUT_COUNT+i]=desktop_surfaces[i];
    hosts[8+2*OUTPUT_COUNT+DESKTOP_SURFACES]=desktop_editor_surface;
    timeout=night_sync(a,host(settings_handle),b,timeout);
    int idle_status_before=idle_manager_status();
    if(ctl_fd()>=0)idle_manager_sync();
    if(idle_manager_status()!=idle_status_before&&settings_handle)host(settings_handle)->pending|=REDRAW;
    clipboard_sync(a);
    if(plugin_panel_step()&&a)a->pending|=REDRAW;
    for(size_t i=0;i<sizeof hosts/sizeof hosts[0];i++){
      struct host*s=hosts[i];if(!s)continue;
      select_output_view(s);
      if(wl_display_dispatch_pending(s->display)<0){s->pending|=CLOSED;return;}
      if(s==a)timeout=night_sync(a,host(settings_handle),b,timeout);
      paste_attach(s);paste_step(s);clipboard_thumbnail_step(s);
      if(plugin_settings_step(s->plugin_settings)){settings_scroll_cancel_press(s);s->pending&=~CLICK;s->pending|=REDRAW;}
      if((plugin_settings_pending(s->plugin_settings)||plugin_panel_pending())&&(timeout<0||timeout>50))timeout=50;
      timeout=avatar_timeout(s,update_timeout(s,caret_timeout(s,timeout)));
      if(s->pending)return;
      short events=POLLIN;if(wl_display_flush(s->display)<0){if(errno!=EAGAIN){s->pending|=CLOSED;return;}events|=POLLOUT;}
      fds[n++]=(struct pollfd){.fd=wl_display_get_fd(s->display),.events=events};
      n+=(int)paste_transport_poll(s->paste,&fds[n],&timeout,millis());
    }
    if(a&&a->clipboard.adapter){
      n+=(int)clip_wayland_fds(a->clipboard.adapter,fds+n);
      uint64_t now=millis(),deadline=clip_wayland_deadline(a->clipboard.adapter,now);
      if(deadline!=UINT64_MAX){uint64_t left=deadline>now?deadline-now:0;if(left<2147483647u&&(timeout<0||left<(uint64_t)timeout))timeout=(int)left;}
    }
    int fd=ipc_fd();if(fd>=0)fds[n++]=(struct pollfd){.fd=fd,.events=POLLIN};
    fd=ctl_fd();if(fd>=0)fds[n++]=(struct pollfd){.fd=fd,.events=POLLIN};
    fd=window_preview_fd();if(fd>=0)fds[n++]=(struct pollfd){.fd=fd,.events=POLLIN};
    fd=clip_thumb_fd();if(fd>=0)fds[n++]=(struct pollfd){.fd=fd,.events=POLLIN};
    int idle_index=n,idle_count=ctl_fd()>=0?idle_manager_poll(fds+n,&timeout):0;n+=idle_count;
    timeout=ipc_timeout(tray_timeout(timeout));
    struct chooser_poll gp;chooser_poll_prepare(&gp,fds,&n,&timeout,tray_active()||sangui_shm_media_active()||sangui_shm_notice_status()==1||sangui_shm_cc_active()||idle_manager_active()||chooser_bus_pending()||sangui_shm_weather_fetch_busy());
    int result=poll(fds,n,timeout);if(result<0&&errno!=EINTR){if(a)a->pending|=CLOSED;else if(b)b->pending|=CLOSED;}
    chooser_poll_done(&gp,fds,result);
    idle_status_before=idle_manager_status();
    if(result>=0&&idle_count)idle_manager_after_poll(fds+idle_index,idle_count);
    if(idle_manager_status()!=idle_status_before&&settings_handle)host(settings_handle)->pending|=REDRAW;
    for(size_t i=0;i<sizeof hosts/sizeof hosts[0];i++)if(hosts[i])avatar_timeout(hosts[i],0);

}

/* Private mock-compositor fixture for the actual shared wait/timer path. */
static int profile_wait_draw(uint64_t h,bool show){
 struct host*s=host(h);for(int i=0;i<50;i++){int ready=sangui_shm_begin(h);if(ready<0)return -1;if(ready){sangui_shm_fill(h,cfg_color(C_BG));if(show&&profile_avatar_paint(s,16,16,96)!=2)return -1;return sangui_shm_present(h);}sangui_shm_poll(h,20);}return -1;
}
int32_t sangui_shm_profile_wait_fixture(int32_t kind,const uint8_t*path,uint64_t len){
 if(!g_getenv("WAYLAND_SOCKET")||kind<0||kind>2||len>255)return -1;
 uint64_t h=sangui_shm_menu_at(0,160,1,0,320);if(!h)return -1;struct host*s=host(h);int rc=-1;
 sangui_shm_preview_open(h,1000);
 if(kind==2){char name[256];if(!len||memchr(path,0,len))goto done;memcpy(name,path,len);name[len]=0;if(profile_avatar_begin(s,name)||!s->avatar_job)goto done;
   uint64_t deadline=millis()+5000;while(s->avatar_job&&millis()<deadline){sangui_shm_wait(0,h,0,0,0,1000);sangui_shm_poll(h,0);}if(s->avatar_job||!cfg_profile_avatar_animation())goto done;if(profile_wait_draw(h,true)<0)goto done;rc=0;goto done;}
 if(profile_wait_draw(h,true)<0)goto done;
 /* The first decode can finish after the timer's deadline. Retain the
    notification just as the real shell loop retains it before repaint. */
 bool redraw=(sangui_shm_poll(h,0)&REDRAW)!=0;
 if(kind==0){for(int i=0;i<5;i++){uint64_t deadline=millis()+500;while(!redraw&&millis()<deadline){sangui_shm_wait(0,h,0,0,0,500);redraw=(sangui_shm_poll(h,0)&REDRAW)!=0;}if(!redraw||profile_wait_draw(h,true)<0)goto done;redraw=false;}}
 else if(s->avatar_due)goto done;
 if(profile_wait_draw(h,false)<0||s->avatar_due)goto done;sangui_shm_poll(h,0);
 {uint64_t deadline=millis()+160,now;while((now=millis())<deadline){sangui_shm_wait(0,h,0,0,0,(int)(deadline-now));if(sangui_shm_poll(h,0)&REDRAW)goto done;}}
 rc=0;
 done:sangui_shm_close(h);return rc;
}

uint64_t sangui_shm_clip_fixture_sized(int32_t populated,int32_t width,int32_t scale){
 uint64_t h=sangui_clip_preview_sized(populated,width,scale);if(h){uint32_t roles[7];shell_clip_roles(roles);clip_panel_rebind((struct clip_panel*)(uintptr_t)h,NULL,roles,false);}return h;
}
uint64_t sangui_shm_clip_fixture(int32_t populated){return sangui_shm_clip_fixture_sized(populated,320,1);}
uint64_t sangui_shm_clip_frame(uint64_t h){
 struct host*s=host(h),*parent=clipboard_owner(s->popup_parent);
 if(!parent||!s->display||s->mode!=72)return 0;
 clipboard_sync(parent);
 uint32_t roles[7];shell_clip_roles(roles);
 if(!s->clip_panel){s->clip_panel=clip_panel_open(&parent->clipboard.history,parent->clipboard.adapter,roles);if(!s->clip_panel)return 0;clip_panel_query(s->clip_panel,s->query,strlen(s->query));}
 clip_panel_rebind(s->clip_panel,parent->clipboard.adapter,roles,true);clip_panel_motion(s->clip_panel,cfg_animation_enabled(MOTION_HOVER),cfg_animation_effective_ms(MOTION_HOVER),cfg_animation_enabled(MOTION_DRAG),cfg_animation_effective_ms(MOTION_DRAG));clip_panel_frame(s->clip_panel,s->cr,millis(),cfg_animation_enabled(MOTION_HOVER)!=0);
 s->clip_render_revision=parent->clipboard.revision;
 return (uintptr_t)s->clip_panel;
}
void sangui_shm_clip_entry(uint64_t h){struct host*s=host(h);if(!cfg_clipboard_enabled())return;draw_input(s,0,0,40,38,MAX(1,s->width-54),30,13,false,"Search history",true);}
int32_t sangui_shm_clip_visible(uint64_t h){struct host*s=host(h);return s->clip_panel?clip_panel_visible(s->clip_panel):0;}
int32_t sangui_shm_clip_key(uint64_t h){return host(h)->keycode;}
int32_t sangui_shm_clip_click_action(uint64_t h){return host(h)->clip_click_target.action;}
int32_t sangui_shm_clip_count(uint64_t h){struct host*s=host(h);return s->clip_panel?clip_panel_count(s->clip_panel):0;}
int32_t sangui_shm_clip_selected(uint64_t h){struct host*s=host(h);return s->clip_panel?clip_panel_selected(s->clip_panel):0;}
void sangui_shm_clip_select(uint64_t h,int32_t index){struct host*s=host(h);if(s->clip_panel)clip_panel_select(s->clip_panel,index);}
int32_t sangui_shm_clip_action(uint64_t h,int32_t action,int32_t click){
 struct host*s=host(h),*p=clipboard_owner(s->popup_parent);
 if(!s->clip_panel||!p)return 0;
 clipboard_sync(p);
 if(click&&(!s->clip_click_valid||s->clip_click_target.action!=action))return 0;s->clip_click_valid=false;
 if(s->clip_render_revision!=p->clipboard.revision)return 0;
 uint32_t roles[7];shell_clip_roles(roles);clip_panel_rebind(s->clip_panel,p->clipboard.adapter,roles,true);
 int result=clip_panel_action_target(s->clip_panel,click?s->clip_click_target:(struct clip_target){action,0},millis());
 if(result==3){s->entry_focus=true;caret_reset(s);return 0;}
 if(result==4)return 3;
 if(result==1){if(action==2){clip_wipe(s->query,sizeof s->query);clip_wipe(s->input_cache,sizeof s->input_cache);s->cursor[0]=s->anchor[0]=s->input_shift=s->input_n=0;}p->clipboard.revision++;return 3;}
 return result<0?1:result;
}
void sangui_shm_clip_settings(uint64_t h){struct host*s=host(h);if(s){s->settings_tab=SG_SERVICES;s->selected=3;s->settings_scroll=0;s->pending|=REDRAW;}}
int32_t sangui_shm_ctl_open(void){return ctl_open();}
void sangui_shm_ctl_close(void){ctl_close();}
int32_t sangui_shm_ctl_next(void){return ctl_next();}
int32_t sangui_shm_ctl_send(const uint8_t*c,uint64_t n){char b[32];if(n>=sizeof b||memchr(c,0,n))return -1;memcpy(b,c,n);b[n]=0;return ctl_send(b);}
void sangui_shm_mode(uint64_t h,int32_t mode){struct host*s=host(h);paste_cancel(s);if(s->mode==4||s->mode==6||mode==4||mode==6)tray_scroll_reset(s);s->mode=mode;s->home_view=0;s->entry_focus=mode==2||mode==72;s->control_down=false;s->feedback_animating=false;memset(s->feedback,0,sizeof s->feedback);memset(s->drag_visuals,0,sizeof s->drag_visuals);s->control_tip[0]=0;s->control_tip_at=0;s->control_tip_ready=false;if(mode==2){s->runner_position=cfg_runner_position();s->runner_visual=60;}s->pressed_widget=0;s->widget_dragged=false;s->widget_zone=-1;}

static void typography_sync(void){char*family=cfg_font_family();typeface_configure(family,cfg_font_scale());g_free(family);}
void sangui_shm_cfg_open(void){cfg_load();typography_sync();semantic_live_load(NULL);}
void sangui_shm_group_stop(void);
void sangui_shm_cfg_close(void){sangui_shm_group_stop();plugin_panel_cancel();clip_thumb_shutdown();window_preview_shutdown();if(hover_image)cairo_surface_destroy(hover_image);hover_image=NULL;taskbar_clear();wallpaper_clear();icons_clear();semantic_live_close();cfg_close();}
void sangui_shm_cfg_reload(void){plugin_panel_cancel();icons_clear();cfg_load();typography_sync();semantic_live_load(NULL);taskbar_invalidate();config_revision++;}
uint32_t sangui_shm_color(int32_t role){return cfg_color(role);}
int32_t sangui_shm_semantic_icon(uint64_t h,const uint8_t*role,uint64_t n,int32_t x,int32_t y,int32_t size,uint32_t color){struct host*s=host(h);char name[64];if(!s||!s->cr||!role||!n||n>=sizeof name||memchr(role,0,n))return 0;memcpy(name,role,n);name[n]=0;return semantic_live_draw(s->cr,name,x,y,size,color); }
void sangui_shm_background(uint64_t h){struct host*s=host(h);char*path=cfg_background_path();image_background(s->cr,path,s->width,s->height);g_free(path);}

static int language_width(void){
 static char measured[128];static int width;
 const char*name=ipc_layout();
 if(!width||strcmp(name,measured)){
   cairo_surface_t*image=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,1,1);cairo_t*cr=cairo_create(image);
   width=CLAMP((int)ceil(ui_width(cr,name,12,0))+12,44,240);
   cairo_destroy(cr);cairo_surface_destroy(image);snprintf(measured,sizeof measured,"%s",name);
 }return width;
}
void sangui_shm_panel_inputs(int32_t*out,uint64_t n){if(n<6)return;out[0]=cfg_labels();out[1]=ipc_count();out[2]=taskbar_count();out[3]=cfg_gap();out[4]=tray_count();out[5]=tray_group_count(1);}
int32_t sangui_shm_language_width(void){return language_width();}
int32_t sangui_shm_module_requested(int32_t i){return cfg_widget_width(cfg_instance(i));}
int32_t sangui_shm_modules(void){return cfg_nmodules();}
int32_t sangui_shm_module_kind(int32_t i){return cfg_module(i);}
int32_t sangui_shm_module_zone(int32_t i){return cfg_zone(cfg_instance(i));}
int32_t sangui_shm_panel_padding(void){return cfg_padding();}
int32_t sangui_shm_panel_gap(void){return cfg_gap();}
int32_t sangui_shm_module_option(int32_t i){return cfg_instance_option(cfg_instance(i));}
int32_t sangui_shm_module_gap(int32_t i){return cfg_instance_gap(cfg_instance(i));}
int32_t sangui_shm_module_min_width(int32_t i){return cfg_instance_min_width(cfg_instance(i));}
int32_t sangui_shm_module_align(int32_t i){return cfg_instance_align(cfg_instance(i));}
static void agent_icon(cairo_t*cr,int x,int y,uint32_t fg){
 ui_outline(cr,x+1,y+1,16,13,4,1.5,fg);color(cr,fg);cairo_set_line_width(cr,1.5);cairo_move_to(cr,x+5,y+14);cairo_line_to(cr,x+4,y+17);cairo_line_to(cr,x+9,y+14);cairo_stroke(cr);
 ui_fill(cr,x+5,y+6,3,3,1.5,fg);ui_fill(cr,x+11,y+6,3,3,1.5,fg);
}
int32_t sangui_shm_task_drag_info(uint64_t h,int32_t x,int32_t tw,int32_t stride,int32_t count,int32_t*info,uint64_t len,uint64_t*ids,uint64_t cap){
 struct host*s=host(h);if(len<8||tw<=0||stride<tw||count<0)return 0;int n=MIN(count,taskbar_count());
 n=MIN(n,(int)MIN(cap,TASKBAR_LIMIT));info[0]=tw;info[1]=stride;info[2]=x;info[3]=-1;info[4]=s->px;info[5]=s->task_press_offset;
 info[6]=s->inside&&s->py>=0&&s->py<s->height;info[7]=cfg_animation_enabled(MOTION_DRAG);
 for(int i=0;i<n;i++){ids[i]=taskbar_token(i);if(s->task_dragged&&s->pointer_pressed&&!strcmp(s->pressed_task,taskbar_key(i)))info[3]=i;}
 return n;
}
void sangui_shm_task_drag_render(uint64_t h,const int32_t*pos,uint64_t n,int32_t source,int32_t target,int32_t frames){
 struct host*s=host(h);s->task_visual_count=(int)MIN(n,TASKBAR_LIMIT);memcpy(s->task_visual,pos,s->task_visual_count*sizeof(int));
 s->task_visual_source=source;s->task_visual_target=target;s->task_frames=frames!=0;
}
int32_t sangui_shm_module_begin(uint64_t h,int32_t i,int32_t x,int32_t w){
 struct host*s=host(h);if(i<0||i>=32||w<=0)return 0;s->module_id[i]=cfg_module(i);s->module_instance[i]=cfg_instance(i);s->module_x[i]=x;s->module_w[i]=w;if(i>=s->module_count)s->module_count=i+1;
 cairo_save(s->cr);cairo_rectangle(s->cr,x,0,w,s->height);cairo_clip(s->cr);return 1;
}
void sangui_shm_paint_round(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t ht,int32_t r2,uint32_t rgb){ui_fill(host(h)->cr,x,y,w,ht,r2/2.,rgb);}
void sangui_shm_paint_outline(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t ht,int32_t r2,int32_t l10,uint32_t rgb){ui_outline(host(h)->cr,x,y,w,ht,r2/2.,l10/10.,rgb);}
void sangui_shm_paint_center(uint64_t h,const uint8_t*t,uint64_t n,int32_t x,int32_t y,int32_t w,int32_t ht,int32_t size,int32_t bold,uint32_t rgb){char text[256];if(n>=sizeof text||memchr(t,0,n))return;if(n)memcpy(text,t,n);text[n]=0;ui_center(host(h)->cr,text,x,y,w,ht,size,bold,rgb);}
void sangui_shm_paint_group(uint64_t h,int32_t alpha){cairo_t*cr=host(h)->cr;if(alpha<0)cairo_push_group(cr);else{cairo_pop_group_to_source(cr);cairo_paint_with_alpha(cr,CLAMP(alpha,0,100)/100.);}}
void sangui_shm_paint_translate(uint64_t h,int32_t x,int32_t y){cairo_translate(host(h)->cr,x,y);}
uint32_t sangui_shm_panel_hover_color(uint64_t h,uint32_t base,uint32_t hot){return blend(base,hot,motion_progress(host(h)));}
void sangui_shm_panel_glyph(uint64_t h,int32_t kind,int32_t x,int32_t y,int32_t size,uint32_t rgb){
 cairo_t*cr=host(h)->cr;
 if(kind==1)ui_mark(cr,x,y,size,rgb);else if(kind==2)ui_search(cr,x,y,rgb);else if(kind==3)agent_icon(cr,x,y,rgb);else if(kind==4)ui_sliders(cr,x,y,rgb);
 else if(kind==5){color(cr,rgb);cairo_set_line_width(cr,1.6);cairo_move_to(cr,x,y+5);cairo_line_to(cr,x+5,y);cairo_line_to(cr,x+10,y+5);cairo_stroke(cr);}
 else if(kind==6){cairo_save(cr);cairo_rectangle(cr,x,y,27,18);cairo_clip(cr);cairo_set_source_rgb(cr,1,1,1);cairo_set_line_width(cr,4);cairo_move_to(cr,x,y);cairo_line_to(cr,x+27,y+18);cairo_move_to(cr,x+27,y);cairo_line_to(cr,x,y+18);cairo_stroke(cr);cairo_restore(cr);}
}
int32_t sangui_shm_panel_string(int32_t kind,int32_t row,uint8_t*out,uint64_t cap){
 const char*t=kind==0?ipc_label(row):kind==1?ipc_wm_layout():kind==2?ipc_layout():kind==3?taskbar_title(row):kind==4?cfg_sdk_plugin_text(row):"";
 size_t n=t?strlen(t):0;if(n>cap||!g_utf8_validate(t?t:"",n,NULL))return 0;if(n)memcpy(out,t,n);return (int32_t)n;
}
int32_t sangui_shm_panel_workspace_read_only(void){return ipc_workspace_read_only();}
int32_t sangui_shm_panel_workspace_active(int32_t i){return ipc_active(i);}
int32_t sangui_shm_panel_task_state(int32_t i){return taskbar_windows(i)|(taskbar_active(i)?256:0)|(taskbar_attention(i)?512:0);}
void sangui_shm_panel_task_hit(uint64_t h,int32_t i,int32_t x,int32_t w){struct host*s=host(h);if(s->task_hit_count<TASKBAR_LIMIT){struct task_hit*t=&s->task_hits[s->task_hit_count++];t->x=x;t->w=w;snprintf(t->key,sizeof t->key,"%s",taskbar_key(i));}}
int32_t sangui_shm_panel_task_visual(uint64_t h,int32_t visible,int32_t*out,uint64_t len,int32_t*positions,uint64_t cap){
 struct host*s=host(h);if(len<3||visible<0||(uint64_t)visible>cap||visible>TASKBAR_LIMIT)return 0;
 out[0]=s->task_visual_count==visible?s->task_visual_source:-1;out[1]=s->task_visual_target;out[2]=CLAMP(s->py-s->press_y,-2,2);
 if(s->task_visual_count!=visible)return 0;memcpy(positions,s->task_visual,visible*sizeof(int));return 1;
}
void sangui_shm_panel_task_icon(uint64_t h,int32_t a,int32_t x,int32_t y){
 struct host*s=host(h);uint32_t fg=cfg_color(C_TEXT),accent=cfg_color(C_ACCENT);const char*app_id=taskbar_id(a);bool settings_app=app_id&&!strcmp(app_id,"sangui.settings.desktop");
 if(settings_app?semantic_live_draw(s->cr,"settings",x,y,24,accent):taskbar_draw_icon(s->cr,a,x,y,24))return;
 if(settings_app)ui_sliders(s->cr,x+3,y+3,accent);else if(app_id&&!strcmp(app_id,"sangui.agent-hub.desktop"))agent_icon(s->cr,x+3,y+3,accent);
 else {const char*c=taskbar_name(a);ui_fill(s->cr,x,y,24,24,7,cfg_color(C_LINE));if(c&&*c&&g_utf8_validate(c,-1,NULL)){char*t=g_utf8_substring(c,0,1);ui_center(s->cr,t,x,y,24,24,14,1,fg);g_free(t);}}
}
int32_t sangui_shm_panel_notice_state(void){return (notice_panel_status==1?1:0)|(notice_panel_dnd?2:0)|(notice_panel_unread>0?4:0);}
void sangui_shm_panel_tray_state(uint64_t h,int32_t*out,uint64_t n){struct host*s=host(h);if(n<5)return;out[0]=s->tray_dragged?tray_token_index(0,s->pressed_tray):-1;out[1]=s->tray_dragged&&s->inside?tray_panel_slot(s,s->px,s->py):-1;out[2]=s->inside;out[3]=s->px;out[4]=s->py;}
int32_t sangui_shm_panel_tray_position(uint64_t h,int32_t i,int32_t base,int32_t goal,int32_t dragging){int x=goal,y=0;drag_visual_position(host(h),tray_token(0,i),base,0,goal,0,dragging!=0,&x,&y);return x;}
void sangui_shm_panel_tray_icon(uint64_t h,int32_t i,int32_t x,int32_t y,int32_t size){tray_draw(host(h)->cr,i,x,y,size);}
void sangui_shm_module_reset(uint64_t h){struct host*s=host(h);select_output_view(s);s->module_count=0;s->task_hit_count=0;s->task_visual_count=0;s->task_visual_source=-1;s->task_visual_target=-1;s->task_frames=false;memset(s->module_w,0,sizeof s->module_w);}
uint64_t sangui_shm_cc_panel_hit(uint64_t h){
 struct host*s=host(h);for(int i=0;i<s->module_count;i++)if(s->module_id[i]==M_CONTROLS&&in_rect(s->click_x,s->click_y,s->module_x[i],0,s->module_w[i],s->height)&&in_rect(s->press_x,s->press_y,s->module_x[i],0,s->module_w[i],s->height)){
   if(s->click_button==0x110&&abs(s->press_x-s->click_x)<=6&&abs(s->press_y-s->click_y)<=6)return ((uint64_t)(uint32_t)(s->module_w[i]|(cfg_instance_option(s->module_instance[i])<<16))<<32)|(uint32_t)(s->click_x-s->module_x[i]);}
 return 0;
}
int32_t sangui_shm_cc_press_state(uint64_t h,int32_t*out,uint64_t len){
 struct host*s=host(h);if(!cc_input_active(s)||!out||len<2||!s->cc_pressed||!s->control_down)return 0;
 out[0]=s->press_x;out[1]=s->press_y;return 1;
}
int32_t sangui_shm_cc_drag_state(uint64_t h,int32_t*out,uint64_t len){
 struct host*s=host(h);if(!cc_input_active(s)||!out||len<4||!s->inside||!s->cc_pressed||!s->control_down||s->cc_press_token!=s->cc_render_token)return 0;
 out[0]=s->press_x;out[1]=s->press_y;out[2]=s->px;out[3]=s->py;return 1;
}
void sangui_shm_cc_motion_frames(uint64_t h,int32_t active){struct host*s=host(h);if(s)s->cc_frames=active!=0;}
int32_t sangui_shm_cc_scroll_pixels(uint64_t h){struct host*s=host(h);if(!cc_input_active(s))return 0;int n=(int)lround(s->cc_scroll_pixels);s->cc_scroll_pixels-=n;s->cc_scroll_horizontal=0;s->cc_scroll=0;return n;}
int32_t sangui_shm_cc_scroll_desk(uint64_t h){struct host*s=host(h);if(!cc_input_active(s))return 0;bool horizontal=fabs(s->cc_scroll_horizontal)>fabs(s->cc_scroll_pixels);double*chosen=horizontal?&s->cc_scroll_horizontal:&s->cc_scroll_pixels;int n=(int)lround(*chosen);*chosen-=n;if(horizontal)s->cc_scroll_pixels=0;else s->cc_scroll_horizontal=0;s->cc_scroll=0;return n;}
int32_t sangui_shm_cc_night_state(void){
 int status=panel_probe_host?night_gamma_status(panel_probe_host->night):-1,mode=cfg_night_value(0);
 if(status<0||mode<0)return -1;if(!mode||(status==0&&mode==1))return 0;if(status==2)return mode==2?2:1;if(status==3)return 4;if(mode==2&&status==0)return 3;return -1;
}
int32_t sangui_shm_cc_scroll(uint64_t h){struct host*s=host(h);if(!cc_input_active(s))return 0;int n=s->cc_scroll;s->cc_scroll=0;s->cc_scroll_pixels=0;s->cc_scroll_horizontal=0;return n;}
int32_t sangui_shm_cc_app_icon(uint64_t h,const uint8_t*name,uint64_t len,int32_t x,int32_t y,int32_t size){
 struct host*s=host(h);if(!s||!s->cr||!name||len>=128||size<1||size>64)return 0;
 char token[128];memcpy(token,name,len);token[len]=0;
 for(uint64_t i=0;i<len;i++)if(!g_ascii_isalnum(token[i])&&token[i]!='.'&&token[i]!='_'&&token[i]!='-'&&token[i]!='+')return 0;
 if(len&&token[0]=='.')return 0;
 GIcon*g=g_themed_icon_new(len?token:"application-x-executable");int ok=icon_draw(s->cr,g,x,y,size);g_object_unref(g);
 if(!ok&&len){g=g_themed_icon_new("application-x-executable");ok=icon_draw(s->cr,g,x,y,size);g_object_unref(g);}return ok;
}
void sangui_shm_cc_render_token(uint64_t h,uint64_t token){struct host*s=host(h);if(s&&s->cc_render_token!=token){s->cc_render_token=token;s->cc_click_valid=false;s->cc_pressed=false;}}
int32_t sangui_shm_cc_mixer_enabled(void){return cfg_cc_mixer();}
void sangui_shm_cc_cursor_clip(uint64_t h,int32_t top,int32_t bottom){struct host*s=host(h);if(cc_input_active(s)||s->mode==80){s->cc_clip_top=top;s->cc_clip_bottom=bottom;s->cc_clip_left=0;s->cc_clip_right=s->width;}}
void sangui_shm_cc_cursor_clip_rect(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t height){struct host*s=host(h);if(cc_input_active(s)||s->mode==80){s->cc_clip_left=x;s->cc_clip_right=x+w;s->cc_clip_top=y;s->cc_clip_bottom=y+height;}}
void sangui_shm_cc_back_set(uint64_t h,int32_t enabled){struct host*s=host(h);if(s&&s->mode==83)s->cc_quick_back=enabled!=0;}
int32_t sangui_shm_cc_back_enabled(uint64_t h){struct host*s=host(h);return s&&s->mode==83&&s->cc_quick_back;}
int32_t sangui_shm_cc_back_hit(uint64_t h){struct host*s=host(h);if(!s||s->mode!=83||!s->cc_quick_back||!s->cc_click_valid||!in_rect(s->press_x,s->press_y,10,5,32,38)||!in_rect(s->click_x,s->click_y,10,5,32,38))return 0;s->cc_click_valid=false;return 1;}
int32_t sangui_shm_cc_pointer(uint64_t h,int32_t*out,uint64_t len){
 struct host*s=host(h);if(!cc_input_active(s)||!s->cc_click_valid||len<4)return 0;
 s->cc_click_valid=false;out[0]=s->press_x;out[1]=s->press_y;out[2]=s->click_x;out[3]=s->click_y;return 1;
}
void sangui_shm_cc_gesture_fixture(uint64_t h,int32_t phase,int32_t x,int32_t y){
 struct host*s=host(h);if(!cc_input_active(s)||s->display||phase<1||phase>3)return;
 s->inside=true;
 if(phase==3){pointer_motion(s,NULL,0,wl_fixed_from_int(x),wl_fixed_from_int(y));return;}
 s->px=x;s->py=y;
 pointer_button(s,NULL,0,0,0x110,phase==1?WL_POINTER_BUTTON_STATE_PRESSED:WL_POINTER_BUTTON_STATE_RELEASED);
}
void sangui_shm_cc_pointer_fixture(uint64_t h,int32_t scenario){
 struct host*s=host(h);if(!s||s->display||s->mode!=83)return;
 s->inside=true;s->px=50;s->py=scenario==1?30:70;
 uint32_t button=scenario==2?0x111:0x110;
 if(scenario!=3)pointer_button(s,NULL,0,0,button,WL_POINTER_BUTTON_STATE_PRESSED);
 s->py=70;if(scenario==4)pointer_leave(s,NULL,0,NULL);
 pointer_button(s,NULL,0,0,button,WL_POINTER_BUTTON_STATE_RELEASED);
}
int32_t sangui_shm_clock_origin(uint64_t h){struct host*s=host(h);return s?s->popup_clock_id:0;}
int32_t sangui_shm_agent_button_edges_fixture(uint64_t h,int32_t*out,uint64_t cap){struct host*s=host(h);if(!s||s->display||s->mode!=0||!out)return -1;int n=0;for(int i=0;i<s->module_count;i++)if(s->module_id[i]==M_AGENT_HUB){if((uint64_t)n>=cap)return -1;out[n++]=sangui_shm_agent_button_edge(s->module_x[i],s->module_w[i],s->width);}return n;}
int32_t sangui_shm_panel_click(uint64_t h){
 struct host*s=host(h);select_output_view(s);int x=s->click_x;s->popup_x=-1;int language=s->language_click_instance;s->language_click_instance=0;
 if(s->click_button==0x110&&s->pressed_tray){
   int source=tray_token_index(0,s->pressed_tray),dest=tray_panel_slot(s,x,s->click_y);
   bool drag=s->tray_dragged||abs(s->press_x-x)>6||abs(s->press_y-s->click_y)>6;
   s->pressed_tray=0;s->tray_dragged=false;s->pending|=REDRAW;
   if(drag){if(source<0||dest<0)return 0;
     if(dest==tray_count()){return !tray_move(0,source,1,tray_group_count(1))?6:0;}
     if(dest<tray_count())tray_move(0,source,0,dest+(source<dest));return 0;
   }
   if(source<0||dest!=source)return 0;
 }
 int ti=task_hit_at(s,x);
 if(s->click_button==0x110&&s->pressed_task[0]){
   bool drag=s->task_dragged||abs(s->press_x-x)>8||abs(s->press_y-s->click_y)>8;
   if(drag&&s->task_hit_count&&s->click_y>=0&&s->click_y<s->height){
     int first=s->task_hits[0].x,tw=s->task_hits[0].w,stride=tw+cfg_gap();
     int last=first+(s->task_hit_count-1)*stride+tw;
     if(x>=first&&x<last)ti=MIN(s->task_hit_count-1,(x-first+cfg_gap()/2)/stride);
     else ti=-1;
   }
   if(ti>=0&&s->click_y>=0&&s->click_y<s->height){const char*dest=s->task_hits[ti].key;
     if(drag)taskbar_move(s->pressed_task,dest);
     else if(!strcmp(s->pressed_task,dest))taskbar_activate(dest);}
   s->pressed_task[0]=0;s->task_dragged=false;s->pending|=REDRAW;return 0;
 }
 if(ti>=0){
   if(s->click_button==0x111){
     struct task_hit*t=&s->task_hits[ti];int i=taskbar_find(t->key);if(i<0)return 0;
     s->popup_x=t->x+t->w/2;snprintf(s->context_task,sizeof s->context_task,"%s",t->key);
     snprintf(s->context_id,sizeof s->context_id,"%s",taskbar_id(i));s->context_address[0]=0;
     for(int j=0;j<taskbar_windows(i);j++){const char*addr=taskbar_address(i,j);if(!s->context_address[0]||ipc_task_active(ipc_task_index(addr)))snprintf(s->context_address,sizeof s->context_address,"%s",addr);}
     return 8;
   }return 0;
 }
 for(int i=0;i<s->module_count;i++)if(x>=s->module_x[i]&&x<s->module_x[i]+s->module_w[i]){
   int id=s->module_id[i],dx=x-s->module_x[i],w=s->module_w[i];
   if(id==M_TRAY){
     int n=tray_count(),dest=dx/TRAY_SLOT;
     if(dest>=n)return dest==n&&(n+1)*TRAY_SLOT<=w?6:0;
     s->popup_x=s->module_x[i]+dest*TRAY_SLOT+TRAY_SLOT/2;
     return tray_activate(dest,s->click_button,s->click_x,s->click_y)?4:0;
   }
   if(s->click_button!=0x110)return 0;
   if(id==M_START)return 1;if(id==M_RUNNER)return 2;if(id==M_SETTINGS)return 3;
   if(id==M_LANGUAGE){if(s->display&&language>0&&language==s->module_instance[i])ipc_keyboard_layout_cycle();return 0;}
   if(id==M_CLOCK&&w>=72&&(cfg_notification_bell_left()?dx<36:dx>=w-36)){s->popup_x=s->module_x[i]+(cfg_notification_bell_left()?18:w-18);return 80;}
   if(id==M_AGENT_HUB){char output[24]="0";for(int j=0;j<OUTPUT_COUNT;j++)if(s->outputs[j].wl&&s->outputs[j].entered){snprintf(output,sizeof output,"%u",s->outputs[j].name);break;}const char*edge=sangui_shm_agent_button_edge(s->module_x[i],w,s->width)?"left":"right";char*args[]={"/proc/self/exe","agent-hub-drawer",output,(char*)edge,NULL};g_spawn_async(NULL,args,NULL,0,NULL,NULL,NULL,NULL);return 0;}
   if(id==M_CLOCK||(id>=M_CPU&&id<=M_RESOURCES)){
     s->popup_x=s->module_x[i]+(id==M_CLOCK&&w>=72?(cfg_notification_bell_left()?36:0)+(w-36)/2:w/2);
     if(id==M_CLOCK)s->popup_clock_id=s->module_instance[i];
     return id==M_CLOCK?74:id==M_MEDIA?76:75;
   }
   if(id==M_WEATHER){if(w<24)return 0;s->popup_x=s->module_x[i]+w/2;return 77;}
   if(id==M_CLIPBOARD){s->popup_x=s->module_x[i]+w/2;return 72;}
   if(id==M_CONTROLS&&sangui_shm_cc_panel_hit(h)){s->popup_x=s->click_x;return 83;}
   if(id==M_WORKSPACES&&!ipc_workspace_read_only()&&dx>=4){int j=(dx-4)/36;if(j<ipc_count())ipc_focus(j);}
   
   if(id>=M_PLUGIN)plugin_panel_click(cfg_module_name(id),cfg_plugin_label(id));
   return 0;
 }
 return 0;
}
void sangui_shm_task_drag_fixture(uint64_t h,int32_t phase){
 struct host*s=host(h);if(s->display||s->task_hit_count<3)return;
 int first=s->task_hits[0].x+s->task_hits[0].w/2,last=s->task_hits[2].x+s->task_hits[2].w/2;
 if(phase==0){s->inside=true;s->px=first;s->py=s->height/2;pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_PRESSED);pointer_motion(s,NULL,0,wl_fixed_from_int(last-16),wl_fixed_from_int(s->py-1));}
 else if(phase==1)pointer_motion(s,NULL,0,wl_fixed_from_int(first+4),wl_fixed_from_int(s->py));
 else if(phase==4)pointer_motion(s,NULL,0,wl_fixed_from_int(last-16),wl_fixed_from_int(s->py));
 else {if(phase==3)pointer_leave(s,NULL,0,NULL);pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_RELEASED);if(phase==2)sangui_shm_panel_click(h);}
}
int32_t sangui_shm_popup_center(uint64_t h,int32_t mode){
 struct host*s=host(h);
 if(mode==1||mode==2)return s->width/2;
 if(mode==10&&s->hover_task_x>=0)return s->hover_task_x;
 if((mode==4||mode==8||mode==72||mode==83||(mode>=74&&mode<=77))&&s->popup_x>=0)return s->popup_x;
 int want=mode==1?M_START:mode==2?M_RUNNER:mode==3?M_SETTINGS:mode==4||mode==6?M_TRAY:mode==72?M_CLIPBOARD:mode==77?M_WEATHER:0;
 if(mode==6)s->popup_x=-1;
 for(int i=0;i<s->module_count;i++)if(s->module_id[i]==want&&s->module_w[i]>0){
   if(want==M_TRAY){int offset=tray_count()*TRAY_SLOT;if(offset+TRAY_SLOT<=s->module_w[i])return s->module_x[i]+offset+TRAY_SLOT/2;}
   else return s->module_x[i]+s->module_w[i]/2;
 }
 return s->width/2;
}
static int module_pos(int id){for(int i=0;i<cfg_nmodules();i++)if(id>=10000?cfg_instance(i)==id:cfg_module(i)==id)return i;return -1;}
static const char*module_title(int id){
 if(id==M_WORKSPACES&&ipc_workspace_read_only())return "Tags (read-only)";
 if(id==M_CONTROLS)return "Device controls";if(id==M_WEATHER)return "Weather forecast";
 const char*n[]={NULL,"Workspaces","Start","Open windows","Window layout","Keyboard language","Clock","Settings","System tray","Flexible space","Screenshot","Quick run","Agent Hub","Clipboard history"};
 if(id==M_RESOURCES)return "Resources";
 if(id>=M_CPU&&id<=M_MEDIA){const char *widgets[]={"CPU usage","Memory usage","GPU usage","Disk usage","Network speed","Media"};return widgets[id-M_CPU];}
 return id>=1&&id<=M_CLIPBOARD?n[id]:cfg_module_name(id);
}
static const char*module_short(int id){
 if(id==M_CONTROLS)return "Controls";if(id==M_WEATHER)return "Weather";
 const char*n[]={NULL,"Spaces","Start","Tasks","Layout","Language","Clock","Settings","Tray","Spacer","Shot","Quick run","Agent Hub","Clipboard"};
 if(id==M_RESOURCES)return "Resources";
 if(id>=M_CPU&&id<=M_MEDIA){const char *widgets[]={"CPU","RAM","GPU","Disk","Net","Media"};return widgets[id-M_CPU];}
 return id>=1&&id<=M_CLIPBOARD?n[id]:cfg_plugin_label(id);
}
static void widget_symbol(struct host*s,int id,int x,int y){
 uint32_t fg=cfg_color(C_TEXT),a=cfg_color(C_ACCENT);
 const char*role=id==M_SETTINGS?"settings":id==M_CLIPBOARD?"clipboard":id==M_TASKS?"window":id==M_TRAY?"more":id==M_MEDIA?"play":id==M_WM_LAYOUT?"apps":id==M_WEATHER?"weather-clear":NULL;
 if(role&&semantic_live_draw(s->cr,role,x,y,18,fg))return;
 if(id==M_START)ui_mark(s->cr,x,y,18,a);
 else if(id==M_RUNNER)ui_search(s->cr,x,y,fg);
 else if(id==M_SETTINGS||id==M_CONTROLS)ui_sliders(s->cr,x,y,fg);
 else if(id==M_AGENT_HUB)agent_icon(s->cr,x,y,fg);
 else if(id==M_CLIPBOARD){ui_outline(s->cr,x+1,y+3,16,15,2,1.5,fg);ui_fill(s->cr,x+5,y,8,5,2,a);}
 else if(id==M_WORKSPACES){for(int i=0;i<3;i++)ui_fill(s->cr,x+i*7,y+3,5,12,2,i==1?a:fg);}
 else if(id==M_TASKS){for(int i=0;i<2;i++)ui_fill(s->cr,x+i*10,y+2,8,14,2,i==0?fg:cfg_color(C_MUTED));}
 else if(id==M_TRAY){for(int i=0;i<3;i++)ui_fill(s->cr,x+i*7,y+6,5,5,2,fg);}
 else if(id==M_WM_LAYOUT){ui_fill(s->cr,x,y+2,8,14,1,a);ui_fill(s->cr,x+10,y+2,8,6,1,fg);ui_fill(s->cr,x+10,y+10,8,6,1,fg);}
 else if(id==M_CLOCK){ui_outline(s->cr,x+1,y+1,16,16,8,1.3,fg);ui_fill(s->cr,x+8,y+4,2,7,1,fg);ui_fill(s->cr,x+8,y+9,5,2,1,fg);}
 else if(id==M_MEDIA){ui_fill(s->cr,x+5,y+2,2,14,1,a);ui_fill(s->cr,x+5,y+2,10,2,1,a);ui_fill(s->cr,x+13,y+2,2,10,1,a);ui_fill(s->cr,x+1,y+12,6,5,2,fg);ui_fill(s->cr,x+9,y+8,6,5,2,fg);}
 else if((id>=M_CPU&&id<=M_NETWORK)||id==M_RESOURCES){ui_outline(s->cr,x+1,y+1,16,16,3,1.3,fg);for(int i=0;i<3;i++)ui_fill(s->cr,x+4+i*4,y+12-3*i,2,3+3*i,1,i==2?a:fg);}
 else if(id==M_LANGUAGE)ui_center(s->cr,"EN",x-1,y,20,18,11,1,fg);
 else ui_center(s->cr,id==M_SPACER?"···":"+ ",x-1,y,20,18,13,1,fg);
}
int32_t sangui_shm_designer_active(uint64_t h){return host(h)->settings_tab==0&&!settings_content_hidden(host(h));}
int32_t sangui_shm_designer_module_id(int32_t i){return cfg_instance(i);}
int32_t sangui_shm_designer_library_count(void){return 21+cfg_plugin_count();}
int32_t sangui_shm_designer_library_id(int32_t i){const int ids[]={M_WORKSPACES,M_START,M_RUNNER,M_TASKS,M_WM_LAYOUT,M_LANGUAGE,M_CLOCK,M_TRAY,M_SPACER,M_SETTINGS,M_AGENT_HUB,M_CLIPBOARD,M_CPU,M_MEMORY,M_GPU,M_DISK,M_NETWORK,M_MEDIA,M_CONTROLS,M_RESOURCES,M_WEATHER};return i>=0&&i<21?ids[i]:i>=21&&i<21+cfg_plugin_count()?cfg_sdk_plugin_library_id(i-21):0;}
int32_t sangui_shm_designer_zone_scroll(uint64_t h,int32_t z){(void)h;(void)z;return 0;}
int32_t sangui_shm_designer_library_scroll(uint64_t h){(void)h;return 0;}
void sangui_shm_designer_geometry(uint64_t h,int32_t*out,uint64_t n){struct host*s=host(h);if(n<5)return;widget_scroll_tick(s);memcpy(out,s->widget_metrics,5*sizeof(int32_t));}
void sangui_shm_host_designer_symbol(uint64_t h,int32_t type,int32_t x,int32_t y){widget_symbol(host(h),type,x,y);}
void sangui_shm_host_designer_border(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t height,uint32_t fg){ui_outline(host(h)->cr,x+.5,y+.5,w-1,height-1,7,1,fg);}
int32_t sangui_shm_host_designer_meta(int32_t type,int32_t kind,uint8_t*out,uint64_t cap){
 const char*t=kind?module_title(type):module_short(type);size_t n=strlen(t);if(n>cap)return 0;memcpy(out,t,n);return (int32_t)n;
}
void sangui_shm_designer_begin(uint64_t h){
 struct host*s=host(h);s->widget_drag_count=s->widget_hits_count;memcpy(s->widget_drag_hits,s->widget_hits,s->widget_drag_count*sizeof s->widget_hits[0]);s->widget_hits_count=0;int ox=settings_origin(s);widget_metrics_update(s);cairo_save(s->cr);cairo_rectangle(s->cr,ox,104,s->width-ox,s->height-140);cairo_clip(s->cr);cairo_translate(s->cr,ox,-s->widget_scroll_y);
 int32_t state[]={cfg_panel_undo_available(),s->widget_metrics[1]};sangui_shm_host_paint_designer(h,0,state,G_N_ELEMENTS(state));
}
void sangui_shm_designer_zone(uint64_t h,int32_t z,int32_t x,int32_t y,int32_t w,int32_t height){
 struct host*s=host(h);int32_t state[]={z,x,y,w,height,s->widget_dragged&&widget_zone_at(s,s->px,s->py)==z,s->widget_dragged&&!s->pressed_widget&&s->widget_zone==z};
 sangui_shm_host_paint_designer(h,1,state,G_N_ELEMENTS(state));
}
void sangui_shm_designer_zone_count(uint64_t h,int32_t z,int32_t n){
 int32_t state[]={z,n,0};sangui_shm_host_paint_designer(h,2,state,G_N_ELEMENTS(state));
}
void sangui_shm_designer_module(uint64_t h,int32_t id,int32_t z,int32_t x,int32_t y,int32_t w,int32_t height){
 struct host*s=host(h);int ox=settings_origin(s),mx=s->px-ox;
 if(s->widget_hits_count<128)s->widget_hits[s->widget_hits_count++]=(struct widget_hit){id,z,x+ox,y-s->widget_scroll_y,w,height};
 if(y-s->widget_scroll_y+height<=104||y-s->widget_scroll_y>=s->height-36)return;
 int bx=x,by=y,gx=x,gy=y;
 if(z>=0&&s->widget_dragged&&s->pressed_widget>=10000&&s->inside){
   int32_t hits[768],target[2];size_t n=widget_hits_pack(s->widget_drag_hits,s->widget_drag_count,hits);
   if(sangui_shm_host_designer_target(hits,n,z,s->pressed_widget,id,s->px,s->py,target,2)){gx=target[0]-ox;gy=target[1]+s->widget_scroll_y;}
 }
 if(z>=0)drag_visual_position(s,(uint64_t)id,bx,by,gx,gy,s->widget_dragged,&x,&y);
 int32_t state[]={z,x,y,w,height,bx,by,s->widget_selected==id,hover(s,bx+ox,by-s->widget_scroll_y,w,height),s->widget_dragged&&s->pressed_widget==id,z>=0?cfg_instance_kind(id):id,s->widget_dragged&&id!=s->pressed_widget,mx,z<0&&!cfg_can_add_widget(id)};
 sangui_shm_host_paint_designer(h,3,state,G_N_ELEMENTS(state));
}
void sangui_shm_designer_end(uint64_t h){
 struct host*s=host(h);int id=s->widget_selected,ox=settings_origin(s);
 int delta=s->widget_metrics[2]-436;bool remove=s->widget_dragged&&s->pressed_widget>=10000&&s->widget_zone>=0&&widget_visible(s,s->px,s->py)&&s->py+s->widget_scroll_y>=140+s->widget_metrics[0]+8;
 int32_t state[]={id,id>=10000&&module_pos(id)>=0,cfg_instance_kind(id),s->widget_dragged&&s->inside,s->pressed_widget,s->widget_zone,s->px-ox,s->py+s->widget_scroll_y-delta,cfg_instance_kind(s->pressed_widget),remove,id<10000&&!cfg_can_add_widget(id)};
 cairo_translate(s->cr,0,delta);sangui_shm_host_paint_designer(h,4,state,G_N_ELEMENTS(state));cairo_restore(s->cr);
 if(s->widget_metrics[3]>0){int track=MAX(12,s->height-156),thumb=MAX(24,track*track/(track+s->widget_metrics[3]));int y=110+(track-thumb)*s->widget_scroll_y/s->widget_metrics[3];ui_fill(s->cr,s->width-7,110,3,track,1,cfg_color(C_LINE));ui_fill(s->cr,s->width-7,y,3,thumb,1,cfg_color(C_MUTED));}
}
int32_t sangui_shm_setting_tab(uint64_t h){struct host*s=host(h);return settings_content_hidden(s)?-1:(settings_page(s)==SG_STYLE&&s->settings_advanced?112:settings_page(s));}
int32_t sangui_shm_setting_origin(uint64_t h){return settings_origin(host(h));}
int32_t sangui_shm_setting_delta(uint64_t h){struct host*s=host(h);return s->settings_tab==0?s->widget_metrics[2]-436-s->widget_scroll_y:wallpaper_preview_height(s)-224;}
int32_t sangui_shm_setting_widget(uint64_t h){int id=host(h)->widget_selected;return id>=10000?cfg_instance_kind(id):0;}
int32_t sangui_shm_setting_open(uint64_t h){return host(h)->setting_dropdown_visual;}
int32_t sangui_shm_setting_alpha(uint64_t h){return dropdown_motion_alpha(&host(h)->dropdown_motion);}
void sangui_shm_preview_dropdown_frame(uint64_t h,int32_t age){struct host*s=host(h);s->dropdown_preview=true;s->dropdown_preview_age=CLAMP(age,0,1000);dropdown_motion_reset(&s->dropdown_motion);setting_dropdown_step(s);}
int32_t sangui_shm_setting_count(int32_t code){return code>=396&&code<=397?google_settings_ui_options(code):setting_options(code);}
uint64_t sangui_shm_google_settings_demand(uint64_t h){return h?google_settings_ui_demand(host(h)->google_settings):0;}
int32_t sangui_shm_google_settings_catalog_commit(uint64_t h,uint64_t generation,int32_t provider,const uint8_t*data,uint64_t n){if(!h||n>513000)return -1;struct host*s=host(h);int rc=google_settings_ui_catalog_commit(s->google_settings,generation,provider,data,(size_t)n);s->pending|=REDRAW;return rc;}
void sangui_shm_google_settings_catalog_finish(uint64_t h,uint64_t generation,int32_t status){if(!h)return;struct host*s=host(h);google_settings_ui_catalog_finish(s->google_settings,generation,status);s->pending|=REDRAW;}
void sangui_shm_setting_begin(uint64_t h){host(h)->setting_hit_count=0;}
static void setting_chevron(struct host*s,int x,int y){
 if(semantic_live_draw(s->cr,"chevron-down",x-6,y-6,12,cfg_color(C_MUTED)))return;
 color(s->cr,cfg_color(C_MUTED));cairo_set_line_width(s->cr,1.6);cairo_set_line_cap(s->cr,CAIRO_LINE_CAP_ROUND);cairo_move_to(s->cr,x-4,y-2);cairo_line_to(s->cr,x,y+2);cairo_line_to(s->cr,x+4,y-2);cairo_stroke(s->cr);
}
static void settings_browse_icon(struct host*s,int x,int y,int w,int h,int id){
 bool hot=hover(s,x,y,w,h),pressed=hot&&s->settings_press_active&&s->settings_pressed==id;
 ui_fill(s->cr,x,y,w,h,7,pressed?cfg_color(C_SELECTED):hot?cfg_color(C_HOVER):cfg_color(C_PANEL));
 int cx=x+w/2,cy=y+h/2;uint32_t fg=cfg_color(C_TEXT);if(semantic_live_draw(s->cr,"folder",cx-9,cy-9,18,fg))return;color(s->cr,fg);cairo_set_line_width(s->cr,1.5);cairo_set_line_join(s->cr,CAIRO_LINE_JOIN_ROUND);cairo_set_line_cap(s->cr,CAIRO_LINE_CAP_ROUND);
 cairo_move_to(s->cr,cx-7,cy-5);cairo_line_to(s->cr,cx-2,cy-5);cairo_line_to(s->cr,cx,cy-2);cairo_line_to(s->cr,cx+8,cy-2);cairo_line_to(s->cr,cx+8,cy+6);cairo_line_to(s->cr,cx-7,cy+6);cairo_close_path(s->cr);cairo_stroke(s->cr);
}
int32_t sangui_shm_setting_register(uint64_t h,int32_t code,int32_t kind,int32_t row,int32_t x,int32_t y,int32_t w,int32_t height){
 struct host*s=host(h);if(w<=0||height<=0||s->setting_hit_count>=24||settings_content_hidden(s)||(setting_advanced_row(s,row)&&!s->settings_advanced))return -1;
 bool browse=code!=392&&settings_picker_kind(code)!=0&&setting_enabled_at(s,code)&&w>=100&&s->setting_hit_count+1<24;
 int browse_x=x+w-34;if(browse)w-=40;
 s->setting_hits[s->setting_hit_count++]=(struct setting_hit){code,kind,row,x,y,w,height};
 if(browse)s->setting_hits[s->setting_hit_count++]=(struct setting_hit){code,SETTING_BROWSE,row,browse_x,y,34,height};
 return w;
}
void sangui_shm_setting_browse(uint64_t h,int32_t code,int32_t x,int32_t y,int32_t height){settings_browse_icon(host(h),x,y,34,height,22500+code);}
int32_t sangui_shm_setting_state(uint64_t h,int32_t code,int32_t row,int32_t x,int32_t y,int32_t w,int32_t height, int32_t*out,uint64_t n){
 struct host*s=host(h);if(n<2)return 0;bool enabled=setting_enabled_at(s,code),hot=hover(s,x,y,w,height);
 out[0]=host_setting_value(s,code);out[1]=(enabled?1:0)|(hot?2:0)|(hot&&s->settings_press_active&&s->settings_pressed==22000+code?4:0)|(s->setting_dropdown==code?8:0)|(s->setting_edit==code?16:0)|(s->selected==row?32:0);return 1;
}
int32_t sangui_shm_setting_string(int32_t code,int32_t value,int32_t kind,uint8_t*out,uint64_t cap){
 char*t=kind==0?(code>=396&&code<=397?g_strdup(google_settings_ui_label(code,value)):code==SET_VIDEO_OUTPUT&&!cfg_video_output_count()?g_strdup("No named output"):setting_option_label(code,value)):kind==1?g_strdup(setting_unit(code)):code==SET_PROFILE_NAME?cfg_profile_name():code==SET_PROFILE_AVATAR?cfg_profile_avatar_source():code==SET_VIDEO_FILE||code==SET_VIDEO_POSTER?cfg_video_path(cfg_video_selected(),code==SET_VIDEO_POSTER):code==SET_THEME_BORDER?cfg_theme_border_text():code==SET_RUNNER_FILE_ROOT?cfg_runner_file_root():code==SET_CLOCK_LOCALE||code==SET_CLOCK_CUSTOM?cfg_clock_text(value,code==SET_CLOCK_CUSTOM):code==SET_WEATHER_CITY?cfg_weather_city():cfg_screenshot_directory();
 size_t n=t?strlen(t):0;if(n>cap||!g_utf8_validate(t?t:"",n,NULL))n=0;if(n)memcpy(out,t,n);g_free(t);return (int32_t)n;
}
void sangui_shm_paint_fit(uint64_t h,const uint8_t*t,uint64_t n,int32_t x,int32_t y,int32_t w,int32_t height,int32_t size,int32_t bold,uint32_t fg){
 if(n>4096||memchr(t,0,n))return;char*text=g_strndup((const char*)t,n);ui_text_fit(host(h)->cr,text,x,y,w,height,size,bold,fg);g_free(text);
}
void sangui_shm_setting_entry(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t height,int32_t mono,const uint8_t*t,uint64_t n){
 if(n>128||memchr(t,0,n))return;char text[129];memcpy(text,t,n);text[n]=0;draw_input(host(h),1,0,x,y,w,height,13,mono!=0,text,true);
}
void sangui_shm_setting_mark(uint64_t h,int32_t kind,int32_t x,int32_t y,int32_t w,int32_t height,uint32_t fg){
 struct host*s=host(h);if(kind==0){setting_chevron(s,x,y);return;}color(s->cr,fg);
 if(kind==1){int bw=MIN(30,w/4);cairo_set_line_width(s->cr,1.5);cairo_move_to(s->cr,x+bw/2-4,y+height/2);cairo_line_to(s->cr,x+bw/2+4,y+height/2);cairo_move_to(s->cr,x+w-bw/2-4,y+height/2);cairo_line_to(s->cr,x+w-bw/2+4,y+height/2);cairo_move_to(s->cr,x+w-bw/2,y+height/2-4);cairo_line_to(s->cr,x+w-bw/2,y+height/2+4);cairo_stroke(s->cr);}
 else if(kind==2&&!semantic_live_draw(s->cr,"check",x+w-26,y+5,18,fg)){color(s->cr,fg);cairo_set_line_width(s->cr,1.8);cairo_move_to(s->cr,x+w-22,y+14);cairo_line_to(s->cr,x+w-17,y+19);cairo_line_to(s->cr,x+w-10,y+10);cairo_stroke(s->cr);}
}
int32_t sangui_shm_setting_popup_register(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t height,int32_t*out,uint64_t n){
 struct host*s=host(h);int code=s->setting_dropdown_visual,count=setting_popup_count_for(s,code);if(!code||n<5)return 0;
 s->setting_popup_x=x;s->setting_popup_y=y;s->setting_popup_w=w;s->setting_popup_h=height;s->setting_dropdown_painted=s->setting_dropdown;setting_scroll_tick(s,code);s->setting_dropdown_scroll_painted=(int)lround(s->setting_dropdown_scroll);
 out[0]=code;out[1]=count;out[2]=s->setting_dropdown_scroll_painted;out[3]=s->setting_dropdown_selected;out[4]=host_setting_value(s,code);if(n>5)out[5]=s->setting_dropdown!=0;return 1;
}
int32_t sangui_shm_setting_popup_option(uint64_t h,int32_t index){struct host*s=host(h);return setting_popup_option_for(s,s->setting_dropdown_visual,index);}
int32_t sangui_shm_setting_option_enabled(int32_t code,int32_t option){return setting_popup_option_enabled(code,option);}
int32_t sangui_shm_setting_popup_query(uint64_t h,uint8_t*out,uint64_t cap){struct host*s=host(h);size_t n=strlen(s->icon_theme_query);if(n>cap)return 0;memcpy(out,s->icon_theme_query,n);return n;}
void sangui_shm_paint_unclip(uint64_t h){cairo_t*cr=host(h)->cr;cairo_save(cr);cairo_reset_clip(cr);}
static void settings_navigate(struct host*s,int page,int row){
 s->device_pressed=s->cc_pressed=s->cc_click_valid=s->cc_frames=false;s->cc_render_token=0;s->cc_scroll=s->cc_clip_top=s->cc_clip_bottom=0;s->cc_scroll_pixels=s->cc_scroll_horizontal=0;
 s->update_scroll=s->update_scroll_from=s->update_scroll_target=s->update_axis_delta=0;s->update_scroll_active=false;
 if(settings_group_for_page(page)<0)return;games_invalidate(s);google_present_invalidate(s);settings_scroll_cancel_press(s);s->settings_pressed_page=-1;s->games_pressed_generation=s->games_key_generation=0;s->pending&=~CLICK;s->settings_present_valid=s->google_presented_valid=false;if(page==SG_APP_ICONS)cfg_icon_themes_refresh();if(page!=SG_PANEL)memset(s->drag_visuals,0,sizeof s->drag_visuals);semantic_settings_reset(&s->settings_icons);settings_picker_cancel(s);s->settings_place_revision++;
 if(page!=SG_PLUGINS&&s->plugin_settings){plugin_settings_free(s->plugin_settings);s->plugin_settings=NULL;}
 s->settings_tab=page==SG_VIDEO?SG_WALLPAPER:page;s->video_settings=page==SG_VIDEO;
 s->settings_group_menu=s->settings_search_focus=false;s->query[0]=0;s->cursor[0]=s->anchor[0]=0;s->settings_search_index=s->settings_search_scroll=0;
 s->settings_scroll=0;s->widget_scroll_y=0;widget_scroll_freeze(s);s->selected=MAX(0,row);s->settings_place_form=false;s->settings_place_scroll=0;s->settings_place_px=s->settings_place_from=s->settings_place_target=s->settings_place_axis=0;s->settings_place_active=false;s->settings_place_painted=0;s->workspace_scroll=0;workspace_scroll_freeze(s);workspace_invalidate(s);g_clear_pointer(&s->workspace_painted,g_free);
 s->settings_advanced=(page==SG_STYLE&&row>=1&&row<=21)||(page==SG_PANEL_BEHAVIOR&&row>=2)||(page==SG_LOCK&&row>=4&&row<=7)||(page==SG_WALLPAPER&&(row==3||row==4||row==6))||(page==SG_VIDEO&&row>=3&&row<=5);if(page==SG_LOCK&&row<0)s->selected=8;if(page==SG_PLUGINS&&row<0&&cfg_plugin_count()>0)s->selected=1;
 setting_cancel_dropdown(s);s->setting_edit=0;app_pref_view_reset(&s->prefs,page==SG_DEFAULT_APPS);prefs_reset_scroll(s);s->setting_hit_count=0;s->widget_hits_count=0;s->notice[0]=0;
 paste_cancel(s);s->input_slider_drag=false;if(page==SG_INPUT)embedded_input_refresh(s,0,s->embedded_input[1]);else{embedded_input_leave(s);embedded_input_cancel_load(s);s->embedded_input[3]=0;embedded_input_scroll_reset(s);s->input_painted_valid=false;}embedded_display_guard_close(s);if(page==SG_PHYSICAL_DISPLAYS)embedded_display_refresh(s,0);else s->embedded_display[3]=0;sangui_shm_embedded_display_drag_end(0,s->embedded_display,G_N_ELEMENTS(s->embedded_display));embedded_display_scroll_reset(s);transition(s);s->pending|=REDRAW;
}
int32_t sangui_shm_device_page(uint64_t h){struct host*s=host(h);return device_settings_active(s)?s->settings_tab:0;}
void sangui_shm_preview_device_page(uint64_t h,int32_t page){struct host*s=host(h);if(s&&!s->display&&page>=SG_NETWORK&&page<=SG_POWER)settings_navigate(s,page,0);}
void sangui_shm_cc_open_settings(uint64_t h,int32_t page){struct host*s=host(h);if(s&&s->mode==3)settings_navigate(s,page==1?SG_NIGHT:SG_NETWORK,0);}
int32_t sangui_shm_runner_setting_selected(uint64_t h){struct host*s=host(h);if(!s||s->mode!=2)return -1;int i=runner_extra_index(s,s->selected);return i>=0&&s->runner_extras[i].kind==6?s->runner_extras[i].setting:-1;}
int32_t sangui_shm_settings_open_record(uint64_t h,int32_t id){struct host*s=host(h);int page=settings_search_page(id);if(!s||s->mode!=3||page<0)return 0;settings_navigate(s,page,settings_search_row(id));return 1;}
int32_t sangui_shm_runner_result_fixture(uint64_t h,int32_t index,uint8_t*out,uint64_t capacity){
 struct host*s=host(h);if(!s||s->display||s->mode!=2||index<0||!out||!capacity)return -1;char line[512];
 if(s->provider_id[0]){if(index)return -1;snprintf(line,sizeof line,"provider:%s",s->provider_id);}
 else{if(index>=runner_app_total(s))return -1;int extra=runner_extra_index(s,index);if(extra>=0){int kind=s->runner_extras[extra].kind,id=s->runner_extras[extra].setting;if(kind==6)snprintf(line,sizeof line,"settings:%s",sg_items[id].label);else snprintf(line,sizeof line,"%s:%s",local_provider_id(kind),s->runner_extras[extra].value);}else{int app=runner_app_index(s,index);if(app<0||app>=s->result_count)return -1;snprintf(line,sizeof line,"app:%s",g_app_info_get_id(s->results[app]));}}
 size_t n=strlen(line);if(n>capacity)return -1;memcpy(out,line,n);return (int)n;
}
int32_t sangui_shm_runner_scroll_fixture(uint64_t h,int32_t phase){struct host*s=host(h);if(s->display||s->mode!=2||runner_rows(s)<9)return 0;
 if(phase==0){if(s->runner_hit_count!=7)return 0;int y=s->runner_hits[0].y+s->runner_hits[0].h/2;pointer_enter(s,NULL,0,s->surface,wl_fixed_from_int(120),wl_fixed_from_int(y));pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_PRESSED);pointer_axis(s,NULL,0,WL_POINTER_AXIS_VERTICAL_SCROLL,wl_fixed_from_int(runner_bottom(s)?-9:9));pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_RELEASED);return s->runner_scroll==27&&s->runner_click_gen==0;}
 if(phase==1)return s->runner_scroll_painted==27&&s->runner_hit_count==8&&s->runner_hits[0].h==15&&s->runner_hits[7].h==27;
 if(phase==2){for(int i=0;i<8;i++){s->keycode=runner_bottom(s)?2:3;runner_event(s,KEY);}return s->selected>=9&&s->runner_scroll_target>27;}
 if(phase==3){
   if(s->runner_hit_count!=7||s->runner_presented_selected!=0||s->runner_scroll_painted!=0)return 0;
   runner_scroll_set(s,126,true);s->runner_scroll=18;s->runner_scroll_from=0;s->runner_scroll_active=true;s->selected=3;
   s->keycode=runner_bottom(s)?2:3;runner_event(s,KEY);
   if(s->selected!=1||s->runner_scroll_active||s->runner_scroll_target!=0||s->runner_scroll!=0)return 0;
   runner_event(s,KEY);if(s->selected!=2)return 0;s->keycode=1;return runner_event(s,KEY)==0;
 }
 if(phase==4){
   if(s->selected!=2||!runner_painted_identity(s,2,true))return 0;
   int app=runner_app_index(s,s->selected),other=runner_app_index(s,3);if(app<0||other<0||app>=s->result_count||other>=s->result_count)return 0;
   GAppInfo*old=s->results[app];s->results[app]=s->results[other];s->keycode=1;int stale=runner_event(s,KEY);s->results[app]=old;if(stale)return 0;
   return runner_event(s,KEY)==1;
 }
 if(phase==5){
   if(s->selected!=2||s->runner_presented_selected!=2)return 0;
   uint64_t generation=s->runner_generation;s->keycode=runner_bottom(s)?2:3;runner_event(s,KEY);
   if(s->selected!=3||s->runner_generation!=generation||!runner_painted_identity(s,3,true))return 0;
   s->keycode=1;return runner_event(s,KEY)==0;
 }
 if(phase==6){s->keycode=1;return s->runner_presented_selected==3&&runner_event(s,KEY)==1;}
 return 0;
}
static int runner_fixture_activation(struct host*s,int action){
 if(action==2){g_strlcpy(s->query,"changed",sizeof s->query);s->keycode=1;return runner_event(s,KEY);}
 if(action==3){int i=runner_extra_index(s,s->selected);if(i<0||s->runner_extras[i].kind!=6)return 0;int old=s->runner_extras[i].setting;s->runner_extras[i].setting=(old+1)%G_N_ELEMENTS(sg_items);s->keycode=1;int result=runner_event(s,KEY);s->runner_extras[i].setting=old;return result;}
 if(action==1){for(int i=0;i<s->runner_hit_count;i++)if(s->runner_hits[i].index==s->selected){s->click_button=0x110;s->click_x=40;s->click_y=s->runner_hits[i].y+s->runner_hits[i].h/2;return runner_event(s,CLICK);}return 0;}
 s->keycode=1;return runner_event(s,KEY);
}
int32_t sangui_shm_runner_copy_fixture(uint64_t h,int32_t action){struct host*s=host(h);if(!s||s->display||s->mode!=2)return 0;int i=runner_extra_index(s,s->selected);if(i<0||s->runner_extras[i].kind==6)return 0;return runner_fixture_activation(s,action);}
int32_t sangui_shm_runner_setting_fixture(uint64_t h,uint64_t settings,int32_t action,uint8_t*out,uint64_t cap){
 struct host*s=host(h),*dst=host(settings);if(!s||!dst||s->display||dst->display)return -1;if(runner_fixture_activation(s,action)!=7)return -1;int id=sangui_shm_runner_setting_selected(h);if(!sangui_shm_settings_open_record(settings,id))return -1;int page=settings_search_page(id);if(dst->settings_tab!=(page==SG_VIDEO?SG_WALLPAPER:page)||dst->selected!=MAX(0,settings_search_row(id)))return -1;
 char line[256];snprintf(line,sizeof line,"%s\t%s\n",sg_pages[page].title,sg_items[id].label);size_t n=strlen(line);if(n>cap)return -1;memcpy(out,line,n);return (int)n;
}
void sangui_shm_settings_profile(uint64_t h){struct host*s=host(h);if(s)settings_navigate(s,SG_PROFILE,0);}
void sangui_shm_preview_settings_search(uint64_t h,const uint8_t*t,uint64_t n){struct host*s=host(h);if(n<sizeof s->query&&g_utf8_validate((const char*)t,n,NULL)){memcpy(s->query,t,n);s->query[n]=0;s->cursor[0]=s->anchor[0]=n;s->settings_search_focus=true;}}
static void sg_chevron(cairo_t*cr,int x,int y,bool down,uint32_t fg){
 if(semantic_live_draw(cr,down?"chevron-down":"chevron-up",x-6,y-6,12,fg))return;
 color(cr,fg);cairo_set_line_width(cr,1.65);cairo_set_line_cap(cr,CAIRO_LINE_CAP_ROUND);cairo_set_line_join(cr,CAIRO_LINE_JOIN_ROUND);
 cairo_move_to(cr,x-4,y+(down?-2:2));cairo_line_to(cr,x,y+(down?2:-2));cairo_line_to(cr,x+4,y+(down?-2:2));cairo_stroke(cr);
}
static void sg_group_icon(struct host*s,int group,int x,int y,uint32_t fg){
 cairo_t*cr=s->cr;const char*roles[]={"profile","settings","window","search","list","lock"};if(group>=0&&group<(int)G_N_ELEMENTS(roles)&&semantic_live_draw(cr,roles[group],x,y,18,fg))return;if(group==SG_DEVICES_GROUP&&semantic_live_draw(cr,"wifi",x,y,18,fg))return;color(cr,fg);cairo_save(cr);cairo_translate(cr,x,y);cairo_set_line_width(cr,1.6);cairo_set_line_join(cr,CAIRO_LINE_JOIN_ROUND);cairo_set_line_cap(cr,CAIRO_LINE_CAP_ROUND);
 if(group==SG_PROFILE_GROUP){cairo_arc(cr,9,5,3,0,6.283185307);cairo_stroke(cr);cairo_arc(cr,9,16,6,3.141592654,6.283185307);cairo_stroke(cr);}
 else if(group==SG_APPEARANCE_GROUP){ui_sliders(cr,0,0,fg);}
 else if(group==SG_PANEL_GROUP){cairo_rectangle(cr,1.5,2,15,12);cairo_stroke(cr);cairo_move_to(cr,2,5.5);cairo_line_to(cr,16,5.5);cairo_move_to(cr,9,14);cairo_line_to(cr,9,17);cairo_move_to(cr,5,17);cairo_line_to(cr,13,17);cairo_stroke(cr);}
 else if(group==SG_LAUNCHER_GROUP){ui_search(cr,0,0,fg);}
 else if(group==SG_DISPLAY_GROUP){cairo_rectangle(cr,1.5,2,15,11);cairo_stroke(cr);cairo_move_to(cr,9,13);cairo_line_to(cr,9,16);cairo_move_to(cr,5,16);cairo_line_to(cr,13,16);cairo_stroke(cr);}
 else if(group==SG_DEVICES_GROUP){cairo_rectangle(cr,2,2,14,10);cairo_stroke(cr);cairo_move_to(cr,9,12);cairo_line_to(cr,9,16);cairo_move_to(cr,5,16);cairo_line_to(cr,13,16);cairo_stroke(cr);}
 else if(group==SG_TOOLS_GROUP){cairo_move_to(cr,3,3);cairo_line_to(cr,15,3);cairo_line_to(cr,15,7);cairo_line_to(cr,3,7);cairo_close_path(cr);cairo_move_to(cr,3,11);cairo_line_to(cr,15,11);cairo_line_to(cr,15,15);cairo_line_to(cr,3,15);cairo_close_path(cr);cairo_stroke(cr);}
 else{cairo_rectangle(cr,3,8,12,9);cairo_stroke(cr);cairo_arc(cr,9,7,4,3.141592654,6.283185307);cairo_stroke(cr);cairo_move_to(cr,9,11);cairo_line_to(cr,9,14);cairo_stroke(cr);}
 cairo_restore(cr);
}
static void sg_row(struct host*s,const char*title,const char*sub,int y,int h,int row){
 bool enabled=!(s->settings_tab==SG_LOCK&&(((row==4||row==5)&&cfg_lock_setting(3))||(row==7&&!cfg_lock_setting(6))||(row==11&&(!cfg_lock_setting(10)||!cfg_lock_setting(0)))))&&!(settings_page(s)==SG_VIDEO&&!cfg_video_output_count());
 bool hot=enabled&&hover(s,20,y,560,h),down=hot&&s->settings_press_active&&(s->settings_pressed==23000+row||(s->settings_pressed>=22000&&s->settings_pressed<23000));
 uint32_t bg=down?cfg_color(C_SELECTED):hot?blend(cfg_color(C_CARD),cfg_color(C_HOVER),motion_progress(s)):cfg_color(C_CARD);
 ui_fill(s->cr,20,y,560,h,7,bg);
 if(enabled&&s->selected==row)ui_outline(s->cr,20,y,560,h,7,1.1,cfg_color(C_FOCUS));
 ui_text_fit(s->cr,title,34,y+(sub?1:0),264,sub?23:h,14,1,cfg_color(enabled?C_TEXT:C_MUTED));
 if(sub)ui_text_fit(s->cr,sub,34,y+24,266,h-24,11,0,cfg_color(C_MUTED));
}
static void sg_advanced(struct host*s,int y){
 uint32_t fg=cfg_color(C_TEXT);ui_fill(s->cr,20,y,560,32,7,hover(s,20,y,560,32)?cfg_color(C_HOVER):cfg_color(C_PANEL));
 ui_text(s->cr,settings_page(s)==SG_STYLE?(s->settings_advanced?"Back to style":"Animations"):"Advanced",34,y,32,13,1,fg);ui_text(s->cr,"Space",480,y,32,11,0,cfg_color(C_MUTED));sg_chevron(s->cr,559,y+16,!s->settings_advanced,fg);
}
void sangui_shm_host_page_row(uint64_t handle,const uint8_t*t,uint64_t tn,const uint8_t*sub,uint64_t sn,int32_t y,int32_t ht,int32_t row){
 char title[256],subtitle[512];if(!tn||tn>=sizeof title||sn>=sizeof subtitle||memchr(t,0,tn)||(sn&&memchr(sub,0,sn)))return;
 memcpy(title,t,tn);title[tn]=0;if(sn)memcpy(subtitle,sub,sn);subtitle[sn]=0;
 sg_row(host(handle),title,sn?subtitle:NULL,y,ht,row);
}
void sangui_shm_host_page_advanced(uint64_t handle,int32_t y){sg_advanced(host(handle),y);}
int32_t sangui_shm_host_nav_meta(int32_t kind,int32_t i,uint8_t*out,uint64_t cap){
 char ctx[160];const char*t="";
 if(kind==0&&i>=0&&i<settings_group_count())t=sg_groups[i].name;
 else if(kind>=1&&kind<=3&&settings_group_for_page(i)>=0)t=kind==1?sg_pages[i].title:kind==2?sg_pages[i].description:sg_pages[i].short_title;
 else if((kind==4||kind==5)&&i>=0&&i<(int)G_N_ELEMENTS(sg_items)){
   const struct sg_item*e=&sg_items[i];if(kind==4)t=e->label;else{snprintf(ctx,sizeof ctx,"%s / %s",sg_groups[settings_group_for_page(e->page)].name,sg_pages[e->page].title);t=ctx;}
 }
 size_t n=strlen(t);if(n>cap)return 0;if(n)memcpy(out,t,n);return (int32_t)n;
}
void sangui_shm_host_nav_icon(uint64_t h,int32_t kind,int32_t i,int32_t x,int32_t y,uint32_t col){
 struct host*s=host(h);cairo_t*c=s->cr;
 if(kind==0)ui_sliders(c,x,y,col);else if(kind==1)sg_group_icon(s,i,x,y,col);else if(kind==2)ui_search(c,x,y,col);else if(kind==3)sg_chevron(c,x,y,i!=0,col);
 else if(kind==4&&!semantic_live_draw(c,"chevron-right",x,y,14,col)){color(c,col);cairo_set_line_width(c,1.5);cairo_move_to(c,x+5,y+3);cairo_line_to(c,x+9,y+7);cairo_line_to(c,x+5,y+11);cairo_stroke(c);}
}
void sangui_shm_host_nav_input(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t ht,int32_t focused){draw_input(host(h),0,0,x,y,w,ht,13,false,"Search settings…",focused!=0);}
static void draw_settings_nav(struct host*s){
 int page=settings_page(s),group=settings_group(s),n=settings_search_refresh(s),visible=settings_search_visible(s);
 if(settings_content_hidden(s)&&!s->settings_group_menu){s->settings_search_index=CLAMP(s->settings_search_index,0,MAX(0,n-1));s->settings_search_scroll=CLAMP(s->settings_search_scroll,0,MAX(0,n-visible));}
 int32_t selection[3]={-1,-1,0};int scheme=(s->display||s->settings_nav_preview)&&cfg_animation_enabled(MOTION_HOVER)?cfg_animation_scheme():3;
 uint64_t now=s->settings_nav_preview?s->settings_nav_preview_us:(uint64_t)g_get_monotonic_time();
 s->settings_nav_frames=sangui_shm_settings_nav_motion_frame(scheme,cfg_animation_effective_ms(MOTION_HOVER),now,s->width,group,page,settings_content_hidden(s),settings_searching(s),sg_groups[group].pages,settings_group_page_count(group),s->settings_nav_values,16,s->settings_nav_times,13,selection,3)!=0;
 const int32_t state[]={s->width,s->height,page,group,settings_searching(s),s->settings_group_menu,settings_content_hidden(s),s->settings_search_focus,s->query[0]!=0,s->settings_search_index,s->settings_search_scroll,s->settings_pressed,s->settings_press_active,settings_group_count(),selection[0],selection[1],selection[2]};
 sangui_shm_host_paint_nav((uintptr_t)s,state,G_N_ELEMENTS(state),sg_groups[group].pages,settings_group_page_count(group),s->settings_matches,n);
}
void sangui_shm_host_dynamic_icon(uint64_t h,int32_t kind,int32_t index,int32_t x,int32_t y,uint32_t fg){
 struct host*s=host(h);cairo_t*cr=s->cr;
 if(kind==0){if(!profile_avatar_paint(s,x,y,72))sg_group_icon(s,SG_PROFILE_GROUP,x+27,y+27,fg);return;}
 if(kind==1){if(index<0||index>=s->settings_place_count)return;const char*id=s->settings_place_ids[index];
   if(!place_icon_draw(s,id,x,y,22,fg)){color(cr,fg);cairo_set_line_width(cr,1.5);cairo_rectangle(cr,x+1,y+4,19,12);cairo_stroke(cr);cairo_rectangle(cr,x+1,y+1,8,3);cairo_fill(cr);}return;
 }
 if(kind==2){settings_browse_icon(s,x,y,34,32,index);return;}
 if(kind==3){color(cr,fg);cairo_set_line_width(cr,1.5);cairo_set_line_cap(cr,CAIRO_LINE_CAP_ROUND);
   if(index==3){if(semantic_live_draw(cr,"remove",x-8,y-8,16,fg))return;cairo_move_to(cr,x-4,y-4);cairo_line_to(cr,x+4,y+4);cairo_move_to(cr,x+4,y-4);cairo_line_to(cr,x-4,y+4);cairo_stroke(cr);}
   else sg_chevron(cr,x,y,index==2,fg);return;
 }
 if(kind==4&&!semantic_live_draw(cr,"add",x,y,18,fg)){color(cr,fg);cairo_set_line_width(cr,1.5);cairo_move_to(cr,x+3,y+9);cairo_line_to(cr,x+15,y+9);cairo_move_to(cr,x+9,y+3);cairo_line_to(cr,x+9,y+15);cairo_stroke(cr);}
 if(kind==6&&index>=0&&index<5){const char*names[]={"system-file-manager","web-browser","utilities-terminal","multimedia-player","accessories-text-editor"};GIcon*icon=g_themed_icon_new(names[index]);if(!icon_draw(cr,icon,x,y,48)){ui_outline(cr,x,y,48,48,8,1,fg);ui_text_fit(cr,"—",x+8,y,32,48,14,0,fg);}g_object_unref(icon);return;}
 if(kind==5&&!semantic_live_draw(cr,"check",x,y,22,fg)){color(cr,fg);cairo_set_line_width(cr,1.8);cairo_move_to(cr,x+2,y+9);cairo_line_to(cr,x+7,y+14);cairo_line_to(cr,x+17,y+4);cairo_stroke(cr);}
}
int32_t sangui_shm_host_dynamic_meta(uint64_t h,int32_t kind,int32_t i,uint8_t*out,uint64_t cap){
 struct host*s=host(h);char*owned=NULL;const char*t="";
 if(kind==0){owned=cfg_profile_name();t=owned?owned:"";}
 else if(kind==1&&i>=0&&i<3){const char*values[]={s->settings_place_label,s->settings_place_path,s->settings_place_icon};t=values[i];}
 else if((kind==2||kind==3)&&i>=0&&i<s->settings_place_count){const char*id=s->settings_place_ids[i];owned=kind==2?cfg_start_place_label(id):cfg_start_place_path(id);t=owned?owned:kind==2?id:"Directory unavailable";}
 else if(kind==4&&i>=0&&i<cfg_theme_count())t=cfg_theme_at(i);
 size_t n=strlen(t);if(n>cap)n=0;if(n)memcpy(out,t,n);g_free(owned);return (int32_t)n;
}
void sangui_shm_host_dynamic_entry(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t ht){draw_input(host(h),1,0,x,y,w,ht,13,false,"",true);}
int32_t sangui_shm_host_dynamic_wallpaper(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t ht){
 struct host*s=host(h);char*path=cfg_wallpaper_path();if(!path)return 0;
 cairo_save(s->cr);cairo_rectangle(s->cr,x,y,w,ht);cairo_clip(s->cr);wallpaper_draw(s->cr,path,x,y,w,ht,1);cairo_restore(s->cr);g_free(path);return 1;
}
uint32_t sangui_shm_host_dynamic_swatch(int32_t i,int32_t k){return cfg_theme_swatch(i,k);}
static bool settings_dynamic_page(struct host*s,int page){
 int32_t state[10]={s->selected,s->height};
 if(page==SG_PROFILE){}
 else if(page==SG_PLACES){state[2]=settings_places_available();state[3]=s->settings_place_form;state[4]=s->setting_edit;state[5]=s->settings_press_active?s->settings_pressed:-1;state[6]=s->hover_zone;
   if(state[2]&&!state[3]){settings_places_snapshot(s);state[7]=cfg_start_places_enabled();state[8]=s->settings_place_count;s->settings_place_painted=(int)lround(s->settings_place_px);state[9]=s->settings_place_painted;}
 }else if(page==SG_THEMES){state[2]=cfg_auto_palette();state[3]=s->settings_scroll;state[4]=cfg_theme_count();state[5]=-1;
   for(int i=0;i<state[4];i++)if(!strcmp(cfg_theme(),cfg_theme_at(i))){state[5]=i;break;}
 }else if(page==SG_WALLPAPER){state[2]=s->settings_advanced;state[3]=cfg_wallpaper_managed();state[4]=cfg_theme_export_enabled();state[5]=export_status;}
 else return false;
 sangui_shm_host_paint_dynamic((uintptr_t)s,page,state,G_N_ELEMENTS(state));return true;
}
static void settings_place_edit(struct host*s,const char*id){
 settings_picker_cancel(s);s->settings_place_revision++;settings_places_stop(s);s->settings_place_form_selection=s->selected;s->settings_place_form=true;s->selected=0;s->notice[0]=0;
 if(id){g_strlcpy(s->settings_place_id,id,sizeof s->settings_place_id);char*l=cfg_start_place_label(id),*p=cfg_start_place_path(id),*i=cfg_start_place_icon(id);
   g_strlcpy(s->settings_place_label,l?l:"",sizeof s->settings_place_label);g_strlcpy(s->settings_place_path,p?p:"",sizeof s->settings_place_path);g_strlcpy(s->settings_place_icon,i?i:"",sizeof s->settings_place_icon);g_free(l);g_free(p);g_free(i);
 }else{s->settings_place_id[0]=s->settings_place_label[0]=s->settings_place_path[0]=s->settings_place_icon[0]=0;}
}
static int settings_place_change(struct host*s,int target){
 if(!settings_places_available())return 0;
 if(target==24086||target==24087){settings_picker_begin(s,target==24086?76:77);return 1;}
 if(target>=24075&&target<=24077){s->setting_edit=target-24000;s->selected=s->setting_edit-75;s->input_shift=0;const char*t=s->setting_edit==75?s->settings_place_label:s->setting_edit==76?s->settings_place_path:s->settings_place_icon;
   g_strlcpy(s->edit_value,t,sizeof s->edit_value);s->cursor[1]=strlen(s->edit_value);s->anchor[1]=0;caret_reset(s);return 1;}
 if(target==24003){
   char id[49];if(*s->settings_place_id)g_strlcpy(id,s->settings_place_id,sizeof id);else{char*uuid=g_uuid_string_random();snprintf(id,sizeof id,"custom-%s",uuid);g_free(uuid);}
   int rc=cfg_start_place_set(id,s->settings_place_label,s->settings_place_path,s->settings_place_icon);
   if(rc){snprintf(s->notice,sizeof s->notice,"Enter a label and an existing absolute local directory. Check icon name/path.");return 1;}
   icons_clear();config_revision++;s->settings_place_form=false;s->notice[0]=0;settings_places_snapshot(s);for(int i=0;i<s->settings_place_count;i++)if(!strcmp(s->settings_place_ids[i],id)){s->selected=3+i;break;}settings_places_reveal(s);return 1;
 }
 if(target==24004){settings_picker_cancel(s);s->settings_place_revision++;s->settings_place_form=false;s->selected=s->settings_place_form_selection;settings_places_snapshot(s);return 1;}
 if(target==24000){if(cfg_start_places_set_enabled(!cfg_start_places_enabled())==0){config_revision++;return 1;}return 0;}
 if(target==24001){s->selected=1;settings_place_edit(s,NULL);return 1;}
 char**ids=cfg_start_places_ids();int n=ids?g_strv_length(ids):0,result=0;
 if(target==24002){
   const char*rest[12];int m=0;for(int i=0;i<n&&i<12;i++)rest[m++]=ids[i];
   const char*defaults[]={"home","downloads","documents"};for(int j=0;j<3&&m<12;j++){bool present=false;for(int i=0;i<m;i++)if(!strcmp(rest[i],defaults[j]))present=true;if(!present)rest[m++]=defaults[j];}
   result=cfg_start_places_set_ids(rest,m)==0;
 }else if(target>=24100&&target<24148){
   int i=(target-24100)/4,action=(target-24100)%4;
   if(i<n&&i<s->settings_place_count&&!strcmp(ids[i],s->settings_place_ids[i])){
     if(action==0&&settings_place_is_custom(ids[i])){s->selected=3+i;settings_place_edit(s,ids[i]);result=1;}
     else if(action==3){result=cfg_start_place_remove(ids[i])==0;if(result){s->selected=3+MIN(i,MAX(0,n-2));settings_places_snapshot(s);settings_places_tick(s);}}
     else if((action==1&&i>0)||(action==2&&i+1<n)){int j=i+(action==1?-1:1);char*tmp=ids[i];ids[i]=ids[j];ids[j]=tmp;result=cfg_start_places_set_ids((const char*const*)ids,n)==0;if(result){s->selected=3+j;settings_places_snapshot(s);settings_places_reveal(s);}}
   }
 }
 g_strfreev(ids);if(result)config_revision++;return result;
}
void sangui_shm_settings(uint64_t h){
 struct host*s=host(h);
 if(settings_picker_native(s)&&file_chooser_native_draw){
   const uint32_t colors[8]={cfg_color(C_PANEL),cfg_color(C_CARD),cfg_color(C_LINE),cfg_color(C_TEXT),cfg_color(C_MUTED),cfg_color(C_ACCENT),cfg_color(C_ON_ACCENT),cfg_color(C_HOVER)};
   int w=MIN(560,s->width-32),height=MIN(460,s->height-36);ui_fill(s->cr,0,0,s->width,s->height,0,cfg_color(C_BG));
   file_chooser_native_draw(s->settings_chooser,s->cr,(s->width-w)/2,(s->height-height)/2,w,height,colors);return;
 }
 int actual_width=s->width,original_x=s->px,origin=settings_origin(s);
 uint32_t fg=cfg_color(C_TEXT),accent=cfg_color(C_ACCENT),muted=cfg_color(C_MUTED);
 draw_settings_nav(s);
 cairo_save(s->cr);cairo_translate(s->cr,origin,0);s->width=600;s->px-=origin;
 s->settings_drawn=false;if(settings_content_hidden(s)){footer(s,"Enter to open · Esc clears search");goto settings_done;}s->settings_drawn=true;
 int page=settings_page(s);int32_t state[29]={s->selected,s->settings_advanced,s->height};
 if(page==SG_GAMING){s->games_draw_capable=games_capable(s)||(!s->display&&s->games_preview>0);s->games_draw_state=!s->display&&s->games_preview>0?s->games_preview-1:s->games_draw_capable?games_current():GAMES_UNMANAGED;state[27]=s->games_draw_state;state[28]=s->games_draw_capable;}
 if(page==SG_GOOGLE_CALENDAR){if(!s->google_settings)s->google_settings=google_settings_ui_new();google_settings_ui_state(s->google_settings,state+20); }
 if(page==SG_SERVICES||page==SG_LEGACY){state[3]=cfg_notifications_enabled();state[4]=notice_panel_status;}
 if(page==SG_LANGUAGE)state[5]=cfg_lang_mode();
 if(page==SG_TRAY){state[6]=tray_group_count(0);state[7]=tray_group_count(1);}
 if(page==SG_DISPLAYS){char*preferred=cfg_panel_primary();state[8]=*preferred&&cfg_panel_primary_index()==0;g_free(preferred);}
 if(page==SG_LOCK){state[9]=cfg_lock_setting(3);state[10]=cfg_lock_setting(6);}
 if(page==SG_WEATHER)state[14]=(cfg_weather_installed()?1:0)|(cfg_weather_flag(0)?2:0)|(cfg_weather_confirmed()?4:0)|(sangui_shm_weather_fetch_available()?8:0);
 if(page==SG_IDLE)state[14]=cfg_idle_setting(0)?(s->display?idle_manager_status():-3):0;
 if(page==SG_NIGHT){state[18]=panel_probe_host?night_gamma_status(panel_probe_host->night):-1;state[19]=cfg_night_value(0);}
 if(page==SG_CLOCK){
   int id=clock_settings_target(s);char*locale=cfg_clock_text(id,0),*custom=cfg_clock_text(id,1);
   state[14]=!strcmp(locale,"en")||!strcmp(locale,"ru")?0:clock_locale_week_start(locale);
   state[15]=*custom?0:-1;state[16]=id>0;state[17]=setting_value(SET_CLOCK_MODE,id);g_free(locale);g_free(custom);
 }

 if(page==SG_VIDEO){state[11]=cfg_video_phase(cfg_video_selected());state[12]=cfg_video_output_count();state[13]=cfg_wallpaper_managed();}
 if(page==SG_WORKSPACE_PROFILES){workspace_draw(s,h,actual_width);
 }else if(page==SG_INPUT){embedded_input_scroll_tick(s,millis());sangui_shm_embedded_input_paint(h,s->height,s->embedded_input,G_N_ELEMENTS(s->embedded_input));
 }else if(page==SG_PHYSICAL_DISPLAYS){embedded_display_scroll_tick(s,millis());sangui_shm_embedded_display_paint(h,s->height,s->embedded_display,G_N_ELEMENTS(s->embedded_display));
 }else if(prefs_page(s)){prefs_draw(s,h);
 }else if(sangui_shm_host_paint_settings(h,page,state,G_N_ELEMENTS(state))){
   /* Blood owns fixed Settings page composition. */
 }else if(s->settings_tab==0){
   /* The Blood layout emits the constructor after the shared window chrome. */
 }else if(settings_dynamic_page(s,page)){
 }else if(s->settings_tab==SG_UPDATES){update_scroll_tick(s);s->update_draw_revision=updates_revision();sangui_shm_host_paint_updates(h,(int32_t)((millis()/80)%12),(int32_t)s->update_scroll,s->height);
 }else if(s->settings_tab==SG_ICONS){
   const uint32_t roles[8]={cfg_color(C_PANEL),cfg_color(C_CARD),cfg_color(C_LINE),fg,muted,accent,cfg_color(C_ON_ACCENT),cfg_color(C_HOVER)};
   int scheme=(s->display||s->dropdown_preview)&&cfg_animation_enabled(MOTION_HOVER)?cfg_animation_scheme():3;
   uint64_t now=s->dropdown_preview?s->dropdown_preview_age*1000:(uint64_t)g_get_monotonic_time();
   semantic_settings_draw_motion(&s->settings_icons,s->cr,s->height,s->scale,s->px,s->py,roles,scheme,cfg_animation_effective_ms(MOTION_HOVER),s->dropdown_preview,now);
 }else if(s->settings_tab==SG_PLUGINS){
   if(!s->plugin_settings)s->plugin_settings=plugin_settings_new(!s->display);
   if(plugin_settings_scroll_tick(s->plugin_settings,s->height,millis(),plugin_scroll_duration(s)))settings_scroll_cancel_press(s);
   plugin_settings_pointer(s->plugin_settings,s->px,s->py,s->inside,s->settings_press_active?s->settings_pressed:-1,motion_progress(s));plugin_settings_draw(s->plugin_settings,s->cr,s->height);
 }
 const char*hint=page==SG_WORKSPACE_PROFILES?"Up/Down: Preview · Enter: Apply selected":prefs_page(s)?(prefs_picker(s)?"Type to filter · Enter: Select · Esc: Back":s->settings_tab==SG_AUTOSTART?"Ctrl+N: Add app · Up/Down: Select · Enter: Change":"Up/Down: Select · Enter: Choose app"):s->hover_zone>=22500&&s->hover_zone<22600?"Browse local files or folders · Ctrl+O":s->hover_zone==24086||s->hover_zone==24087?"Browse local files or folders · Ctrl+O":"Ctrl+F: Search  ·  Tab: Section  ·  Enter: Select";
 footer(s,s->notice[0]?s->notice:hint);
 settings_done:
 if((s->settings_tab==SG_PLACES&&s->settings_place_form&&s->setting_edit>=75&&s->setting_edit<=77)||(prefs_page(s)&&s->setting_edit==SET_PREF_SEARCH))s->input_x+=origin;
 s->width=actual_width;s->px=original_x;cairo_restore(s->cr);
 if(actual_width>=600){ui_fill(s->cr,actual_width-44,8,36,36,8,hover(s,actual_width-44,8,36,36)?cfg_color(C_HOVER):cfg_color(C_CARD));if(!semantic_live_draw(s->cr,"close",actual_width-37,15,22,fg)){color(s->cr,fg);cairo_set_line_width(s->cr,1.6);cairo_move_to(s->cr,actual_width-32,20);cairo_line_to(s->cr,actual_width-20,32);cairo_move_to(s->cr,actual_width-20,20);cairo_line_to(s->cr,actual_width-32,32);cairo_stroke(s->cr);}}
}
static void lock_setting_change(struct host*s,int i){
 if(i<0||i>8)return;
 if(i<8){cfg_lock_cycle(i);return;}
 if(cfg_lock_setting(8)){cfg_lock_set_action(0);return;}
 if(!sangui_lock_check()){cfg_lock_set_action(1);snprintf(s->notice,sizeof s->notice,"Prerequisite check passed; review PAM policy before use.");}
 else snprintf(s->notice,sizeof s->notice,"Run sangui lock --check after installing the optional locker and reviewing PAM.");
}
int32_t sangui_shm_lock_cli(int32_t check){return sangui_lock_cli(check!=0);}
void sangui_shm_preview_lock_settings(uint64_t h){host(h)->settings_tab=8;}
void sangui_shm_preview_settings_nav_time(uint64_t h,uint64_t us){struct host*s=host(h);s->settings_nav_preview=true;s->settings_nav_preview_us=us;}
void sangui_shm_preview_settings_tab(uint64_t h,int32_t tab,int32_t dropdown){struct host*s=host(h);s->settings_tab=settings_group_for_page(tab)>=0?tab:SG_PANEL;if(tab==SG_GAMING&&!s->display){s->games_preview=CLAMP(dropdown,0,3);return;}if(tab==SG_INPUT){int fixture=dropdown==2?2:dropdown==3?1:dropdown==5?3:dropdown==7?4:0;int category=dropdown==1?2:dropdown==4?1:0;embedded_input_refresh(s,fixture,category);if(!s->display&&dropdown>=10&&dropdown<=17){int32_t*a=s->embedded_input;a[8]=dropdown==10?2:dropdown==11?4:dropdown==12?9:dropdown==13?7:dropdown==14?3:dropdown==15?6:2;a[9]=dropdown==16?3:dropdown==17?10:0;a[10]=dropdown==16?1:dropdown==17?500:-25;a[11]=dropdown==16?0:dropdown==17?600:20;}if(!s->display&&dropdown==7){embedded_input_action(s,5);embedded_input_scroll_to(s,79.,0,true);}else if(!s->display&&dropdown==5)embedded_input_scroll_to(s,80.,0,true);return;}if(tab==SG_PHYSICAL_DISPLAYS){embedded_display_refresh(s,dropdown==2?2:dropdown==3?3:(dropdown==4||dropdown==5)?4:0);if(!s->display){int32_t*a=s->embedded_display;size_t n=G_N_ELEMENTS(s->embedded_display);if(dropdown==1)sangui_shm_embedded_display_action(101,s->height,a,n);else if(dropdown==5){sangui_shm_embedded_display_action(3,s->height,a,n);embedded_display_scroll_reset(s);embedded_display_scroll_to(s,79.,0,true);}else if(dropdown==6){sangui_shm_embedded_display_action(3,s->height,a,n);sangui_shm_embedded_display_action(1001,s->height,a,n);}else if(dropdown==7){a[19]=ED_CONFIRM;a[20]=12;a[21]=1;a[6]=10;}else if(dropdown==8){a[19]=ED_REJECTED;a[6]=10;}}return;}if(prefs_page(s)){app_pref_view_reset(&s->prefs,tab==SG_DEFAULT_APPS);prefs_reset_scroll(s);s->setting_edit=0;if(!s->display&&((tab==SG_AUTOSTART&&dropdown==1)||(tab==SG_DEFAULT_APPS&&dropdown>=100&&dropdown<109))){app_pref_view_prepare(&s->prefs,"");prefs_activate(s,dropdown);}return;}if(tab==SG_UPDATES&&!s->display)updates_fixture(dropdown);if(tab==SG_ICONS){semantic_settings_reset(&s->settings_icons);if(dropdown>=9000&&dropdown<9000+semantic_icons_count()){int role=dropdown-9000;s->settings_icons.row=role+2;s->settings_icons.scroll=MAX(0,role-2);s->settings_icons.drop_open=true;s->settings_icons.drop_role=role;}}if(tab==SG_VIDEO){s->settings_tab=SG_WALLPAPER;s->video_settings=true;}if(tab==SG_DISPLAYS&&!s->display){const char*names[]={"eDP-1","DP-2"};cfg_video_outputs(names,2);}if(dropdown==999){s->settings_advanced=true;return;}if(dropdown>0&&setting_options(dropdown))setting_open_dropdown(s,dropdown);}
int32_t sangui_shm_weather_picker_take(uint64_t h){struct host*s=host(h);if(!s)return 0;int selected=s->weather_picker_requested;s->weather_picker_requested=false;return selected;}
static int setting_apply(struct host*s,int code,int value,int persist){
 if(code>=390&&code<=398){if(!s->display||!google_settings_ui_enabled(s->google_settings,code)||!s->google_presented_valid||s->google_presented_revision!=google_settings_ui_revision(s->google_settings))return 0;if(code==392)return settings_picker_begin(s,code);int good=google_settings_ui_action_current(s->google_settings,code,value,s->google_presented_revision)==0;s->google_presented_valid=false;if(!good)snprintf(s->notice,sizeof s->notice,"Google setting could not be applied.");else s->notice[0]=0;s->pending|=REDRAW;return good;}
 if(code==360){if(!s->display)return 0;char*args[]={"/proc/self/exe","wallpapers",NULL};if(!g_spawn_async(NULL,args,NULL,0,NULL,NULL,NULL,NULL))snprintf(s->notice,sizeof s->notice,"Could not open Wallpapers.");return 1;}
 if(code==SET_DISPLAY_INSPECT||code==SET_INPUT_INSPECT)return 0;
 if(code==SET_WEATHER_CITY){if(value!=1||!setting_enabled(code))return 0;s->weather_picker_requested=true;return 1;}
 if(code==SET_LOCK_ACTION){if(cfg_lock_setting(8)!=!!value)lock_setting_change(s,8);return 1;}
 if(code==SET_CLIPBOARD_ENABLED){
   int result=cfg_set_clipboard_enabled(value);
   snprintf(s->notice,sizeof s->notice,"%s",result?(value?"Clipboard not enabled: settings could not be saved.":"History stopped for this session; disabling could not be saved."):(value?"Clipboard enabled. Unmarked secrets may be captured.":"Clipboard disabled and cleared."));
   return 1;
 }
 if(code==SET_CLOCK_TARGET){int id=cfg_clock_target_id(value);if(id<0)return 0;s->clock_target=id;s->clock_target_set=true;s->selected=0;s->pending|=REDRAW;return 0;}
 int good=setting_write(code,setting_widget(s,code),value,persist)==0;if(good&&(code==SET_LAUNCHER_GOOGLE||(code>=SET_RUNNER_CALC&&code<=SET_RUNNER_FILES)))config_revision++;
 if(good&&(code==SET_FONT_FAMILY||code==SET_FONT_SCALE)){typography_sync();config_revision++;}
 if(good&&code==SET_APP_ICON_THEME){icons_clear();taskbar_invalidate();config_revision++;}
 if(good&&code>=SET_NOTICE_BELL&&code<=SET_NOTICE_MARGIN_RIGHT)config_revision++;
 if(code==SET_VIDEO_MODE&&!good)snprintf(s->notice,sizeof s->notice,"Choose a readable local video file first.");
 else if(code>=SET_VIDEO_OUTPUT&&code<=SET_VIDEO_RETRY&&good)s->notice[0]=0;
 return good?1:0;
}
static void setting_edit_begin(struct host*s,int code){
 s->setting_edit=code;s->input_shift=0;
 if(code==SET_PROFILE_NAME||code==SET_PROFILE_AVATAR){char*p=code==SET_PROFILE_NAME?cfg_profile_name():cfg_profile_avatar_source();snprintf(s->edit_value,sizeof s->edit_value,"%s",p);g_free(p);}
 else if(code==SET_CAPTURE_DIRECTORY||code==SET_VIDEO_FILE||code==SET_VIDEO_POSTER){char*p=code==SET_CAPTURE_DIRECTORY?cfg_screenshot_directory():cfg_video_path(cfg_video_selected(),code==SET_VIDEO_POSTER);snprintf(s->edit_value,sizeof s->edit_value,"%s",p?p:"");g_free(p);}
 else if(code==SET_RUNNER_FILE_ROOT){char*p=cfg_runner_file_root();g_strlcpy(s->edit_value,p?p:"",sizeof s->edit_value);g_free(p);}
 else if(code==SET_THEME_BORDER){char*p=cfg_theme_border_text();g_strlcpy(s->edit_value,p,sizeof s->edit_value);g_free(p);}
 else if(code==SET_CLOCK_LOCALE||code==SET_CLOCK_CUSTOM){char*p=cfg_clock_text(clock_settings_target(s),code==SET_CLOCK_CUSTOM);g_strlcpy(s->edit_value,p,sizeof s->edit_value);g_free(p);}
 else if(code==SET_NIGHT_START||code==SET_NIGHT_END){int t=cfg_night_value(code-SET_NIGHT_MODE);if(t>=0)snprintf(s->edit_value,sizeof s->edit_value,"%02d:%02d",t/60,t%60);else s->edit_value[0]=0;}
 else snprintf(s->edit_value,sizeof s->edit_value,"%d",setting_value(code,setting_widget(s,code)));
 s->cursor[1]=strlen(s->edit_value);s->anchor[1]=0;caret_reset(s);
}
static int setting_edit_commit(struct host*s){
 int code=s->setting_edit;if(!code)return 0;int result=0;
 if(code>=75&&code<=77&&s->settings_place_form){
   char*buf=code==75?s->settings_place_label:code==76?s->settings_place_path:s->settings_place_icon;
   size_t cap=code==75?sizeof s->settings_place_label:code==76?sizeof s->settings_place_path:sizeof s->settings_place_icon;
   if(strlen(s->edit_value)<cap){g_strlcpy(buf,s->edit_value,cap);result=1;}
 }
 else if(code==SET_PROFILE_NAME)result=cfg_set_profile_name(s->edit_value)==0;
 else if(code==SET_PROFILE_AVATAR)result=profile_avatar_begin(s,s->edit_value)==0;
 else if(code==SET_THEME_BORDER)result=cfg_set_theme_border(s->edit_value)==0;
 else if(code==SET_CLOCK_LOCALE||code==SET_CLOCK_CUSTOM){result=cfg_set_clock_text(clock_settings_target(s),code==SET_CLOCK_CUSTOM,s->edit_value)==0;if(result&&code==SET_CLOCK_LOCALE)clock_locale_clear();}
 else if(code==SET_CAPTURE_DIRECTORY)result=cfg_set_screenshot_directory(s->edit_value)==0?1:0;
 else if(code==SET_RUNNER_FILE_ROOT){result=cfg_set_runner_file_root(s->edit_value)==0;if(result)config_revision++;}
 else if(code==SET_VIDEO_FILE||code==SET_VIDEO_POSTER)result=cfg_video_set_path(cfg_video_selected(),code==SET_VIDEO_POSTER,s->edit_value)==0?1:0;
 else if(code==SET_NIGHT_START||code==SET_NIGHT_END){int t=cfg_night_parse_time(s->edit_value);if(t>=0)result=setting_apply(s,code,t,1);}
 else {char*end=NULL;errno=0;long v=strtol(s->edit_value,&end,10);if(end!=s->edit_value&&!*end&&!errno&&v>=-1000000&&v<=1000000)result=setting_apply(s,code,(int)v,1);}
 if(result){if(code==SET_PROFILE_AVATAR)profile_avatar_clear();s->setting_edit=0;s->setting_visual=true;if(code==SET_PROFILE_AVATAR&&s->avatar_job)snprintf(s->notice,sizeof s->notice,"Importing avatar…");else s->notice[0]=0;}else if(code==SET_NIGHT_START||code==SET_NIGHT_END)snprintf(s->notice,sizeof s->notice,"Use local time HH:MM (00:00–23:59).");else if(code==SET_THEME_BORDER)snprintf(s->notice,sizeof s->notice,"Use #RRGGBB or leave blank for theme color.");else if(code==SET_CLOCK_LOCALE)snprintf(s->notice,sizeof s->notice,"Use en, ru, system or an installed locale name; blank inherits.");else if(code==SET_CLOCK_CUSTOM)snprintf(s->notice,sizeof s->notice,"Use date tokens (%%d %%m %%Y %%b %%B %%A), up to 64 bytes.");else if(code==SET_PROFILE_NAME||code==SET_PROFILE_AVATAR)snprintf(s->notice,sizeof s->notice,"%s",code==SET_PROFILE_NAME?"Use a display name up to 64 characters, without control characters.":"Choose local PNG/JPEG/GIF/MP4/WebM (≤8 MiB); animation needs FFmpeg.");else snprintf(s->notice,sizeof s->notice,"Enter a valid %s, or Esc to cancel.",code==SET_CAPTURE_DIRECTORY||code==SET_RUNNER_FILE_ROOT||code==SET_VIDEO_FILE||code==SET_VIDEO_POSTER?"absolute local path":"number");
 s->pending|=REDRAW;return result;
}
static int setting_activate(struct host*s,struct setting_hit*r,int x,bool key){
 if(!r||!setting_enabled_at(s,r->code))return 0;
 if(r->code==SET_GAMES_ENABLE||r->code==SET_GAMES_DISABLE){
   uint64_t intent=key?s->games_key_generation:s->games_pressed_generation;s->games_key_generation=s->games_pressed_generation=0;
   if(!intent||intent!=s->games_generation||!settings_present_matches(s,SG_GAMING)||s->settings_nav_frames||!s->games_present_capable||!games_capable(s)||s->games_present_state!=s->games_draw_state||(key?s->games_present_selected!=r->row:(s->settings_pressed_page!=SG_GAMING||s->settings_pressed!=22000+r->code||s->games_press_state!=s->games_present_state)))return 0;
   char*root=g_build_filename(g_get_user_config_dir(),"sangui",NULL);int rc=games_export_write(root,s->games_present_state,r->code==SET_GAMES_ENABLE);g_free(root);
   s->settings_present_valid=false;s->selected=r->row;s->pending|=REDRAW;
   snprintf(s->notice,sizeof s->notice,"%s",rc?"Export not confirmed; review generated file.":r->code==SET_GAMES_ENABLE?"Rule exported; review and include games.lua in Hyprland.":"Generated rule disabled; review and reload Hyprland if needed.");return 0;
 }
 if(r->code>=390&&r->code<=398){if(!google_page_presented(s,key)||s->setting_dropdown||(!key&&(s->google_pressed_revision!=s->google_presented_revision||s->settings_pressed_page!=SG_GOOGLE_CALENDAR||s->settings_pressed!=(r->kind==SETTING_BROWSE?22500:22000)+r->code)))return 0;}
 if(s->settings_tab!=0)s->selected=r->row;
 if(r->kind==SETTING_BROWSE){settings_picker_begin(s,r->code);return 1;}
 if(r->code>=SET_VIDEO_OUTPUT&&r->code<=SET_VIDEO_RETRY&&!cfg_video_output_count())return 0;
 if(r->kind==SETTING_SELECT){setting_open_dropdown(s,r->code);return 0;}
 if(r->kind==SETTING_ACTION)return setting_apply(s,r->code,1,1);
 if(r->kind==SETTING_TOGGLE)return setting_apply(s,r->code,!host_setting_value(s,r->code),1);
 if(r->kind==SETTING_TEXT){setting_edit_begin(s,r->code);return 0;}
 if(r->kind==SETTING_NUMBER){int bw=MIN(30,r->w/4);
   if(!key&&(x<r->x+bw||x>=r->x+r->w-bw))return setting_apply(s,r->code,setting_step(r->code,setting_value(r->code,s->widget_selected),x<r->x+bw?-1:1),1);
   setting_edit_begin(s,r->code);return 0;
 }
 return 0;
}
static int host_setting_action(struct host*s,int action,int arg){
 switch(action){
 case HOST_SETTINGS_ROW:return setting_activate(s,setting_by_row(s,arg),0,true);
 case HOST_SETTINGS_SELECT_ROW:s->selected=arg;return setting_activate(s,setting_by_row(s,arg),0,true);
 case HOST_SETTINGS_THEME:cfg_set_theme(arg);icons_clear();s->selected=arg+1;return 1;
 case HOST_SETTINGS_LANGUAGE:cfg_set_lang(arg);s->selected=arg;return 1;
 case HOST_SETTINGS_GALLERY:return setting_apply(s,360,1,1);
 case HOST_SETTINGS_VIDEO_SWITCH:s->video_settings=!s->video_settings;s->selected=0;s->notice[0]=0;return 1;
 case HOST_SETTINGS_TRAY:return 2;
 case HOST_SETTINGS_EXPORT_TOGGLE:cfg_toggle_theme_export();s->selected=arg;return 1;
 case HOST_SETTINGS_WALLPAPER_TOGGLE:cfg_toggle_wallpaper();s->selected=arg;return 1;
 case HOST_SETTINGS_EXPORT:export_requested=true;s->selected=arg;return 1;
 case HOST_SETTINGS_VIDEO_BACK:s->video_settings=false;s->selected=arg;return 1;
 case HOST_SETTINGS_VIDEO_OPEN:s->video_settings=true;s->selected=arg;return 1;
 case HOST_SETTINGS_SELECT_ONLY:s->selected=arg;return 0;
 default:return 0;
 }
}
int32_t sangui_shm_settings_event(uint64_t h,int32_t event){
 struct host*s=host(h);
 if(settings_picker_finish(s))return 1;
 if(plugin_settings_take_change(s->plugin_settings))return 1;
 if(settings_picker_native(s))return 0;
 if(s->settings_chooser){if((event&CLICK)&&settings_nav_hit(s,s->click_x,s->click_y)==20500){settings_picker_cancel(s);s->pending|=CLOSED;}return 0;}
 if(s->setting_visual){s->setting_visual=false;return 4;}
 if(s->setting_dropdown){
   int pick=-1,code=s->setting_dropdown,count=setting_popup_count(s);
   if(event&KEY){
     if(s->keycode==1)pick=s->setting_dropdown_selected;
     else if(s->keycode==2||s->keycode==3){int step=s->keycode==2?-1:1,next=s->setting_dropdown_selected+step;while(next>=0&&next<count&&!setting_popup_option_enabled(code,setting_popup_option(s,next)))next+=step;if(next<0||next>=count)return 0;s->setting_dropdown_selected=next;double target=sangui_shm_list_scroll_reveal(s->setting_dropdown_scroll_target,s->setting_dropdown_selected*28,(s->setting_dropdown_selected+1)*28,count*28,setting_popup_viewport(s,code));setting_scroll_set(s,target,true);return 0;}
   }
   if(event&CLICK){if(s->click_button==0x110)pick=setting_popup_pick(s,s->click_x,s->click_y);if(pick<0){if(setting_searchable(code)&&s->click_x>=s->setting_popup_x&&s->click_x<s->setting_popup_x+s->setting_popup_w&&s->click_y>=s->setting_popup_y&&s->click_y<s->setting_popup_y+s->setting_popup_h)return 0;setting_close_dropdown(s);}}
   if(pick>=0&&pick<count){int actual=setting_popup_option(s,pick);if(!setting_popup_option_enabled(code,actual))return 0;if(code>=390&&code<=398&&!google_dropdown_presented(s,pick,(event&KEY)!=0&&(event&CLICK)==0)){s->pending|=REDRAW;return 0;}setting_close_dropdown(s);return setting_apply(s,code,actual,1);}
   return 0;
 }
 if((event&CLICK)&&setting_popup_closing_hit(s,s->click_x,s->click_y))return 0;
 if(s->setting_edit&&s->setting_edit!=SET_PREF_SEARCH){
   if((event&KEY)&&(s->keycode==1||s->keycode==6)){int ok=setting_edit_commit(s);if(s->keycode==1||!ok)return ok;}
   else if(event&CLICK){
     struct setting_hit*b=setting_hit_at(s,s->click_x,s->click_y);int place=settings_place_hit(s,s->click_x,s->click_y);
     if((b&&b->kind==SETTING_BROWSE&&b->code==s->setting_edit)||(place==24086&&s->setting_edit==76)||(place==24087&&s->setting_edit==77)){s->setting_edit=0;paste_cancel(s);}
     else if(!setting_edit_commit(s))return 0;
   }
   else return 0;
 }
 if((event&CLICK)&&s->click_button==0x110){
   int target=settings_nav_hit(s,s->click_x,s->click_y);
   bool panel_drag=s->settings_tab==SG_PANEL&&(s->widget_dragged||s->pressed_widget||s->widget_zone>=0);if(panel_drag)target=-1;
   if(target==20500){s->pending|=CLOSED;return 0;}
   if(target==20300){games_invalidate(s);workspace_scroll_freeze(s);workspace_invalidate(s);semantic_settings_escape(&s->settings_icons);semantic_settings_cancel_motion(&s->settings_icons);setting_cancel_dropdown(s);google_present_invalidate(s);s->settings_search_focus=true;s->settings_group_menu=false;s->input_shift=0;caret_reset(s);return 1;}
   if(target==20000){games_invalidate(s);workspace_scroll_freeze(s);workspace_invalidate(s);semantic_settings_escape(&s->settings_icons);semantic_settings_cancel_motion(&s->settings_icons);setting_cancel_dropdown(s);google_present_invalidate(s);s->settings_search_focus=false;s->query[0]=0;s->settings_group_menu=!s->settings_group_menu;s->pending|=REDRAW;return 1;}
   if(target>=20100&&target<20100+settings_group_count()){settings_navigate(s,settings_group_first_page(target-20100),-1);return 1;}
   if(target>=20200&&settings_group_for_page(target-20200)>=0){settings_navigate(s,target-20200,-1);return 1;}
   if(target>=20400&&target<20500){int *hits=s->settings_matches,n=settings_search_refresh(s),i=target-20400;if(i<n){settings_navigate(s,settings_search_page(hits[i]),settings_search_row(hits[i]));return 1;}return 0;}
   if(target==20600){s->settings_advanced=!s->settings_advanced;s->selected=sangui_shm_host_advanced_selection(settings_page(s),s->settings_advanced,s->selected);s->pending|=REDRAW;return 1;}
   if(settings_content_hidden(s))return 0;
   if(s->settings_tab==SG_WORKSPACE_PROFILES){uint64_t generation=s->workspace_click_generation;s->workspace_click_generation=0;return generation&&generation==s->workspace_generation?workspace_choice(s,workspace_target_at(s,s->click_x,s->click_y)):0;}
   if(s->settings_tab==SG_INPUT)return embedded_input_action(s,embedded_input_target(s,s->click_x,s->click_y));
   if(s->settings_tab==SG_PHYSICAL_DISPLAYS)return embedded_display_action(s,embedded_display_target(s,s->click_x,s->click_y));
   if(prefs_page(s)){int id=prefs_hit(s,s->click_x,s->click_y);return settings_prefs_presented(s,false)&&s->settings_pressed_page==s->settings_tab&&s->prefs_pressed_revision==s->prefs.revision&&s->settings_pressed==27000+id?prefs_activate(s,id):0;}
   if(s->settings_tab==SG_UPDATES){int a=settings_update_target(s,s->click_x,s->click_y);if(a&&s->settings_pressed_page==SG_UPDATES&&s->settings_pressed==26000+a&&s->update_pressed_revision==updates_revision())settings_update_request(s,a);s->pending|=REDRAW;return 0;}
   if(s->settings_tab==SG_ICONS)return settings_icon_action(s,semantic_settings_click(&s->settings_icons,s->click_x-settings_origin(s),s->click_y));
   if(s->settings_tab==SG_PLUGINS){int id=plugin_settings_hit(s->plugin_settings,s->click_x-settings_origin(s),s->click_y,s->height);if(!settings_present_matches(s,SG_PLUGINS)||s->settings_pressed_page!=SG_PLUGINS||s->settings_pressed!=id||s->plugin_pressed_revision!=plugin_settings_revision(s->plugin_settings))return 0;int action=plugin_settings_click(s->plugin_settings,id);if(action==2)settings_picker_begin(s,300);return action!=0;}
   if(s->settings_tab==SG_PLACES){int id=settings_place_hit(s,s->click_x,s->click_y);return id>=0&&settings_places_presented(s,false)&&s->settings_pressed_page==SG_PLACES&&s->settings_pressed==id&&s->places_pressed_revision==config_revision?settings_place_change(s,id):0;}
   struct setting_hit*r=panel_drag?NULL:setting_hit_at(s,s->click_x,s->click_y);if(r)return setting_activate(s,r,s->click_x,false);
   if(s->settings_tab==SG_GAMING)return 0;
 }
 if(settings_searching(s)&&(event&KEY)){
   int *hits=s->settings_matches,n=settings_search_refresh(s),visible=settings_search_visible(s);
   if(s->keycode==1&&n>0){int i=CLAMP(s->settings_search_index,0,n-1);settings_navigate(s,settings_search_page(hits[i]),settings_search_row(hits[i]));return 1;}
   if(s->keycode==2||s->keycode==3){int32_t move[2];sangui_shm_host_selection_move(s->settings_search_index,s->settings_search_scroll,s->keycode==2?-1:1,n,visible,move,2);s->settings_search_index=move[0];s->settings_search_scroll=move[1];return 1;}
   return 0;
 }
 if((event&KEY)&&s->settings_tab==SG_INPUT&&!settings_content_hidden(s)&&s->keycode!=6)return embedded_input_result(s,sangui_shm_embedded_input_key(s->keycode,s->height,s->embedded_input,G_N_ELEMENTS(s->embedded_input)));
 if((event&KEY)&&workspace_page(s)&&s->keycode!=6){uint64_t generation=s->workspace_key_generation;s->workspace_key_generation=0;return generation&&generation==s->workspace_generation?workspace_key(s,s->keycode):0;}
 if((event&KEY)&&s->settings_tab==SG_PHYSICAL_DISPLAYS&&!settings_content_hidden(s)&&s->keycode!=6){int result=sangui_shm_embedded_display_key(s->keycode,s->height,s->embedded_display,G_N_ELEMENTS(s->embedded_display));return embedded_display_result(s,result);}
 if((event&KEY)&&prefs_page(s)&&!settings_content_hidden(s)){
   if(s->keycode==1){if(!settings_prefs_presented(s,true)){s->pending|=REDRAW;return 0;}int top=s->prefs.selected*46,bottom=top+40;if(top<s->prefs_scroll_painted||bottom>s->prefs_scroll_painted+MAX(0,s->height-218)){prefs_select(s,s->prefs.selected);return 0;}return prefs_activate(s,100+s->prefs.selected);}
   if(s->keycode==2||s->keycode==3){prefs_select(s,s->prefs.selected+(s->keycode==2?-1:1));s->pending|=REDRAW;return 0;}
 }
 if((event&KEY)&&s->settings_tab==SG_PLACES&&settings_places_available()&&s->keycode!=6&&s->keycode!=10){
   int32_t result[3];int handled=sangui_shm_host_places_key(s->settings_place_form,s->selected,s->settings_place_count,s->settings_place_scroll,settings_places_visible(s),s->keycode,result,3);
   s->selected=result[0];s->settings_place_scroll=result[1];if(result[2]>=0&&!settings_places_presented(s,true)){s->pending|=REDRAW;return 1;}if(!s->settings_place_form&&result[2]>=24100&&!settings_places_selected_visible(s)){settings_places_reveal(s);return 1;}if(!s->settings_place_form&&(s->keycode==2||s->keycode==3))settings_places_reveal(s);return result[2]>=0?settings_place_change(s,result[2]):handled;
 }
 if((event&KEY)&&s->settings_tab==SG_ICONS&&!settings_content_hidden(s)&&s->keycode!=6){
   if(s->keycode==10&&s->settings_icons.row>=2)return settings_icon_action(s,SEMANTIC_SETTINGS_IMPORT_BASE+s->settings_icons.row-2);
   return settings_icon_action(s,semantic_settings_key(&s->settings_icons,s->keycode));
 }
 if((event&KEY)&&s->settings_tab==SG_UPDATES&&!settings_content_hidden(s)&&s->keycode==1){int a=settings_update_target(s,settings_origin(s)+30,300);if(a)settings_update_request(s,a);s->pending|=REDRAW;return 0;}
 if((event&KEY)&&s->settings_tab==SG_PLUGINS&&s->keycode==10){settings_picker_begin(s,300);return 1;}
 if((event&KEY)&&s->keycode==10){
   if(s->settings_tab==SG_PLACES&&s->settings_place_form&&(s->selected==1||s->selected==2)){settings_picker_begin(s,75+s->selected);return 1;}
   struct setting_hit*r=setting_by_row(s,s->selected);if(r&&settings_picker_kind(r->code)){if(r->code==392&&!google_page_presented(s,true))return 0;settings_picker_begin(s,r->code);return 1;}return 0;
 }
 if(event&KEY){
   if(s->settings_tab!=0){struct setting_hit*r=setting_by_row(s,s->selected);
     if(r&&s->keycode==1)return setting_activate(s,r,r->x,true);
     if(r&&setting_enabled_at(s,r->code)&&(s->keycode==4||s->keycode==5)&&(r->kind==SETTING_SLIDER||r->kind==SETTING_NUMBER))return setting_apply(s,r->code,setting_step(r->code,setting_value(r->code,s->widget_selected),s->keycode==4?-1:1),1);
   }
   if(s->keycode==7&&(s->settings_tab==SG_STYLE||s->settings_tab==SG_PANEL_BEHAVIOR||s->settings_tab==SG_LOCK||s->settings_tab==SG_WALLPAPER)){s->settings_advanced=!s->settings_advanced;s->selected=sangui_shm_host_advanced_selection(settings_page(s),s->settings_advanced,s->selected);return 1;}
   if(s->keycode==6){int group=settings_group(s),page=settings_page(s),n=settings_group_page_count(group),i=0;while(i<n&&settings_group_page(group,i)!=page)i++;
      if(i+1<n)settings_navigate(s,settings_group_page(group,i+1),-1);else settings_navigate(s,settings_group_first_page((group+1)%settings_group_count()),-1);return 1;}
   if(s->settings_tab==0){
      int ids[160],n=0;for(int z=0;z<3;z++)for(int j=0;j<cfg_nmodules();j++)if(cfg_zone(cfg_instance(j))==z)ids[n++]=cfg_instance(j);
      int library=MIN(128,sangui_shm_designer_library_count());for(int j=0;j<library;j++)ids[n++]=sangui_shm_designer_library_id(j);
      if(!n)return 0;int i=0;while(i<n&&ids[i]!=s->widget_selected)i++;
      if(s->keycode==11){if(cfg_panel_undo()==0){if(s->widget_selected>=10000&&module_pos(s->widget_selected)<0)s->widget_selected=0;return 1;}return 0;}
      if(s->keycode==2||s->keycode==3){i=i>=n?0:CLAMP(i+(s->keycode==2?-1:1),0,n-1);s->widget_selected=ids[i];widget_reveal_id(s,s->widget_selected);return 1;}
      if(i>=n)i=0;int id=ids[i];s->widget_selected=id;
      if(s->keycode==9){if(id>=10000&&cfg_remove_widget(id)==0){s->widget_selected=0;return 1;}return 0;}
      if(s->keycode==1){if(id>=10000){widget_scroll_reveal(s,s->widget_metrics[2],148);}else {int added=cfg_add_instance(id,cfg_zone(id),0);if(added)s->widget_selected=added;}return 1;}
      if(s->keycode==4||s->keycode==5){if(id>=10000&&cfg_place_widget(id,(cfg_zone(id)+(s->keycode==4?2:1))%3,0)==0)widget_reveal_id(s,id);return 1;}
      return 0;
   }
   if(s->keycode==2||s->keycode==3){int32_t move[2];sangui_shm_host_settings_selection(settings_page(s),s->settings_advanced,s->selected,settings_total(s),settings_rows(s),s->settings_scroll,s->keycode==2?-1:1,move,2);s->selected=move[0];s->settings_scroll=move[1];transition(s);return 1;}
   if(s->settings_tab==SG_PLUGINS)return 0;
   if(s->keycode==1&&settings_page(s)==SG_STYLE&&s->selected==24){s->settings_advanced=!s->settings_advanced;s->pending|=REDRAW;return 1;}
   if(s->keycode==1){int32_t arg[1];int action=sangui_shm_host_settings_enter(settings_page(s),s->settings_advanced,s->selected,arg,1);int result=host_setting_action(s,action,arg[0]);return result==2?2:1;}

 }
 if(!(event&CLICK)||s->click_button!=0x110)return 0;
 int x=s->click_x,y=s->click_y,origin=settings_origin(s);
 if((s->toplevel||s->width>=780)&&x>=s->width-44&&y>=8&&y<44&&!s->pressed_widget&&!s->widget_dragged){s->pending|=CLOSED;return 0;}
 x-=origin;
 if(s->settings_tab==0){
   int32_t hits[768],arg[3]={0};size_t n=widget_hits_pack(s->widget_hits,s->widget_hits_count,hits);
   bool drag=s->widget_dragged||abs(s->press_x-s->click_x)>6||abs(s->press_y-y)>6;
   int action=sangui_shm_host_designer_drop_layout(hits,n,origin,s->pressed_widget,s->widget_zone,drag,s->click_x,y,s->widget_selected,s->widget_scroll_y,s->widget_metrics[0],s->widget_metrics[2],widget_visible(s,s->click_x,y)&&s->inside,arg,3);
   if(!drag){int32_t a[3]={0};int previous=sangui_shm_host_designer_drop_layout(hits,n,origin,0,-1,0,s->press_x,s->press_y,s->widget_selected,s->widget_scroll_y,s->widget_metrics[0],s->widget_metrics[2],widget_visible(s,s->press_x,s->press_y),a,3);if(previous!=action||memcmp(a,arg,sizeof a))action=0;}
   s->pressed_widget=0;s->widget_dragged=false;s->widget_zone=-1;
   int id=arg[0],z=arg[1],before=arg[2];
   if(action==1){int added=cfg_add_instance(id,z,before);if(added){s->widget_selected=added;return 1;}}
   else if(action==2){if(cfg_place_widget(id,z,before)==0){s->widget_selected=id;return 1;}}
   else if(action==3){cfg_swap_zones(id,z);return 1;}
   else if(action==4){s->widget_selected=id;widget_scroll_reveal(s,s->widget_metrics[2],148);return 1;}
   else if(action==5){if(cfg_panel_undo()==0){if(s->widget_selected>=10000&&module_pos(s->widget_selected)<0)s->widget_selected=0;return 1;}return 0;}
   else if(action==6){if(id>=10000){if(cfg_remove_widget(id)==0){s->widget_selected=0;return 1;}return 0;}else {int added=cfg_add_instance(id,cfg_zone(id),0);if(added)s->widget_selected=added;}return 1;}
   else if(action==7){int library_y=s->widget_metrics[1],scroll=s->widget_scroll_y;int added=cfg_add_instance(id,cfg_zone(id),0);if(added){s->widget_selected=added;widget_metrics_update(s);widget_scroll_set(s,scroll+s->widget_metrics[1]-library_y);return 1;}}
   return 0;
 }
 int32_t arg[1];int action=sangui_shm_host_settings_click(settings_page(s),s->height,s->settings_advanced,x,y,s->settings_scroll,cfg_theme_count(),arg,1);
 return host_setting_action(s,action,arg[0]);
}

static void designer_fixture_pointer(struct host*s,int x,int y){pointer_enter(s,NULL,0,s->surface,wl_fixed_from_int(x),wl_fixed_from_int(y));}
static int designer_fixture_click(struct host*s,int x,int y){designer_fixture_pointer(s,x,y);pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_PRESSED);pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_RELEASED);return(s->pending&CLICK)?sangui_shm_settings_event((uint64_t)(uintptr_t)s,CLICK):0;}
int32_t sangui_shm_designer_fixture(uint64_t h,int32_t action){
 struct host*s=host(h);if(!s||s->display||s->mode!=3||s->settings_tab!=SG_PANEL)return 0;int ox=settings_origin(s),before=cfg_nmodules();s->pending=0;
 if(action==0||action==1||action==6){designer_fixture_pointer(s,ox+200,170);int previous=s->widget_scroll_y;for(int i=0;i<(action==0?1:32);i++)pointer_axis(s,NULL,0,WL_POINTER_AXIS_VERTICAL_SCROLL,wl_fixed_from_int(action==1?-48:48));return action==0?s->widget_scroll_y>previous:action==1?s->widget_scroll_y==0:s->widget_scroll_y==s->widget_metrics[3];}
 if(action==11||action==12){
   int id=cfg_instance(0),start=before,scroll=s->widget_scroll_y;
   for(int i=0;i<s->widget_hits_count;i++){struct widget_hit*r=s->widget_hits+i;if(r->id!=id||!widget_visible(s,r->x+r->w/2,r->y+r->h/2))continue;
     designer_fixture_pointer(s,r->x+r->w/2,r->y+r->h/2);pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_PRESSED);
     pointer_motion(s,NULL,1,wl_fixed_from_int(ox+545),wl_fixed_from_int(120-scroll));
     if(!s->widget_dragged)return 0;
     if(action==11)widget_cancel_drag(s);else widget_scroll_set(s,scroll+100);
     pointer_button(s,NULL,0,2,0x110,WL_POINTER_BUTTON_STATE_RELEASED);
     if((s->pending&CLICK)||s->widget_cancel_release||s->widget_dragged||cfg_nmodules()!=start)return 0;
     widget_scroll_set(s,scroll);return 1;
   }return 0;
 }
 if(action==13){int n=0;for(int i=0;i<s->widget_hits_count;i++)if(s->widget_hits[i].z>=0)n++;return n==before;}
 if(action==14){int tasks=0,tray=0;for(int i=0;i<before;i++){int id=cfg_instance_kind(cfg_instance(i));tasks+=id==M_TASKS;tray+=id==M_TRAY;}return tasks<=1&&tray<=1&&cfg_can_add_widget(M_SPACER)==(before<32)&&cfg_can_add_widget(M_TASKS)==(before<32&&!tasks)&&cfg_can_add_widget(M_TRAY)==(before<32&&!tray);}
 if(action==10){if(!before)return 0;s->widget_selected=cfg_instance(0);widget_scroll_reveal(s,s->widget_metrics[2],148);return 1;}
 if(action>=7&&action<=9){if(action!=9&&s->widget_selected<10000)return 0;s->keycode=action==7?1:action==8?9:11;int ok=sangui_shm_settings_event(h,KEY);return ok==1&&cfg_nmodules()==before+(action==8?-1:action==9?1:0);}
 if(action==2){for(int i=0;i<s->widget_hits_count;i++){struct widget_hit*r=s->widget_hits+i;if(r->z<0&&r->id==M_SPACER&&widget_visible(s,r->x+r->w-14,r->y+14)){int ok=designer_fixture_click(s,r->x+r->w-14,r->y+14);return ok==1&&cfg_nmodules()==before+1;}}return 0;}
 if(action==4)return designer_fixture_click(s,ox+545,120-s->widget_scroll_y)==1&&cfg_nmodules()==before+1;
 if(action==3||action==5){int id=0;for(int i=0;i<cfg_nmodules();i++)if(cfg_instance_kind(cfg_instance(i))==M_SPACER)id=cfg_instance(i);
   for(int i=0;i<s->widget_hits_count;i++){struct widget_hit*r=s->widget_hits+i;if(r->z>=0&&r->id==id&&widget_visible(s,r->x+r->w/2,r->y+r->h/2)){designer_fixture_pointer(s,r->x+r->w/2,r->y+r->h/2);pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_PRESSED);pointer_motion(s,NULL,1,wl_fixed_from_int(ox+180),wl_fixed_from_int(140+s->widget_metrics[0]+16-s->widget_scroll_y));if(!s->widget_dragged)return 0;
   if(action==5)pointer_leave(s,NULL,0,s->surface);pointer_button(s,NULL,0,2,0x110,WL_POINTER_BUTTON_STATE_RELEASED);if(s->pending&CLICK)sangui_shm_settings_event(h,CLICK);return action==3?cfg_nmodules()==before-1&&module_pos(id)<0:cfg_nmodules()==before&&module_pos(id)>=0;}}
 }
 return 0;
}

void sangui_shm_tray_open(void){tray_open();}
void sangui_shm_tray_close(void){tray_close();}

int32_t sangui_shm_tray_menu_width(void){
 cairo_surface_t*image=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,1,1);cairo_t*cr=cairo_create(image);
 double max=112;for(int i=0;i<tray_menu_count();i++)if(!tray_menu_separator(i)){double w=ui_width(cr,tray_menu_label(i),13,0);if(w>max)max=w;}
 cairo_destroy(cr);cairo_surface_destroy(image);return CLAMP((int)ceil(max)+64,176,400);
}
int32_t sangui_shm_tray_menu_height(void){
 int content=tray_menu_content();return content?MIN(12+content,12+12*26):38;
}
void sangui_shm_popup_state(uint64_t h,int32_t kind,int32_t*out,uint64_t cap){
 struct host*s=host(h);if(cap<8)return;memset(out,0,8*sizeof *out);
 if(kind==4){tray_scroll_paint(s);out[0]=tray_menu_count();out[1]=s->tray_scroll_drawn;out[2]=s->selected;out[3]=tray_menu_content();}
 else if(kind==5){out[0]=s->selected;out[1]=s->screenshot_copy;}
 else if(kind==6){tray_scroll_paint(s);out[0]=tray_group_count(1);out[1]=s->tray_dragged?tray_token_index(1,s->pressed_tray):-1;out[2]=s->inside?overflow_slot_at(s,s->px,s->py,s->tray_scroll_drawn):-1;out[3]=s->tray_scroll_drawn;out[4]=s->selected;out[5]=(s->inside?1:0)|(s->tray_keyboard?2:0);out[6]=s->px;out[7]=s->py;}
 else if(kind==8){out[0]=s->selected;out[1]=ipc_task_index(s->context_address)>=0;out[2]=cfg_valid_desktop_id(s->context_id);out[3]=cfg_is_pin(s->context_id);}
 else if(kind==10){out[0]=s->hover_tray?1:0;out[1]=s->hover_tray?tray_token_index(s->hover_tray_group,s->hover_tray):taskbar_find(s->hover_task);out[2]=s->hover_tray_group;if(!out[0]&&out[1]>=0){out[3]=taskbar_windows(out[1]);if(hover_image){out[4]=cairo_image_surface_get_width(hover_image);out[5]=cairo_image_surface_get_height(hover_image);}}}
}
static int popup_toggle_bits(int toggle){return toggle<0?0:toggle?16:8;}
int32_t sangui_shm_popup_tray_row(int32_t i){return (tray_menu_separator(i)?1:0)|(tray_menu_enabled(i)?2:0)|(tray_menu_submenu(i)?4:0)|popup_toggle_bits(tray_menu_toggle(i));}
int32_t sangui_shm_popup_string(uint64_t h,int32_t kind,int32_t i,uint8_t*out,uint64_t cap){
 struct host*s=host(h);const char*t="";
 if(kind==4)t=tray_menu_label(i);else if(kind==8){int k=i==0?taskbar_find(s->context_task):ipc_task_index(s->context_address);t=i==0?(k>=0?taskbar_name(k):"Application"):(k>=0?ipc_task_title(k):"Launcher");}
 else if(kind==10)t=s->hover_tray?tray_group_name(s->hover_tray_group,i):taskbar_title(i);
 size_t n=t?strlen(t):0;if(!g_utf8_validate(t?t:"",n,NULL))return 0;if(n>cap){n=cap;while(n&&((unsigned char)t[n]&0xc0)==0x80)n--;}if(n)memcpy(out,t,n);return (int32_t)n;
}
void sangui_shm_popup_mark(uint64_t h,int32_t kind,int32_t x,int32_t y,uint32_t fg){
 cairo_t*cr=host(h)->cr;color(cr,fg);cairo_set_line_width(cr,1.6);
 if(kind==0){cairo_move_to(cr,x,y+4);cairo_line_to(cr,x+3,y+7);cairo_line_to(cr,x+9,y);}
 else {cairo_move_to(cr,x,y-4);cairo_line_to(cr,x+4,y);cairo_line_to(cr,x,y+4);}cairo_stroke(cr);
}
void sangui_shm_popup_tray_position(uint64_t h,int32_t i,int32_t bx,int32_t by,int32_t gx,int32_t gy,int32_t dragging,int32_t*out,uint64_t n){if(n<2)return;int x=gx,y=gy;drag_visual_position(host(h),tray_token(1,i),bx,by,gx,gy,dragging!=0,&x,&y);out[0]=x;out[1]=y;}
void sangui_shm_popup_icon(uint64_t h,int32_t group,int32_t i,int32_t x,int32_t y,int32_t size){if(group<0)taskbar_draw_icon(host(h)->cr,i,x,y,size);else tray_draw_group(host(h)->cr,group,i,x,y,size);}
void sangui_shm_popup_hover_image(uint64_t h,int32_t x,int32_t y){if(hover_image){cairo_t*cr=host(h)->cr;cairo_set_source_surface(cr,hover_image,x,y);cairo_paint(cr);}}
int32_t sangui_shm_tray_menu_event(uint64_t h,int32_t event){
 struct host*s=host(h);int n=tray_menu_count(),pick=-1;if(!n)return 1;
 if(event&KEY){
   if((s->keycode==1||s->keycode==5)&&tray_keyboard_current(s))pick=s->selected;
   else if(s->keycode==4&&!tray_menu_back()){s->selected=0;tray_scroll_reset(s);return 0;}
   else if(s->keycode==2||s->keycode==3){int d=s->keycode==2?-1:1;
     for(int i=s->selected+d;i>=0&&i<n;i+=d)if(!tray_menu_separator(i)&&tray_menu_enabled(i)){s->selected=i;break;}
     int top=0;for(int i=0;i<s->selected;i++)top+=tray_menu_row_height(i);tray_scroll_reveal(s,top,top+tray_menu_row_height(s->selected));
   }
 }
 if((event&CLICK)&&s->click_button==0x110&&tray_presented_current(s)&&s->tray_click_generation==tray_menu_generation()){int hit=tray_menu_pick(s,s->click_x,s->click_y);if(hit==s->tray_click_pick)pick=hit;s->tray_click_pick=-1;}
 if(pick>=0&&pick<n&&tray_menu_enabled(pick)&&!tray_menu_separator(pick)){
   bool sub=tray_menu_submenu(pick);int r=tray_menu_select(pick);if(sub){s->selected=0;tray_scroll_reset(s);}return r;
 }return 0;
}
void sangui_shm_tray_menu_close(void){tray_menu_close();}

int32_t sangui_shm_screenshot_option(int32_t i){return cfg_screenshot_option(i);}
int32_t sangui_shm_screenshot(int32_t mode,int32_t copy){char*dir=cfg_screenshot_directory();int rc=screenshot_run(mode,copy!=0,cfg_screenshot_option(0)!=0,dir);g_free(dir);return rc;}
int32_t sangui_shm_capture_frozen(int32_t mode){return screenshot_spawn_frozen(mode,cfg_screenshot_option(0)!=0);}
void sangui_shm_popup_input(uint64_t h,int32_t*out,uint64_t n){struct host*s=host(h);if(n<6)return;out[0]=s->keycode;out[1]=s->click_button;out[2]=s->click_x;out[3]=s->click_y;out[4]=s->selected;out[5]=s->screenshot_copy;}
void sangui_shm_popup_select(uint64_t h,int32_t selection,int32_t animate){struct host*s=host(h);s->selected=selection;if(animate)transition(s);}
void sangui_shm_popup_copy(uint64_t h,int32_t copy){host(h)->screenshot_copy=copy!=0;}
int32_t sangui_shm_popup_capture(uint64_t h,int32_t mode){struct host*s=host(h);return (mode==1||mode==2)&&screenshot_spawn(mode,s->screenshot_copy)==0;}

void sangui_shm_header_rule(uint64_t h){struct host*s=host(h);ui_fill(s->cr,16,0,s->width-32,2,1,cfg_color(C_ACCENT));}
int32_t sangui_shm_parse_int(const uint8_t*t,uint64_t n){if(!n||n>5)return 0;int v=0;for(uint64_t i=0;i<n;i++){if(t[i]<'0'||t[i]>'9')return 0;v=v*10+t[i]-'0';}return v;}

void sangui_shm_tray_preview(void){tray_menu_preview();}
void sangui_shm_tray_menu_preview_count(int32_t n){tray_menu_preview_count(n);}
void sangui_shm_tray_preview_scroll(uint64_t h,int32_t offset){struct host*s=host(h);if(s&&(s->mode==4||s->mode==6))tray_scroll_move(s,offset,0,0,true);}

int32_t sangui_shm_tray_overflow_event(uint64_t h,int32_t event){
 struct host*s=host(h);int n=tray_group_count(1);
 if((event&KEY)&&n>0){
   s->tray_keyboard=true;if(s->selected>=n)s->selected=n-1;
   int cols=overflow_cols(s);
   if(s->keycode==7)return tray_keyboard_current(s)&&!tray_move(1,s->selected,0,tray_count())?1:0;
   if(s->keycode==1)return tray_keyboard_current(s)?(tray_activate_group(1,s->selected,0x110,0,0)?2:1):0;
   int delta=s->keycode==2?-cols:s->keycode==3?cols:s->keycode==4?-1:s->keycode==5?1:0;
   s->selected=CLAMP(s->selected+delta,0,n-1);
   int top=(s->selected/cols)*TRAY_CELL;tray_scroll_reveal(s,top,top+TRAY_CELL);
   return 0;
 }
 if(!(event&CLICK))return 0;
 int from=tray_token_index(1,s->pressed_tray),to=overflow_slot(s,s->click_x,s->click_y);uint64_t click_token=s->tray_press_token;s->tray_press_token=0;
 bool drag=s->tray_dragged||abs(s->press_x-s->click_x)>6||abs(s->press_y-s->click_y)>6;
 s->pressed_tray=0;s->tray_dragged=false;s->pending|=REDRAW;
 if(s->click_button==0x110&&drag&&from>=0&&tray_presented_current(s)){
    int slot=s->popup_parent?tray_panel_slot(s->popup_parent,s->popup_left+s->click_x,s->click_y-s->height-6):-1;
    if(slot>=0&&slot<=tray_count()){if(!tray_move(1,from,0,slot))return 1;return 0;}
    if(to>=0){int n=tray_group_count(1);if(to>=n)to=n;else if(from<to)to++;if(!tray_move(1,from,1,to))return 3;}
    return 0;
 }
 if(s->click_button==0x110&&drag)return 0;
 if(to>=0&&to<tray_group_count(1)&&tray_presented_current(s)&&click_token==tray_token(1,to)){
    if(s->popup_parent)s->popup_parent->popup_x=s->popup_left+TRAY_PAD+(to%overflow_cols(s))*TRAY_CELL+TRAY_CELL/2;
    return tray_activate_group(1,to,s->click_button,s->click_x,s->click_y)?2:1;
 }
 return 0;
}
int32_t sangui_shm_tray_hidden_count(void){return tray_group_count(1);}

void sangui_shm_tray_overflow_preview(void){tray_overflow_preview();}
void sangui_shm_tray_overflow_count(int32_t n){tray_overflow_preview_count(n);}
void sangui_shm_preview_tray_tooltip(uint64_t h){struct host*s=host(h);s->hover_tray_group=1;s->hover_tray=tray_token(1,0);}

void sangui_shm_ipc_preview_count(int32_t n){taskbar_preview_separate();ipc_preview_count(n);}
void sangui_shm_ipc_preview_drag(void){taskbar_preview_separate();ipc_preview_drag();}
void sangui_shm_ipc_preview_attention(void){ipc_preview_attention();}

uint64_t sangui_shm_editor_load(const uint8_t*p,uint64_t n){
 if(!n||n>=4096||memchr(p,0,n))return 0;
 char path[4096];memcpy(path,p,n);path[n]=0;
 return (uintptr_t)editor_load(path);
}
uint64_t sangui_shm_editor_capture(int32_t mode){
 char*path=NULL;int rc=screenshot_capture(mode,&path,cfg_screenshot_option(0)!=0);
 if(rc||!path)return rc?0:1;
 cairo_surface_t*image=editor_load(path);unlink(path);g_free(path);return (uintptr_t)image;
}
uint64_t sangui_shm_editor_crop(uint64_t image,int32_t x,int32_t y,int32_t w,int32_t h){
 cairo_surface_t*src=(cairo_surface_t*)(uintptr_t)image;int sw=cairo_image_surface_get_width(src),sh=cairo_image_surface_get_height(src);
 if(x<0||y<0||w<=0||h<=0||x>sw-w||y>sh-h)return 0;
 cairo_surface_t*dst=cairo_image_surface_create(CAIRO_FORMAT_RGB24,w,h);if(cairo_surface_status(dst)!=CAIRO_STATUS_SUCCESS){cairo_surface_destroy(dst);return 0;}
 cairo_t*cr=cairo_create(dst);cairo_set_source_surface(cr,src,-x,-y);cairo_paint(cr);cairo_status_t status=cairo_status(cr);cairo_destroy(cr);
 if(status!=CAIRO_STATUS_SUCCESS){cairo_surface_destroy(dst);return 0;}return (uintptr_t)dst;
}
void sangui_shm_editor_selection(uint64_t h,int32_t ix,int32_t iy,int32_t iw,int32_t ih,int32_t x,int32_t y,int32_t w,int32_t height){
 cairo_t*cr=host(h)->cr;cairo_save(cr);cairo_rectangle(cr,ix,iy,iw,ih);cairo_clip(cr);cairo_set_fill_rule(cr,CAIRO_FILL_RULE_EVEN_ODD);
 cairo_rectangle(cr,ix,iy,iw,ih);if(w>0&&height>0)cairo_rectangle(cr,x,y,w,height);cairo_set_source_rgba(cr,0,0,0,.48);cairo_fill(cr);
 if(w>1&&height>1){cairo_set_source_rgb(cr,1,1,1);cairo_set_line_width(cr,1.5);cairo_rectangle(cr,x+.75,y+.75,w-1.5,height-1.5);cairo_stroke(cr);}cairo_restore(cr);
}
void sangui_shm_editor_free(uint64_t image){cairo_surface_destroy((cairo_surface_t*)(uintptr_t)image);}
int32_t sangui_shm_editor_w(uint64_t image){return cairo_image_surface_get_width((cairo_surface_t*)(uintptr_t)image);}
int32_t sangui_shm_editor_h(uint64_t image){return cairo_image_surface_get_height((cairo_surface_t*)(uintptr_t)image);}
void sangui_shm_editor_image(uint64_t h,uint64_t image,int32_t x,int32_t y,int32_t w,int32_t t){
 editor_image(host(h)->cr,(cairo_surface_t*)(uintptr_t)image,x,y,w,t);
}
void sangui_shm_shot_view(uint64_t h,uint64_t image,int32_t x,int32_t y,int32_t w,int32_t t){
 struct host*s=host(h);if(w<=0||t<=0||s->width<=0||s->height<=0)return;
 int pw=s->width*s->scale,ph=s->height*s->scale;
 cairo_surface_t*src=(cairo_surface_t*)(uintptr_t)image;
 /* Most high-DPI outputs already map one capture pixel to one buffer pixel.
    Only cache the resampled background on outputs that actually need it. */
 bool scaled=pw!=w||ph!=t;
 if(s->shot_base&&(!scaled||s->shot_source!=image||s->shot_x!=x||s->shot_y!=y||s->shot_w!=w||s->shot_h!=t||s->shot_pw!=pw||s->shot_ph!=ph)){
   cairo_surface_destroy(s->shot_base);s->shot_base=NULL;
 }
 if(scaled&&!s->shot_base&&(uint64_t)pw*ph<=16777216){
   cairo_surface_t*base=cairo_image_surface_create(CAIRO_FORMAT_RGB24,pw,ph);
   if(cairo_surface_status(base)==CAIRO_STATUS_SUCCESS){
     cairo_t*c=cairo_create(base);editor_capture_view(c,src,x,y,w,t,pw,ph);
     bool ok=cairo_status(c)==CAIRO_STATUS_SUCCESS;cairo_destroy(c);
     if(ok){cairo_surface_set_device_scale(base,s->scale,s->scale);s->shot_base=base;s->shot_source=image;s->shot_x=x;s->shot_y=y;s->shot_w=w;s->shot_h=t;s->shot_pw=pw;s->shot_ph=ph;}
     else cairo_surface_destroy(base);
   }else cairo_surface_destroy(base);
 }
 cairo_t*cr=s->cr;
 if(s->shot_base){cairo_save(cr);cairo_set_source_surface(cr,s->shot_base,0,0);cairo_pattern_set_filter(cairo_get_source(cr),CAIRO_FILTER_NEAREST);cairo_paint(cr);cairo_restore(cr);}
 else editor_capture_view(cr,src,x,y,w,t,s->width,s->height);
}
void sangui_shm_editor_clip(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t t){
 cairo_t*cr=host(h)->cr;cairo_save(cr);cairo_rectangle(cr,x,y,w,t);cairo_clip(cr);
}
void sangui_shm_editor_icon(uint64_t h,int32_t id,int32_t x,int32_t y,uint32_t rgb){
 cairo_t*cr=host(h)->cr;const char*roles[]={NULL,"pen","rectangle","arrow","redact","text","grip","undo","redo","save","copy","close",NULL,NULL,NULL,NULL,NULL,"list"};
 if(id>=0&&id<(int)G_N_ELEMENTS(roles)&&roles[id]&&semantic_live_draw(cr,roles[id],x+6,y+6,20,rgb))return;
 cairo_save(cr);cairo_translate(cr,x+6,y+6);color(cr,rgb);
 cairo_set_line_width(cr,1.8);cairo_set_line_cap(cr,CAIRO_LINE_CAP_ROUND);cairo_set_line_join(cr,CAIRO_LINE_JOIN_ROUND);
 #define M(a,b) cairo_move_to(cr,a,b)
 #define L(a,b) cairo_line_to(cr,a,b)
 switch(id){
 case 1:M(4,16);L(5,11);L(15,1);L(19,5);L(9,15);L(4,16);M(13,3);L(17,7);break;
 case 2:cairo_rectangle(cr,2,3,16,14);break;
 case 3:M(3,17);L(17,3);M(9,3);L(17,3);L(17,11);break;
 case 4:cairo_rectangle(cr,3,4,14,12);cairo_fill(cr);break;
 case 5:M(3,4);L(17,4);M(10,4);L(10,17);M(6,17);L(14,17);break;
 case 6:M(10,2);L(10,18);M(2,10);L(18,10);M(7,5);L(10,2);L(13,5);M(7,15);L(10,18);L(13,15);M(5,7);L(2,10);L(5,13);M(15,7);L(18,10);L(15,13);break;
 case 7:M(8,3);L(2,8);L(8,13);M(2,8);L(12,8);cairo_curve_to(cr,19,8,19,17,12,17);break;
 case 8:M(12,3);L(18,8);L(12,13);M(18,8);L(8,8);cairo_curve_to(cr,1,8,1,17,8,17);break;
 case 9:cairo_rectangle(cr,3,2,14,16);M(6,2);L(6,8);L(14,8);L(14,2);M(6,18);L(6,12);L(14,12);L(14,18);break;
 case 10:cairo_rectangle(cr,6,6,12,12);M(14,3);L(3,3);L(3,14);break;
 case 11:M(4,4);L(16,16);M(16,4);L(4,16);break;
 case 17:M(2,4);L(18,4);M(2,10);L(18,10);cairo_stroke(cr);cairo_set_line_width(cr,4);M(2,16);L(18,16);break;
 case 18:case 19:cairo_arc(cr,8,8,6,0,6.28318530718);M(12,12);L(18,18);M(5,8);L(11,8);if(id==19){M(8,5);L(8,11);}break;
 case 20:M(8,2);L(2,2);L(2,8);M(12,2);L(18,2);L(18,8);M(2,12);L(2,18);L(8,18);M(12,18);L(18,18);L(18,12);break;
 case 21:M(5,5);L(8,2);L(8,18);M(4,18);L(12,18);M(15,5);L(15,15);break;
 case 22:M(2,5);L(8,5);L(10,7);L(18,7);L(18,17);L(2,17);L(2,5);M(10,10);L(10,15);M(7.5,12.5);L(12.5,12.5);break;
 default:break;
 }
 cairo_stroke(cr);cairo_restore(cr);
 #undef M
 #undef L
}
void sangui_shm_editor_transform(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t t,int32_t iw,int32_t ih){
 cairo_t*cr=host(h)->cr;cairo_save(cr);cairo_rectangle(cr,x,y,w,t);cairo_clip(cr);cairo_translate(cr,x,y);cairo_scale(cr,(double)w/iw,(double)t/ih);
}
void sangui_shm_editor_restore(uint64_t h){cairo_restore(host(h)->cr);}
void sangui_shm_editor_shape(uint64_t h,int32_t tool,int32_t x,int32_t y,int32_t x2,int32_t y2,int32_t width,uint32_t rgb,const uint8_t*text,uint64_t n){
 char label[256]={0};if(n<sizeof label&&g_utf8_validate((const char*)text,n,NULL))memcpy(label,text,n);
 editor_shape(host(h)->cr,tool,x,y,x2,y2,width,rgb,label);
}
uint64_t sangui_shm_editor_input(uint64_t h){struct host*s=host(h);if(s->editor_head==s->editor_tail)return 0;uint64_t e=s->editor_events[s->editor_head];s->editor_head=(s->editor_head+1)%1024;return e;}
int32_t sangui_shm_editor_text_byte(uint64_t h,int32_t i){return i>=0&&i<256?(unsigned char)host(h)->query[i]:0;}
void sangui_shm_editor_text_clear(uint64_t h){struct host*s=host(h);memset(s->query,0,sizeof s->query);s->cursor[0]=s->anchor[0]=0;s->input_shift=0;}
#include "agenda_input.inc"
#include "weather_input.inc"
void sangui_shm_editor_text_active(uint64_t h,int32_t active){struct host*s=host(h);bool on=active!=0;if(s->editor_entry_active==on)return;paste_cancel(s);s->editor_entry_active=on;if(on)caret_reset(s);else s->pending|=REDRAW;}
void sangui_shm_editor_entry_at(uint64_t h,int32_t x,int32_t y,int32_t w){struct host*s=host(h);if(w<=16)return;ui_fill(s->cr,x,y,w,30,6,cfg_color(C_CARD));draw_input(s,0,0,x+8,y,w-16,30,13,false,"Text · Enter to place · Esc cancels",true);}
void sangui_shm_wallhaven_entry(uint64_t h,int32_t x,int32_t y,int32_t w){struct host*s=host(h);if(w<=16)return;ui_fill(s->cr,x,y,w,30,6,cfg_color(C_CARD));draw_input(s,0,0,x+8,y,w-16,30,13,false,"Search Wallhaven",true);}
void sangui_shm_editor_entry(uint64_t h){struct host*s=host(h);int w=s->width-326;if(w<=0)return;ui_fill(s->cr,310,54,w,34,6,cfg_color(C_CARD));draw_input(s,0,0,318,54,w-16,34,13,false,"Text · Enter to place · Esc cancels",true);}
int32_t sangui_shm_editor_save_as(uint64_t h,const uint8_t*path,uint64_t n){
 struct host*s=host(h);if(!s||s->mode!=7||s->display||!path||!n||n>=4096||memchr(path,0,n))return 2;
 char dest[4096];memcpy(dest,path,n);dest[n]=0;
 for(int i=0;i<BUFFER_COUNT;i++)if(s->buffers[i].image)return screenshot_save_as(s->buffers[i].image,dest);
 return 2;
}
int32_t sangui_shm_editor_export(uint64_t h,int32_t copy){struct host*s=host(h);for(int i=0;i<BUFFER_COUNT;i++)if(s->buffers[i].image){char*dir=cfg_screenshot_directory();int rc=screenshot_export(s->buffers[i].image,copy!=0,dir);g_free(dir);return rc;}return 2;}

void sangui_shm_editor_button(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t height,uint32_t bg){ui_fill(host(h)->cr,x,y,w,height,7,bg);}

int32_t sangui_shm_task_menu_action(uint64_t h,int32_t pick){
 struct host*s=host(h);
 if(pick==0&&ipc_task_index(s->context_address)>=0){ipc_task_focus_address(s->context_address);return 1;}
 if(pick==1&&cfg_valid_desktop_id(s->context_id)){taskbar_launch(s->context_id);return 1;}
 if(pick==2&&cfg_valid_desktop_id(s->context_id)){if(!cfg_toggle_pin(s->context_id)){taskbar_invalidate();return 1;}return 0;}
 if(pick==3&&ipc_task_index(s->context_address)>=0){ipc_task_close_address(s->context_address);return 1;}
 return 0;
}

static unsigned palette_seen,export_seen;
int32_t sangui_shm_palette_pixels(uint32_t*out,uint64_t cap){
 unsigned rev=cfg_palette_revision();if(palette_seen==rev)return 0;palette_seen=rev;
 if(!cfg_auto_palette())return 0;char*path=cfg_video_palette_path();int n=path?wallpaper_samples(path,out,cap):0;g_free(path);
 if(!n){char*preferred=cfg_wallpaper_palette_output();path=cfg_wallpaper_output_path(preferred);g_free(preferred);n=wallpaper_samples(path,out,cap);g_free(path);}return n;
}
void sangui_shm_palette_set(const uint32_t*colors,uint64_t n){if(n==8)cfg_set_palette(colors,8);}
void sangui_shm_palette_focus(uint32_t color){cfg_set_focus_color(color);}
uint32_t sangui_shm_theme_border(void){return cfg_theme_border();}
int32_t sangui_shm_theme_export_needed(void){unsigned rev=cfg_palette_revision();if(export_requested)return 1;if(!cfg_theme_export_enabled()||export_seen==rev)return 0;return 1;}
int32_t sangui_shm_theme_export_write(const uint8_t*a,uint64_t an,const uint8_t*b,uint64_t bn){
 if(!an||!bn||an>4096||bn>4096||memchr(a,0,an)||memchr(b,0,bn))return -1;
 char*legacy=g_strndup((const char*)a,an),*lua=g_strndup((const char*)b,bn);
 int result=cfg_write_theme_export(legacy,lua);g_free(legacy);g_free(lua);
 export_status=result? -1:1;export_requested=false;if(!result)export_seen=cfg_palette_revision();return result;
}

uint64_t sangui_shm_wallpaper_open(void){
 char*p=cfg_wallpaper_path();if(!p)return 0;g_free(p);
 return open_layer(1,9,NULL,0,0);
}
int32_t sangui_shm_wallpaper_managed(void){return cfg_wallpaper_managed();}
uint32_t sangui_shm_wallpaper_revision(void){return cfg_wallpaper_revision();}
void sangui_shm_wallpaper_draw(uint64_t h){
 struct host*s=host(h);char*p=cfg_wallpaper_path();wallpaper_draw_fit(s->cr,p,0,0,s->width,s->height,0,cfg_wallpaper_output_fit(""));g_free(p);
}
/* Narrow output adapter for video selections. The bar still uses its existing
 * discovery/lifecycle; the main loop holds per-output Blood state. */
int32_t sangui_shm_video_sync(uint64_t h,uint64_t settings_handle){
 struct host*s=host(h);const char*names[OUTPUT_COUNT];int n=0;const char*primary=NULL;
 for(int i=0;i<OUTPUT_COUNT;i++)if(s->outputs[i].wl&&s->outputs[i].connector[0]){
   names[n++]=s->outputs[i].connector;if(s->outputs[i].entered)primary=s->outputs[i].connector;
 }
 int changed=cfg_video_outputs(names,n);
 if(!primary&&n==1)primary=names[0];
 char*preferred=cfg_wallpaper_palette_output();if(*preferred){primary=NULL;for(int i=0;i<n;i++)if(!strcmp(preferred,names[i]))primary=names[i];}
 changed|=cfg_video_palette_output(primary);g_free(preferred);
 if(changed&&settings_handle){struct host*settings=host(settings_handle);if(settings->setting_edit>=SET_VIDEO_OUTPUT&&settings->setting_edit<=SET_VIDEO_RETRY)settings->setting_edit=0;if(settings->setting_dropdown==SET_VIDEO_OUTPUT||settings->setting_dropdown==SET_PANEL_PRIMARY||settings->setting_dropdown==SET_NOTICE_OUTPUT)setting_cancel_dropdown(settings);settings->pending|=REDRAW;}
 return changed;
}
uint32_t sangui_shm_video_output_id(uint64_t h,int32_t i){
 struct host*s=host(h);if(i<0||i>=OUTPUT_COUNT||!s->outputs[i].wl||!s->outputs[i].connector[0])return 0;
 for(int j=0;j<OUTPUT_COUNT;j++)if(j!=i&&s->outputs[j].wl&&!strcmp(s->outputs[j].connector,s->outputs[i].connector))return 0;
 return s->outputs[i].connector_token;
}
int32_t sangui_shm_video_has_named(uint64_t h){for(int i=0;i<OUTPUT_COUNT;i++)if(sangui_shm_video_output_id(h,i))return 1;return 0;}
static int32_t video_copy(const char*s,uint8_t*out,uint64_t cap){size_t n=s?strlen(s):0;if(n>=cap)return 0;memcpy(out,s?s:"",n);return (int32_t)n;}
int32_t sangui_shm_video_output_name(uint64_t h,int32_t i,uint8_t*out,uint64_t cap){
 struct host*s=host(h);return i>=0&&i<OUTPUT_COUNT&&s->outputs[i].wl?video_copy(s->outputs[i].connector,out,cap):0;
}
uint64_t sangui_shm_video_selection(uint64_t h,int32_t i){
 struct host*s=host(h);if(i<0||i>=OUTPUT_COUNT||!s->outputs[i].wl)return 0;
 const char*n=s->outputs[i].connector;return (cfg_video_revision(n)<<2)|(uint64_t)cfg_video_enabled(n)|((uint64_t)cfg_video_hwdec(n)<<1);
}
int32_t sangui_shm_video_fit(uint64_t h,int32_t i){struct host*s=host(h);return i>=0&&i<OUTPUT_COUNT&&s->outputs[i].wl?cfg_wallpaper_video_fit(s->outputs[i].connector):1;}
int32_t sangui_shm_video_path(uint64_t h,int32_t i,uint8_t*out,uint64_t cap){
 struct host*s=host(h);if(i<0||i>=OUTPUT_COUNT||!s->outputs[i].wl)return 0;
 char*p=cfg_video_path(s->outputs[i].connector,0);int n=video_copy(p,out,cap);g_free(p);return n;
}
int32_t sangui_shm_video_phase(uint64_t h,int32_t i,int32_t phase){
 struct host*s=host(h);return i>=0&&i<OUTPUT_COUNT&&s->outputs[i].wl?cfg_video_set_phase(s->outputs[i].connector,phase):0;
}
uint64_t sangui_shm_video_background_open(uint64_t h,int32_t i){
 struct host*s=host(h);if(i<0||i>=OUTPUT_COUNT||!s->outputs[i].wl||!s->outputs[i].connector[0])return 0;
 int slot=0;while(slot<OUTPUT_COUNT&&video_backgrounds[slot])slot++;if(slot==OUTPUT_COUNT)return 0;
 uint64_t result=open_layer_named(1,9,NULL,0,0,s->outputs[i].connector);
 if(result)video_backgrounds[slot]=host(result);return result;
}
void sangui_shm_video_background_draw(uint64_t background,uint64_t main_handle,int32_t i){
 struct host*s=host(background),*main=host(main_handle);char*p=NULL;
 if(i>=0&&i<OUTPUT_COUNT&&main->outputs[i].wl)p=cfg_video_poster_path(main->outputs[i].connector);
 const char*name=i>=0&&i<OUTPUT_COUNT&&main->outputs[i].wl?main->outputs[i].connector:"";int fit=cfg_wallpaper_output_fit(name);
 int ok=p&&*p?wallpaper_draw_fit(s->cr,p,0,0,s->width,s->height,0,fit):0;g_free(p);
 if(!ok){p=cfg_wallpaper_output_path(name);ok=wallpaper_draw_fit(s->cr,p,0,0,s->width,s->height,0,fit);g_free(p);}
 if(!ok){p=cfg_wallpaper_path();wallpaper_draw_fit(s->cr,p,0,0,s->width,s->height,0,fit);g_free(p);}
}
void sangui_shm_preview_wallpaper_settings(uint64_t h){host(h)->settings_tab=7;}
void sangui_shm_preview_video_settings(uint64_t h){host(h)->settings_tab=7;host(h)->video_settings=true;static const char*names[]={"DP-1","HDMI-A-1"};cfg_video_outputs(names,2);}

uint64_t sangui_shm_now_ms(void){return millis();}
uint64_t sangui_shm_now_us(void){return (uint64_t)g_get_monotonic_time();}
int32_t sangui_shm_hover_delay(void){return cfg_preview_delay();}
uint64_t sangui_shm_hover_identity(uint64_t h){
 struct host*s=host(h);s->hover_bottom_margin=6;int hit=s->inside?task_hit_at(s,s->px):-1;
 int slot=s->inside?tray_panel_slot(s,s->px,s->py):-1;
 uint64_t tray=tray_token(0,slot);if(tray!=s->hover_tray_block)s->hover_tray_block=0;
 if(tray&&!s->hover_tray_block&&!s->pointer_pressed&&!s->pressed_tray&&!s->pressed_task[0]){
   if(s->hover_tray!=tray||s->hover_tray_group){s->hover_serial++;if(!s->hover_serial)s->hover_serial=1;}
   s->hover_tray=tray;s->hover_tray_group=0;s->hover_task[0]=s->hover_address[0]=0;
   for(int i=0;i<s->module_count;i++)if(s->module_id[i]==M_TRAY){s->hover_task_x=s->module_x[i]+slot*TRAY_SLOT+TRAY_SLOT/2;break;}
   return s->hover_serial;
 }
 s->hover_tray=0;
 const char*key=hit>=0?s->task_hits[hit].key:"";if(strcmp(key,s->hover_block))s->hover_block[0]=0;
 if(!*key||s->hover_block[0]||s->pointer_pressed||s->pressed_task[0]){s->hover_task[0]=s->hover_address[0]=0;return 0;}
 int i=taskbar_find(key);if(i<0||taskbar_windows(i)>0){s->hover_task[0]=s->hover_address[0]=0;return 0;}
 const char*address="";for(int j=0;j<taskbar_windows(i);j++){const char*a=taskbar_address(i,j);if(!*address||ipc_task_active(ipc_task_index(a)))address=a;}
 if(strcmp(s->hover_task,key)||strcmp(s->hover_address,address)){
   snprintf(s->hover_task,sizeof s->hover_task,"%s",key);snprintf(s->hover_address,sizeof s->hover_address,"%s",address);s->hover_serial++;
   if(!s->hover_serial)s->hover_serial=1;
 }
 s->hover_task_x=s->task_hits[hit].x+s->task_hits[hit].w/2;return s->hover_serial;
}
uint64_t sangui_shm_hover_hidden(uint64_t h,uint64_t popup){
 struct host*s=host(h),*p=host(popup);if(!p||p->mode!=6)return 0;
 int slot=p->inside?overflow_slot(p,p->px,p->py):-1;
 uint64_t tray=tray_token(1,slot);
 if(!tray||p->pointer_pressed||p->pressed_tray||!tray_presented_current(p)){s->hover_tray=0;return 0;}
 if(s->hover_tray!=tray||!s->hover_tray_group){s->hover_serial++;if(!s->hover_serial)s->hover_serial=1;}
 int cols=overflow_cols(p);
 s->hover_tray=tray;s->hover_tray_group=1;s->hover_task[0]=s->hover_address[0]=0;
 s->hover_task_x=p->popup_left+TRAY_PAD+(slot%cols)*TRAY_CELL+TRAY_CELL/2;
 s->hover_bottom_margin=p->height+10-CLAMP(TRAY_PAD+(slot/cols)*TRAY_CELL-p->tray_scroll_painted,TRAY_PAD,p->height-TRAY_PAD);
 return s->hover_serial;
}

#define GROUP_CAPTURE_LIMIT 5
static struct {
 uint64_t token; uint64_t epoch; int count,job,scale,w,h,page_first,page_count;
 bool supported,presented;
 char key[TASKBAR_KEY];
 char addresses[TASKBAR_LIMIT][40];
 char titles[TASKBAR_LIMIT][512];
 cairo_surface_t *images[GROUP_CAPTURE_LIMIT];
 int capture_status[GROUP_CAPTURE_LIMIT];
} group_preview={.job=-1,.page_first=-1};
static int group_index(uint64_t token){
 if(!token)return -1;
 for(int i=0;i<taskbar_count();i++)if(taskbar_token(i)==token)return i;
 return -1;
}
static int group_height(struct host*s){return !s->display?720:output_height(s);}
static uint64_t group_epoch(struct host*s,int i){
 if(i<0||taskbar_windows(i)<=0)return 0;
 uint64_t h=1469598103934665603ULL;h^=(uint64_t)(unsigned)i;h*=1099511628211ULL;
 for(int j=0;j<taskbar_windows(i);j++){
   const unsigned char*p=(const unsigned char*)taskbar_address(i,j);
   if(!p||!*p)return 0;
   while(*p){h^=*p++;h*=1099511628211ULL;} h^=255;h*=1099511628211ULL;
 }
 h^=(uint64_t)(unsigned)s->width;h*=1099511628211ULL;h^=(uint64_t)(unsigned)group_height(s);h*=1099511628211ULL;h^=(uint64_t)(unsigned)s->scale;h*=1099511628211ULL;
 return h?h:1;
}
uint64_t sangui_shm_group_probe(uint64_t handle){
 struct host*s=host(handle);int hit=s->inside?task_hit_at(s,s->px):-1;
 const char*key=hit>=0?s->task_hits[hit].key:"";
 if(strcmp(key,s->hover_block))s->hover_block[0]=0;
 if(!*key||s->hover_block[0]||s->pointer_pressed||s->pressed_task[0]||s->task_dragged)return 0;
 int i=taskbar_find(key);
 if(i<0||taskbar_windows(i)<=0)return 0;
 s->hover_task_x=s->task_hits[hit].x+s->task_hits[hit].w/2;
 return taskbar_token(i);
}
uint64_t sangui_shm_group_epoch(uint64_t handle,uint64_t token){return group_epoch(host(handle),group_index(token));}
int32_t sangui_shm_group_inside(uint64_t h){struct host*s=host(h);return s&&s->inside;}
int32_t sangui_shm_group_panel_busy(uint64_t h){struct host*s=host(h);return s&&(s->pointer_pressed||s->pressed_task[0]||s->task_dragged);}
int32_t sangui_shm_group_output_height(uint64_t h){return group_height(host(h));}
int32_t sangui_shm_group_center(uint64_t h){return host(h)->hover_task_x;}
void sangui_shm_group_block(uint64_t h){struct host*s=host(h);if(group_preview.key[0])g_strlcpy(s->hover_block,group_preview.key,sizeof s->hover_block);}
void sangui_shm_group_stop(void){
 if(group_preview.token){window_preview_cancel();for(int i=0;i<GROUP_CAPTURE_LIMIT;i++)if(group_preview.images[i])cairo_surface_destroy(group_preview.images[i]);}
 memset(&group_preview,0,sizeof group_preview);group_preview.job=-1;group_preview.page_first=-1;
}
int32_t sangui_shm_group_begin(uint64_t h,uint64_t token){
 sangui_shm_group_stop();
 struct host*s=host(h);int i=group_index(token);uint64_t epoch=group_epoch(s,i);if(!epoch)return 0;
 int n=taskbar_windows(i);if(n<1||n>TASKBAR_LIMIT)return 0;
 for(int j=0;j<n;j++){
   const char*a=taskbar_address(i,j);const char*t=taskbar_member_title(i,j);
   if(!a||strlen(a)>=sizeof group_preview.addresses[j])return 0;
   for(int k=0;k<j;k++)if(!strcmp(a,group_preview.addresses[k]))return 0;
   g_strlcpy(group_preview.addresses[j],a,sizeof group_preview.addresses[j]);g_strlcpy(group_preview.titles[j],t?t:"",sizeof group_preview.titles[j]);
 }
 group_preview.token=token;group_preview.epoch=epoch;group_preview.count=n;group_preview.scale=s->scale;group_preview.w=s->width;group_preview.h=group_height(s);
 g_strlcpy(group_preview.key,taskbar_key(i),sizeof group_preview.key);
 group_preview.supported=preview_capable(s);
 return n;
}
int32_t sangui_shm_group_valid(uint64_t h){
 if(!group_preview.token)return 0;struct host*s=host(h);int i=group_index(group_preview.token);
 if(i<0||strcmp(taskbar_key(i),group_preview.key)||taskbar_windows(i)!=group_preview.count||group_epoch(s,i)!=group_preview.epoch)return 0;
 for(int j=0;j<group_preview.count;j++)if(strcmp(taskbar_address(i,j),group_preview.addresses[j])||ipc_task_index(group_preview.addresses[j])<0)return 0;
 return s->width==group_preview.w&&s->scale==group_preview.scale&&group_height(s)==group_preview.h;
}
int32_t sangui_shm_group_cards(void){return group_preview.supported;}
int32_t sangui_shm_group_title(int32_t i,uint8_t*out,uint64_t cap){
 if(i<0||i>=group_preview.count||!out||!cap)return 0;
 size_t n=MIN(strlen(group_preview.titles[i]),cap);memcpy(out,group_preview.titles[i],n);return (int32_t)n;
}
static int group_capture_slot(int i){return group_preview.page_first>=0&&i>=group_preview.page_first&&i<group_preview.page_first+group_preview.page_count?i-group_preview.page_first:-1;}
uint64_t sangui_shm_group_image(int32_t i){int slot=group_capture_slot(i);return slot>=0?(uint64_t)(uintptr_t)group_preview.images[slot]:0;}
int32_t sangui_shm_group_capture_status(int32_t i){int slot=group_capture_slot(i);return slot>=0?group_preview.capture_status[slot]:0;}
/* Grouped preview paint primitives: logical-pixel vector geometry, no capture or input side effects. */
int32_t sangui_shm_group_flags(int32_t i){
 if(i<0||i>=group_preview.count)return 0;int index=ipc_task_index(group_preview.addresses[i]);
 return index<0?0:(ipc_task_active(index)?1:0)|(ipc_task_urgent(index)?2:0);
}
void sangui_shm_group_card(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t ht,int32_t state,int32_t flags){
 struct host*s=host(h);if(!s||!s->cr)return;
 uint32_t card=cfg_color(C_CARD),text=cfg_color(C_TEXT);
 uint32_t bg=state==2?blend(card,text,.15):state==1?cfg_color(C_HOVER):card;
 ui_fill(s->cr,x,y,w,ht,8,bg);
 uint32_t edge=(flags&2)?cfg_color(C_ACCENT):(flags&1)?cfg_color(C_FOCUS):state?blend(cfg_color(C_LINE),text,.16):cfg_color(C_LINE);
 ui_outline(s->cr,x,y,w,ht,7.5,1,edge);
}
void sangui_shm_group_close_mark(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t ht,int32_t state){
 struct host*s=host(h);if(!s||!s->cr)return;cairo_t*cr=s->cr;
 if(state)ui_fill(cr,x,y,w,ht,6,blend(cfg_color(C_CARD),cfg_color(C_TEXT),state==2?.25:.14));
 double cx=x+w/2.0,cy=y+ht/2.0;if(semantic_live_draw(cr,"close",cx-7,cy-7,14,cfg_color(state?C_TEXT:C_MUTED)))return; cairo_save(cr);color(cr,cfg_color(state?C_TEXT:C_MUTED));
 cairo_set_line_width(cr,1.55);cairo_set_line_cap(cr,CAIRO_LINE_CAP_ROUND);
 cairo_move_to(cr,cx-3.8,cy-3.8);cairo_line_to(cr,cx+3.8,cy+3.8);cairo_move_to(cr,cx+3.8,cy-3.8);cairo_line_to(cr,cx-3.8,cy+3.8);cairo_stroke(cr);cairo_restore(cr);
}
void sangui_shm_group_window_mark(uint64_t h,int32_t x,int32_t y,int32_t size,uint32_t fg){
 struct host*s=host(h);if(!s||!s->cr||size<8)return;cairo_t*cr=s->cr;
 if(semantic_live_draw(cr,"window",x,y,size,fg))return;
 ui_outline(cr,x+.5,y+1,size-1,size-2,2.5,1.35,fg);
 cairo_save(cr);color(cr,fg);cairo_set_line_width(cr,1.25);cairo_move_to(cr,x+2,y+5);cairo_line_to(cr,x+size-2,y+5);cairo_stroke(cr);cairo_restore(cr);
}
void sangui_shm_group_thumbnail(uint64_t h,uint64_t image,int32_t x,int32_t y,int32_t w,int32_t ht){
 struct host*s=host(h);if(!s||!s->cr||w<=0||ht<=0)return;cairo_t*cr=s->cr;
 ui_fill(cr,x,y,w,ht,6,cfg_color(C_BG));
 cairo_surface_t*img=(cairo_surface_t*)(uintptr_t)image;
 if(img&&cairo_surface_status(img)==CAIRO_STATUS_SUCCESS&&cairo_surface_get_type(img)==CAIRO_SURFACE_TYPE_IMAGE){
   int iw=cairo_image_surface_get_width(img),ih=cairo_image_surface_get_height(img);
   if(iw>0&&ih>0){double ratio=MIN(w/(double)iw,ht/(double)ih);
     int dw=MAX(1,MIN(w,(int)floor(iw*ratio+.5))),dh=MAX(1,MIN(ht,(int)floor(ih*ratio+.5)));
     int px=x+(w-dw)/2,py=y+(ht-dh)/2;
     cairo_save(cr);cairo_new_path(cr);material_shape(cr,px,py,dw,dh,6);cairo_clip(cr);
     editor_image(cr,img,px,py,dw,dh);cairo_restore(cr);return;
   }
 }
 sangui_shm_group_window_mark(h,x+(w-24)/2,y+(ht-24)/2,24,cfg_color(C_MUTED));
}
void sangui_shm_group_title_tip(uint64_t h,const uint8_t*text,uint64_t n,int32_t x,int32_t y,int32_t w,int32_t max_h){
 struct host*s=host(h);if(!s||!s->cr||!text||!n||w<60||max_h<28)return;
 cairo_t*cr=s->cr;char*value=g_utf8_make_valid((const char*)text,MIN(n,512));if(!value)return;
 for(char*p=value;*p;p++)if((unsigned char)*p<32)*p=' ';
 int line_h=15,limit=MAX(1,MIN(8,(max_h-12)/line_h)),lines=0;char*parts[8]={0};const char*p=value;
 while(*p&&lines<limit){
   const char*q=p,*end=p,*space=NULL;
   while(*q){const char*next=g_utf8_next_char(q);char*piece=g_strndup(p,next-p);double tw=ui_width(cr,piece,11,0);g_free(piece);if(tw>w-16)break;end=next;if(g_unichar_isspace(g_utf8_get_char(q)))space=q;q=next;}
   if(end==p)end=g_utf8_next_char(p);
   if(*end&&space&&space>p+(end-p)/2)end=space;
   if(lines==limit-1&&*end){parts[lines++]=g_strdup(p);break;}
   parts[lines++]=g_strndup(p,end-p);p=end;while(*p==' ')p++;
 }
 int ht=lines*line_h+12;int top=CLAMP(y,4,MAX(4,s->height-ht-4));
 ui_fill(cr,x,top,w,ht,7,cfg_color(C_BG));ui_outline(cr,x,top,w,ht,6.5,1,cfg_color(C_LINE));
 for(int j=0;j<lines;j++){ui_text_fit(cr,parts[j],x+8,top+6+j*line_h,w-16,line_h,11,0,cfg_color(C_TEXT));g_free(parts[j]);}g_free(value);
}
uint64_t sangui_shm_group_fixture_image(int32_t kind){
 if(kind<0||kind>2)return 0;cairo_surface_t*img=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,376,216);
 if(cairo_surface_status(img)!=CAIRO_STATUS_SUCCESS){cairo_surface_destroy(img);return 0;}
 cairo_t*cr=cairo_create(img);color(cr,kind==0?0x286a52:kind==1?0x486076:0x5b4b73);cairo_paint(cr);
 ui_fill(cr,25,25,326,166,7,0x151820);ui_fill(cr,25,25,326,26,7,0x343b47);
 ui_fill(cr,37,35,7,7,3,0xa9b8c5);ui_fill(cr,50,35,7,7,3,0xa9b8c5);ui_fill(cr,63,35,7,7,3,0xa9b8c5);
 ui_fill(cr,37,62,70,114,4,0x232934);
 for(int j=0;j<6;j++){uint32_t tone=j%3==0?0x8dbdad:0x7a899c;ui_fill(cr,120,67+j*17,110+(j%3)*34,5,2,tone);}
 cairo_destroy(cr);return (uint64_t)(uintptr_t)img;
}
uint64_t sangui_shm_group_pointer(uint64_t h){struct host*s=host(h);if(!s||!s->inside)return 0;return (1ULL<<32)|((uint64_t)(uint16_t)s->px<<16)|(uint16_t)s->py;}
uint64_t sangui_shm_group_event(uint64_t h){struct host*s=host(h);if(s->editor_head==s->editor_tail)return 0;uint64_t e=s->editor_events[s->editor_head];s->editor_head=(s->editor_head+1)%1024;return e;}
int32_t sangui_shm_group_action(uint64_t h,int32_t kind,int32_t i){
 if(i<0||i>=group_preview.count||!sangui_shm_group_valid(h))return 0;
 if(!host(h)->display)return kind*1000+i; /* Explicit headless fixture only. */
 if(kind==1)return ipc_task_focus_address(group_preview.addresses[i]);
 if(kind==2)return ipc_task_close_address(group_preview.addresses[i]);return 0;
}
static void group_capture_page(int first,int count){
 if(group_preview.page_first==first&&group_preview.page_count==count)return;
 cairo_surface_t*images[GROUP_CAPTURE_LIMIT]={0};int statuses[GROUP_CAPTURE_LIMIT]={0};int job=-1;
 for(int i=0;i<group_preview.page_count;i++){
   int index=group_preview.page_first+i,slot=index-first;
   if(first>=0&&slot>=0&&slot<count){images[slot]=group_preview.images[i];statuses[slot]=group_preview.capture_status[i];if(group_preview.job==i)job=slot;}
   else if(group_preview.images[i])cairo_surface_destroy(group_preview.images[i]);
 }
 if(group_preview.job>=0&&job<0)window_preview_cancel();
 memcpy(group_preview.images,images,sizeof images);memcpy(group_preview.capture_status,statuses,sizeof statuses);
 group_preview.page_first=first;group_preview.page_count=count;group_preview.job=job;group_preview.presented=false;
}
static void group_capture_presented(int first,int count){
 if(group_preview.supported&&group_preview.page_first==first&&group_preview.page_count==count)group_preview.presented=true;
}
static int group_capture_step(int first,int count,bool may_start){
 if(first<0||first>=group_preview.count){first=-1;count=0;}
 else count=CLAMP(count,0,MIN(GROUP_CAPTURE_LIMIT,group_preview.count-first));
 if(!group_preview.supported)count=0;
 int changed=group_preview.page_first!=first||group_preview.page_count!=count;
 group_capture_page(first,count);
 if(window_preview_ready()){
   cairo_surface_t*image=window_preview_take();int slot=group_preview.job;group_preview.job=-1;
   if(slot>=0&&slot<count){group_preview.images[slot]=image;group_preview.capture_status[slot]=image?3:2;changed=1;}
   else if(image)cairo_surface_destroy(image);
 }
 while(may_start&&group_preview.presented&&group_preview.supported&&!window_preview_busy()&&group_preview.job<0){
   int slot=0;while(slot<count&&group_preview.capture_status[slot]!=0)slot++;if(slot>=count)break;
   if(window_preview_start(group_preview.addresses[first+slot])){group_preview.job=slot;group_preview.capture_status[slot]=1;}
   else group_preview.capture_status[slot]=2;
   changed=1;
 }
 return changed;
}
int32_t sangui_shm_group_step(uint64_t h,uint64_t popup,int32_t first,int32_t count,int32_t may_start){
 if(!sangui_shm_group_valid(h)||!popup)return 0;
 int changed=0;
 if(group_preview.supported&&!preview_capable(host(h))){group_preview.supported=false;changed=1;}
 return changed|group_capture_step(first,count,may_start!=0&&host(popup)->configured);
}
void sangui_shm_group_presented(uint64_t popup,int32_t first,int32_t count){
 if(popup&&host(popup)->configured)group_capture_presented(first,count);
}
int32_t sangui_shm_group_scroll_fixture(uint64_t h,int32_t axis){struct host*s=host(h);if(s->display||s->mode!=82)return -1;pointer_enter(s,NULL,0,s->surface,wl_fixed_from_int(120),wl_fixed_from_int(40));pointer_axis(s,NULL,0,WL_POINTER_AXIS_VERTICAL_SCROLL,wl_fixed_from_int(axis));return (int)lround(s->group_scroll);}
void sangui_shm_group_fixture_setup(void){taskbar_clear();ipc_preview_group();}
int32_t sangui_shm_group_fixture_dragged(uint64_t h){struct host*s=host(h);return s&&!s->display&&s->task_dragged;}
void sangui_shm_group_fixture_pointer(uint64_t h,int32_t kind,int32_t x,int32_t y){
 struct host*s=host(h);if(s->display)return;
 if(kind==0){for(int i=0;i<s->task_hit_count;i++){int j=taskbar_find(s->task_hits[i].key);if(j>=0&&taskbar_windows(j)>1){x=s->task_hits[i].x+s->task_hits[i].w/2;y=s->height/2;break;}}}
 if(kind==3){pointer_leave(s,NULL,0,NULL);return;}
 if(kind==0||kind==4){s->inside=true;pointer_motion(s,NULL,0,wl_fixed_from_int(x),wl_fixed_from_int(y));return;}
 if(kind==1||kind==2){s->inside=true;s->px=x;s->py=y;pointer_button(s,NULL,0,0,0x110,kind==1?WL_POINTER_BUTTON_STATE_PRESSED:WL_POINTER_BUTTON_STATE_RELEASED);}
}
void sangui_shm_hover_cancel(void){
 hover_result_token=hover_job_token=0;hover_result_tray=false;window_preview_cancel();if(hover_image)cairo_surface_destroy(hover_image);hover_image=NULL;
}
void sangui_shm_hover_reap(void){if(!group_preview.token&&!hover_job_token&&window_preview_ready()){cairo_surface_t*unused=window_preview_take();if(unused)cairo_surface_destroy(unused);}}
int32_t sangui_shm_hover_refresh(uint64_t h,uint64_t token){
 struct host*s=host(h);if(!token||token!=s->hover_serial||s->hover_tray||!s->hover_task[0]||preview_capable(s)||(!hover_image&&!hover_job_token))return 0;
 sangui_shm_hover_cancel();hover_result_token=token;return 1;
}
int32_t sangui_shm_hover_step(uint64_t h,uint64_t token){
 struct host*s=host(h);if(!token||token!=s->hover_serial||(!s->hover_task[0]&&!s->hover_tray))return -1;
 if(s->hover_tray){hover_result_tray=true;hover_result_token=token;return 1;}
 if(!preview_capable(s)){if(hover_job_token){window_preview_cancel();hover_job_token=0;}if(hover_image){cairo_surface_destroy(hover_image);hover_image=NULL;}hover_result_token=token;return 1;}
 if(hover_result_token==token)return 1;
 if(window_preview_busy()){
   if(!window_preview_ready())return 0;
   cairo_surface_t*image=window_preview_take();uint64_t old=hover_job_token;hover_job_token=0;
   if(old==token){hover_image=image;hover_result_token=token;return 1;}
   if(image)cairo_surface_destroy(image);
 }
 if(ipc_task_index(s->hover_address)>=0&&window_preview_start(s->hover_address)){hover_job_token=token;return 0;}
 hover_result_token=token;return 1;
}
int32_t sangui_shm_hover_height(void){return hover_result_tray?42:hover_image?216:72;}
int32_t sangui_shm_hover_width(uint64_t h){
 struct host*s=host(h);const char*name=NULL;int pad=58,min=300,size=13,bold=1;
 if(s->hover_tray){int i=tray_token_index(s->hover_tray_group,s->hover_tray);name=tray_group_name(s->hover_tray_group,i);pad=48;min=80;size=12;bold=0;}
 else {int i=taskbar_find(s->hover_task);if(i>=0)name=taskbar_title(i);}
 if(!name)return min;
 cairo_surface_t*image=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,1,1);cairo_t*cr=cairo_create(image);
 int width=CLAMP((int)ceil(ui_width(cr,name,size,bold))+pad,min,400);
 cairo_destroy(cr);cairo_surface_destroy(image);return width;
}
void sangui_shm_preview_hover_fixture(uint64_t h){
 struct host*s=host(h);if(taskbar_count()>0)snprintf(s->hover_task,sizeof s->hover_task,"%s",taskbar_key(0));
}

uint64_t sangui_shm_start_code_pop(uint64_t h){
 struct host*s=host(h);if(s->mode!=1||s->code_head==s->code_tail)return 0;
 uint64_t e=s->code_events[s->code_head];s->code_events[s->code_head]=0;s->code_head=(s->code_head+1)%32;return e;
}
int32_t sangui_shm_breaker_spawn(void){
 GError*err=NULL;char*path=g_file_read_link("/proc/self/exe",&err);
 if(!path){g_clear_error(&err);return -1;}
 char*argv[]={path,"--pulse-breaker",NULL};
 gboolean ok=g_spawn_async(NULL,argv,NULL,0,NULL,NULL,NULL,&err);
 g_free(path);g_clear_error(&err);return ok?0:-1;
}


// Native notification surface ABI. Blood owns all history and gesture decisions.
int32_t sangui_shm_notice_config(void){return cfg_notifications_enabled();}
int32_t sangui_shm_notice_bell_left(void){return cfg_notification_bell_left();}
void sangui_shm_notice_panel(int32_t status,int32_t unread,int32_t dnd){notice_panel_status=status;notice_panel_unread=unread;notice_panel_dnd=dnd;}
uint64_t sangui_shm_notice_surface(uint64_t parent,int32_t mode,int32_t w,int32_t height){
 if(mode!=80&&mode!=81)return 0;
 if(notice_surfaces[mode-80])return 0;
 struct host*p=host(parent);int left=0;
 if(mode==80&&p){w=MIN(w,p->width-12);int oh=output_height(p);if(oh>0)height=MIN(height,oh-p->height-2*cfg_notification_margin(0));if(w<220||height<180)return 0;int center=p->popup_x>=0?p->popup_x:p->width-w/2-6;left=CLAMP(center-w/2,6,MAX(6,p->width-w-6));}
 return open_layer(height,mode,p,left,w);
}
void sangui_shm_notice_hide(void){
 for(int i=0;i<2;i++){
   struct host*s=notice_surfaces[i];if(!s||!s->surface)continue;
   wl_surface_attach(s->surface,NULL,0,0);wl_surface_commit(s->surface);wl_display_flush(s->display);s->pending|=CLOSED;
 }
}
void sangui_shm_notice_frames(uint64_t h,int32_t active){struct host*s=host(h);if(s)s->notice_frames=active!=0;}
void sangui_shm_notice_clear_surface(uint64_t h){
 struct host*s=host(h);if(!s||!s->cr)return;
 s->opacity=0;s->notice_region_count=0;s->input_dirty=true;
 cairo_save(s->cr);cairo_set_operator(s->cr,CAIRO_OPERATOR_CLEAR);cairo_paint(s->cr);cairo_restore(s->cr);
}
void sangui_shm_notice_input_region(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t height){
 struct host*s=host(h);if(!s||s->notice_region_count>=3||w<=0||height<=0)return;
 // Wayland input region is clipped to the actual surface, so moving ghosts
 // and transparent gaps never intercept unrelated pointer clicks.
 int x2=MIN(s->width,x+w),y2=MIN(s->height,y+height);x=MAX(0,x);y=MAX(0,y);
 if(x2<=x||y2<=y)return;
 int i=s->notice_region_count++;s->notice_regions[i].x=x;s->notice_regions[i].y=y;s->notice_regions[i].w=x2-x;s->notice_regions[i].h=y2-y;
}
uint64_t sangui_shm_notice_pointer(uint64_t h,int32_t*out,uint64_t cap){
 struct host*s=host(h);if(!s||cap<3||s->notice_head==s->notice_tail)return 0;
 unsigned i=s->notice_head;s->notice_head=(i+1)%64;out[0]=s->notice_events[i].kind;out[1]=s->notice_events[i].x;out[2]=s->notice_events[i].y;return s->notice_events[i].time;
}

void sangui_shm_notice_round(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t ht,uint32_t color){struct host*s=host(h);if(s&&s->cr)ui_fill(s->cr,x,y,w,ht,8,color);}
void sangui_shm_notice_group(uint64_t h,int32_t begin,int32_t alpha){struct host*s=host(h);if(!s||!s->cr)return;if(begin)cairo_push_group(s->cr);else{cairo_pop_group_to_source(s->cr);cairo_paint_with_alpha(s->cr,CLAMP(alpha,0,100)/100.0);}}

/* Overview transport; Blood owns the cards, selection, and drag state. */
int32_t sangui_shm_overview_count(void){return ipc_overview_count();}
int32_t sangui_shm_overview_tasks(void){return ipc_task_count();}
int64_t sangui_shm_overview_id(int32_t i){return ipc_overview_id(i);}
int64_t sangui_shm_overview_workspace(int32_t i){return ipc_overview_task_workspace(i);}
int32_t sangui_shm_overview_visible(int32_t i){return ipc_overview_task_visible(i);}
int32_t sangui_shm_overview_active(int32_t i){return ipc_overview_active(i);}
uint64_t sangui_shm_overview_revision(void){return ipc_view_revision();}
void sangui_shm_overview_fixture(void){ipc_overview_fixture();}
int32_t sangui_shm_overview_text(int32_t i,int32_t field,uint8_t*out,uint64_t cap){
 const char*t=field==0?ipc_overview_monitor(i):field==1?ipc_task_title(i):field==2?ipc_task_class(i):ipc_task_address(i);
 char*clean=g_utf8_make_valid(t,-1);g_strdelimit(clean,"\r\n\t",' ');int n=home_raw(out,cap,clean);g_free(clean);return n;
}
void sangui_shm_overview_icon(uint64_t h,int32_t i,int32_t x,int32_t y,int32_t size){
 struct host*s=host(h);if(!s||!s->cr)return;
 if(!icon_class(s->cr,ipc_task_class(i),x,y,size))sangui_shm_group_window_mark(h,x,y,size,cfg_color(C_MUTED));
}
int32_t sangui_shm_overview_move(uint64_t h,const uint8_t*a,uint64_t n,int64_t source,int64_t target,uint64_t revision){
 struct host*s=host(h);if(!s||!s->display||s->mode!=85||!s->focused||n==0||n>=40||memchr(a,0,n)||revision>UINT32_MAX)return -1;
 char address[40];memcpy(address,a,n);address[n]=0;
 return ipc_overview_move(address,source,target,(unsigned)revision);
}
int32_t sangui_shm_overview_gate(void){
 for(int i=0;i<8&&g_main_context_pending(NULL);i++)g_main_context_iteration(NULL,FALSE);
 return sangui_shm_notice_privacy_unlocked();
}
int32_t sangui_shm_overview_capture(int32_t i,uint64_t revision){
 if(!ipc_overview_supported()||!sangui_shm_overview_gate())return 0;
 ipc_events();
 if(revision>UINT32_MAX||!ipc_overview_capture_valid(i,(unsigned)revision)||!sangui_shm_overview_gate())return 0;
 return window_preview_start(ipc_task_address(i));
}
int32_t sangui_shm_overview_capture_accept(int32_t i,uint64_t revision){
 return revision<=UINT32_MAX&&sangui_shm_overview_gate()&&
        ipc_overview_capture_valid(i,(unsigned)revision)&&sangui_shm_overview_gate();
}
int32_t sangui_shm_overview_capture_ready(void){return window_preview_ready();}
uint64_t sangui_shm_overview_capture_take(void){return (uint64_t)(uintptr_t)window_preview_take();}
void sangui_shm_overview_capture_stop(void){window_preview_shutdown();}

/* Only a mapped indicator on the exact selected output may launch the
 * opt-in recording child; destroying that indicator kills its owned child. */
static RecordingSources recording_sources;
static int recording_lockfd=-1;
int32_t sangui_shm_recording_lock(void){
 if(recording_lockfd>=0)return -1;
 const char*dir=getenv("XDG_RUNTIME_DIR");if(!dir||dir[0]!='/')return -1;
 int d=open(dir,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);struct stat st;
 if(d<0)return -1;
 if(fstat(d,&st)<0||st.st_uid!=getuid()||(st.st_mode&0077)){close(d);return -1;}
 int fd=openat(d,"sangui-recording.lock",O_RDWR|O_CREAT|O_NOFOLLOW|O_CLOEXEC,0600);close(d);
 if(fd<0)return -1;
 if(fstat(fd,&st)<0||!S_ISREG(st.st_mode)||st.st_uid!=getuid()||(st.st_mode&0077)||flock(fd,LOCK_EX|LOCK_NB)<0){close(fd);return -1;}
 recording_lockfd=fd;return 0;
}
void sangui_shm_recording_unlock(void){if(recording_lockfd>=0){close(recording_lockfd);recording_lockfd=-1;}}
int32_t sangui_shm_recording_available(void){return recorder_available();}
int32_t sangui_shm_recording_sources_load(void){return recording_sources_read(&recording_sources);}
void sangui_shm_recording_sources_fixture(void){
 const char*wire="[{\"name\":\"alsa_input.fixture\",\"description\":\"USB microphone\",\"monitor_source\":null},{\"name\":\"bluez_input.fixture\",\"description\":\"Bluetooth headset\",\"monitor_source\":null}]";
 recording_sources_parse(wire,strlen(wire),&recording_sources);
}
int32_t sangui_shm_recording_sources_count(void){return recording_sources.count;}
int32_t sangui_shm_recording_source(int32_t i,int32_t field,uint8_t*out,uint64_t cap){
 if(i<0||i>=recording_sources.count||!out)return 0;
 return home_raw(out,cap,field?recording_sources.rows[i].name:recording_sources.rows[i].label);
}
static bool recording_output_valid(const struct output*o){
 return o&&o->wl&&o->connector[0]&&o->logical_position_known&&o->logical_w>0&&o->logical_h>0;
}
static struct output*recording_output(struct host*s,int index){
 if(s)for(int i=0;i<OUTPUT_COUNT;i++)if(recording_output_valid(&s->outputs[i])&&index--==0)return &s->outputs[i];
 return NULL;
}
int32_t sangui_shm_recording_output_count(uint64_t h){
 struct host*s=host(h);int n=0;if(s)for(int i=0;i<OUTPUT_COUNT;i++)if(recording_output_valid(&s->outputs[i]))n++;return n;
}
int32_t sangui_shm_recording_output_name(uint64_t h,int32_t i,uint8_t*out,uint64_t cap){
 struct output*o=recording_output(host(h),i);return o&&out?home_raw(out,cap,o->connector):0;
}
uint64_t sangui_shm_recording_selector(void){return open_layer_for(410,170,NULL,0,540,0,NULL,false,0);}
uint64_t sangui_shm_recording_indicator(const uint8_t*name,uint64_t n){
 if(!name||!n||n>=128||memchr(name,0,n))return 0;
 char target[128];memcpy(target,name,n);target[n]=0;
 uint64_t h=open_layer_for(160,171,NULL,0,500,0,target,false,0);if(!h)return 0;
 struct host*s=host(h);snprintf(s->recording_target,sizeof s->recording_target,"%s",target);
 struct output*o=NULL;for(int i=0;i<OUTPUT_COUNT;i++)if(recording_output_valid(&s->outputs[i])&&!strcmp(s->outputs[i].connector,target)){o=&s->outputs[i];break;}
 if(!o){sangui_shm_close(h);return 0;}
 s->recording_target_token=o->connector_token;s->recording_bounds=(RecorderRect){o->logical_x,o->logical_y,o->logical_w,o->logical_h};
 s->recording_scale=o->scale;s->recording_transform=o->transform;s->recording_mode_w=o->mode_w;s->recording_mode_h=o->mode_h;
 return h;
}
static bool recording_output_same(struct host*s){
 if(!s||s->mode!=171||!s->display||!s->recording_surface_entered)return false;
 for(int i=0;i<OUTPUT_COUNT;i++){
   struct output*o=&s->outputs[i];if(!recording_output_valid(o)||strcmp(o->connector,s->recording_target)||o->connector_token!=s->recording_target_token)continue;
   RecorderRect b=s->recording_bounds;
   return o->entered&&o->logical_x==b.x&&o->logical_y==b.y&&o->logical_w==b.w&&o->logical_h==b.h&&
    o->scale==s->recording_scale&&o->transform==s->recording_transform&&o->mode_w==s->recording_mode_w&&o->mode_h==s->recording_mode_h;
 }
 return false;
}
int32_t sangui_shm_recording_ready(uint64_t h){
 struct host*s=host(h);return recording_output_same(s)&&s->recording_frame_at>0&&s->configured&&s->width>=280&&s->height>=150&&!(s->pending&CLOSED);
}
int32_t sangui_shm_recording_privacy(void){
 for(int i=0;i<8&&g_main_context_pending(NULL);i++)g_main_context_iteration(NULL,FALSE);
 return sangui_shm_notice_privacy_unlocked();
}
int32_t sangui_shm_recording_guard(uint64_t h){
 struct host*s=host(h);if(!sangui_shm_recording_ready(h)||!sangui_shm_recording_privacy())return 0;
 return recording_frame_fresh(s,millis());
}
int32_t sangui_shm_recording_arm(uint64_t h){
 struct host*s=host(h);if(!s||!sangui_shm_recording_guard(h)||s->recording_armed)return -1;
 if(s->recording_process){int state=recorder_poll(s->recording_process);if(state>0&&state!=RECORDER_SAVED)return -1;}
 if(++s->recording_arm_epoch==0)++s->recording_arm_epoch;
 s->recording_armed=true;s->recording_start_confirmed=false;return 0;
}
int32_t sangui_shm_recording_confirmed(uint64_t h){
 struct host*s=host(h);return s&&s->recording_armed&&s->recording_start_confirmed&&sangui_shm_recording_guard(h);
}
int32_t sangui_shm_recording_start(uint64_t h,int32_t fps,int32_t format,const uint8_t*source,uint64_t n){
 struct host*s=host(h);if(recording_lockfd<0||!s||!sangui_shm_recording_confirmed(h)||n>128||(n&&(!source||memchr(source,0,n))))return -1;
 char mic[129]={0};if(n)memcpy(mic,source,n);
 if(n){RecordingSources fresh;if(recording_sources_read(&fresh)<0||!recording_sources_has(&fresh,mic)){s->recording_armed=false;return -1;}}
 if(wl_display_roundtrip(s->display)<0||!sangui_shm_recording_confirmed(h)){s->recording_armed=false;return -1;}
 s->recording_armed=false;s->recording_start_confirmed=false;
 if(s->recording_process){int old=recorder_poll(s->recording_process);if(old>0&&old!=RECORDER_SAVED)return -1;recorder_close(s->recording_process);s->recording_process=NULL;if(recording_sessions)recording_sessions--;}
 const char*videos=g_get_user_special_dir(G_USER_DIRECTORY_VIDEOS);
 char*base=videos&&g_path_is_absolute(videos)?g_strdup(videos):g_build_filename(g_get_home_dir(),"Videos",NULL);
 char*dir=g_build_filename(base,"Sangui",NULL);g_free(base);
 if(g_mkdir_with_parents(dir,0700)<0){g_free(dir);return -1;}
 RecorderOptions options={.output=s->recording_target,.bounds=s->recording_bounds,.region=0,.fps=fps,.format=format,.mic=n>0,.mic_verified=n>0,.indicator=1,.unlocked=1,.source=mic};
 s->recording_process=recorder_start(dir,&options);g_free(dir);
 if(!s->recording_process)return -1;recording_sessions++;
 s->recording_started_at=millis();s->recording_heartbeat=true;return 0;
}
int32_t sangui_shm_recording_status(uint64_t h){
 struct host*s=host(h);if(!s||!s->recording_process)return RECORDER_FAILED;
 int state=recorder_poll(s->recording_process);
 s->recording_heartbeat=state==RECORDER_RUNNING||state==RECORDER_STOPPING||state==RECORDER_ABORTING;
 return state;
}
int32_t sangui_shm_recording_stop(uint64_t h){struct host*s=host(h);return s&&s->recording_process?recorder_stop(s->recording_process):-1;}
void sangui_shm_recording_abort(uint64_t h){struct host*s=host(h);if(s){s->recording_armed=false;s->recording_start_confirmed=false;if(s->recording_process)recorder_abort(s->recording_process);}}
int32_t sangui_shm_recording_save(uint64_t h,uint8_t*out,uint64_t cap){
 struct host*s=host(h);if(!s||!s->recording_process||!out||cap>4096||!sangui_shm_recording_guard(h))return -1;
 char path[4096];if(recorder_save(s->recording_process,path,MIN(cap,sizeof path))<0)return -1;
 return home_raw(out,cap,path);
}
void sangui_shm_cc_arc(uint64_t h,int32_t x,int32_t y,int32_t radius,int32_t from,int32_t to,int32_t width,uint32_t color){
 struct host*s=host(h);if(!s||!s->cr||radius<1||radius>64||width<1||width>12||from< -360||to>360||to<from)return;
 cairo_t*c=s->cr;cairo_save(c);cairo_set_source_rgb(c,((color>>16)&255)/255.,((color>>8)&255)/255.,(color&255)/255.);
 cairo_set_line_width(c,width);cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);cairo_new_sub_path(c);cairo_arc(c,x,y,radius,from*0.017453292519943295,to*0.017453292519943295);cairo_stroke(c);cairo_restore(c);
}
