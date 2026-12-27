#define _GNU_SOURCE
#include <cairo/cairo.h>
#include <wayland-client.h>
#include "wlr-layer-shell-unstable-v1-client-protocol.h"
#include "xdg-shell-client-protocol.h"
#include "focus_grab.h"
#include <errno.h>
#include <math.h>
#include <time.h>
#include <xkbcommon/xkbcommon.h>
#include <gio/gio.h>
#include <gio/gdesktopappinfo.h>
#include "ipc.h"
#include "control.h"
#include "config.h"
#include "icons.h"
#include "tray.h"
#include "screenshot.h"
#include "editor.h"
#include "ui.h"
#include "search.h"
#include "taskbar.h"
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
#include <unistd.h>

/* The protocol and pixel operations live here; Blood owns the panel model,
 * layout, colors, button hit-testing, clock and event loop. No GPU runtime. */
enum { CLOSED = 1, REDRAW = 2, CLICK = 4, KEY = 8, BUFFER_COUNT = 2, OUTPUT_COUNT = 16, TRAY_SLOT=26, TRAY_CELL=32, TRAY_PAD=8 };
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
    uint32_t name;
    int scale;
    bool entered;
};
struct host {
    struct wl_display *display;
    struct wl_registry *registry;
    struct wl_compositor *compositor;
    struct wl_shm *shm;
    struct zwlr_layer_shell_v1 *layer_shell;
    struct zwlr_layer_surface_v1 *layer;
    struct xdg_wm_base *wm;
    struct xdg_surface *xdg;
    struct xdg_toplevel *toplevel;
    struct wl_proxy *focus_manager,*focus_grab;
    int next_width,next_height,requested_w,requested_h;
    struct wl_surface *surface;
    struct wl_seat *seat;
    struct wl_pointer *pointer;
    struct wl_keyboard *keyboard;
    struct xkb_context *xkb;
    struct xkb_keymap *keymap;
    struct xkb_state *keys;
    bool menu;
    int mode;
    int keycode;
    char query[256];
    GList *apps;
    GAppInfo *results[512],*candidates[2048];
    int candidate_count;
    char *folders[32];
    int folder_count;
    char folder[128];
    int offset;
    int module_x[32],module_w[32],module_id[32],module_count;
    struct task_hit {int x,w;char key[TASKBAR_KEY];} task_hits[TASKBAR_LIMIT];
    int task_hit_count;
    char pressed_task[TASKBAR_KEY],context_task[TASKBAR_KEY],context_address[40],context_id[256];
    char hover_task[TASKBAR_KEY],hover_address[40],hover_block[TASKBAR_KEY];
    uint64_t hover_serial,hover_tray,hover_tray_block;
    int hover_task_x;
    bool task_dragged,pointer_pressed,tray_dragged,tray_keyboard;
    uint64_t pressed_tray;
    struct host *popup_parent;
    int popup_left;
    int app_context,context_x,context_y,context_selection,edit_field;
    bool focused,caret_on,editor_entry_active,entry_focus,preview_caret_explicit;
    uint64_t caret_deadline;
    unsigned cursor[2],anchor[2];
    struct edit_packet {uint64_t code;uint8_t text[16];} edit_queue[64];
    unsigned edit_head,edit_tail;
    int input_field,input_x,input_y,input_w,input_h,input_size,input_shift,input_start;
    bool input_mono;
    char input_cache[256];
    int input_n,input_offsets[256];double input_advances[256];

    char edit_value[256];
    int settings_tab,settings_scroll,tray_scroll[2],tray_menu_offset;
    struct widget_hit {int id,z,x,y,w,h;} widget_hits[32];
    int widget_hits_count,widget_selected,pressed_widget,widget_zone,widget_scroll[3],widget_library_scroll;
    bool widget_dragged;

    bool screenshot_copy;
    int result_count, selected;
    uint32_t seat_name;
    struct output outputs[OUTPUT_COUNT];
    struct buffer buffers[BUFFER_COUNT];
    struct buffer *drawing, *shown;
    cairo_t *cr;
    cairo_path_t *material_path;
    int material_w,material_h,material_radius,material_inset;
    bool input_dirty;
    int width, height, scale, shown_scale, bar_height, opacity,opaque_w,opaque_h;
    int px, py, click_x, click_y, click_button, hover_zone, press_x, press_y, popup_x;
    bool filter_valid;unsigned filter_revision;
    int last_selected;uint64_t animation_start;
    struct wl_callback *frame_callback;
    bool animating;
    char filtered_query[256],filtered_folder[128];
    char notice[192];
    unsigned pending;
    uint64_t editor_events[1024]; unsigned editor_head,editor_tail; bool editor_down;
    // Only focused Start records abstract code symbols, never typed text.
    uint64_t code_events[32]; unsigned code_head,code_tail;
    bool code_down[256];
    bool configured, waiting, inside;
};
static unsigned config_revision;static cairo_surface_t*hover_image;static uint64_t hover_job_token,hover_result_token;static bool hover_result_tray,export_requested;static int export_status;
static struct host *host(uint64_t h) { return (struct host *)(uintptr_t)h; }
static uint64_t millis(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (uint64_t)t.tv_sec*1000+t.tv_nsec/1000000;}
static void transition(struct host*s){if(s->display&&cfg_motion()){s->animation_start=millis();s->animating=true;}}
static double motion_progress(struct host*s){if(!s->animating)return 1;double t=(millis()-s->animation_start)/140.0;if(t>=1)return 1;double v=1-t;return 1-v*v*v;}
static uint32_t blend(uint32_t a,uint32_t b,double t){uint32_t c=0;for(int j=0;j<24;j+=8)c|=((uint32_t)((a>>j&255)*(1-t)+(b>>j&255)*t))<<j;return c;}
static void frame_done(void*d,struct wl_callback*cb,uint32_t time){
 (void)time;struct host*s=d;wl_callback_destroy(cb);s->frame_callback=NULL;
 if(s->animating){if(motion_progress(s)>=1)s->animating=false;s->pending|=REDRAW;}
}
static const struct wl_callback_listener frame_listener={.done=frame_done};
static void recompute_scale(struct host *s) {
    int scale = 1;
    for (int i = 0; i < OUTPUT_COUNT; ++i)
        if (s->outputs[i].entered && s->outputs[i].scale > scale) scale = s->outputs[i].scale;
    if (s->scale != scale) { s->scale = scale; s->pending |= REDRAW; }
}
static void output_geometry(void *d, struct wl_output *o, int32_t x, int32_t y, int32_t pw, int32_t ph, int32_t sp, const char *make, const char *model, int32_t transform) {
    (void)d; (void)o; (void)x; (void)y; (void)pw; (void)ph; (void)sp; (void)make; (void)model; (void)transform;
}
static void output_mode(void *d, struct wl_output *o, uint32_t flags, int32_t w, int32_t h, int32_t refresh) { (void)d; (void)o; (void)flags; (void)w; (void)h; (void)refresh; }
static void output_done(void *d, struct wl_output *o) { (void)o; recompute_scale(((struct output *)d)->owner); }
static void output_scale(void *d, struct wl_output *o, int32_t scale) {
    (void)o;
    struct output *out = d;
    out->scale = scale > 0 && scale <= 8 ? scale : 1;
    recompute_scale(out->owner);
}
static const struct wl_output_listener output_listener = { .geometry = output_geometry, .mode = output_mode, .done = output_done, .scale = output_scale };
static void surface_output(struct host *s, struct wl_output *wl, bool entered) {
    for (int i = 0; i < OUTPUT_COUNT; ++i)
        if (s->outputs[i].wl == wl) s->outputs[i].entered = entered;
    recompute_scale(s);
}
static void surface_enter(void *d, struct wl_surface *wl, struct wl_output *o) { (void)wl; surface_output(d, o, true); }
static void surface_leave(void *d, struct wl_surface *wl, struct wl_output *o) { (void)wl; surface_output(d, o, false); }
static const struct wl_surface_listener surface_listener = { .enter = surface_enter, .leave = surface_leave };
static void configure(void *d, struct zwlr_layer_surface_v1 *layer, uint32_t serial, uint32_t w, uint32_t h) {
    struct host *s = d;
    zwlr_layer_surface_v1_ack_configure(layer, serial);
    /* Compositor chooses width when both horizontal edges are anchored. */
    if(!w&&s->requested_w>0)w=s->requested_w;
    if (w == 0 || w > 16384 || h > (s->mode==7||s->mode==9?16384:1024)) { s->pending |= CLOSED; return; }
    int height=h?(int)h:s->bar_height;
    bool changed=!s->configured||s->width!=(int)w||s->height!=height;
    s->width=(int)w;s->height=height;
    if(!s->configured&&s->menu&&s->mode!=7)transition(s);
    s->configured=true;
    if(changed)s->pending|=REDRAW;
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
 if(!s->configured||s->width!=s->next_width||s->height!=s->next_height){s->width=s->next_width;s->height=s->next_height;s->configured=true;s->pending|=REDRAW;}
}
static const struct xdg_surface_listener xdg_listener={.configure=xdg_configure};
static void grab_cleared(void*d,struct wl_proxy*g){(void)g;((struct host*)d)->pending|=CLOSED;}
static int task_hit_at(struct host*s,int x){
 for(int i=0;i<s->task_hit_count;i++)if(x>=s->task_hits[i].x&&x<s->task_hits[i].x+s->task_hits[i].w)return i;return -1;
}
static int settings_origin(struct host*s){return s->width>=780?180+(s->width-780)/2:(s->width-600)/2;}
static int settings_rows(struct host*s){int n=(s->height-164-56)/40;return n<1?1:n>16?16:n;}
static int wallpaper_preview_height(struct host*s){int h=s->height-456;return h<130?130:h>224?224:h;}
static int settings_total(struct host*s){
 return s->settings_tab==0?10+cfg_plugin_count():s->settings_tab==1?cfg_theme_count():s->settings_tab==2?8:s->settings_tab==3?3:s->settings_tab==4?1:s->settings_tab==5?cfg_plugin_count():s->settings_tab==6?6:5;
}
static int widget_hit_at(struct host*s,int x,int y){
 for(int i=0;i<s->widget_hits_count;i++){struct widget_hit*r=&s->widget_hits[i];if(x>=r->x&&x<r->x+r->w&&y>=r->y&&y<r->y+r->h)return i;}return -1;
}
static int widget_zone_at(struct host*s,int x,int y){x-=settings_origin(s);return y>=140&&y<264&&x>=20&&x<584?(x-20)/188:-1;}
static int tray_panel_slot(struct host*s,int x,int y){
 if(y<0||y>=s->height)return -1;
 for(int i=0;i<s->module_count;i++)if(s->module_id[i]==M_TRAY&&x>=s->module_x[i]&&x<s->module_x[i]+s->module_w[i])
  return (x-s->module_x[i])/TRAY_SLOT;
 return -1;
}
static int overflow_cols(struct host*s){int n=(s->width-2*TRAY_PAD)/TRAY_CELL;return n>0?n:1;}
static int overflow_slot(struct host*s,int x,int y){
 int cols=overflow_cols(s),rows=(s->height-2*TRAY_PAD-18)/TRAY_CELL;
 if(x<TRAY_PAD||x>=TRAY_PAD+cols*TRAY_CELL||y<TRAY_PAD||y>=TRAY_PAD+rows*TRAY_CELL)return -1;
 return s->tray_scroll[1]+(y-TRAY_PAD)/TRAY_CELL*cols+(x-TRAY_PAD)/TRAY_CELL;
}
static int tray_menu_row_height(int i){return tray_menu_separator(i)?8:26;}
static int tray_menu_pick(struct host*s,int x,int y){
 if(x<6||x>=s->width-6||y<6||y>=s->height-6)return -1;
 int n=tray_menu_count(),yy=6;
 for(int i=s->tray_menu_offset;i<n&&i<s->tray_menu_offset+12;i++){
   int h=tray_menu_row_height(i);if(y>=yy&&y<yy+h)return tray_menu_separator(i)||!tray_menu_enabled(i)?-1:i;
   yy+=h;
 }return -1;
}
static int zone(struct host*s,int x,int y){
 if(!s->inside)return -1;
 if(s->app_context==1){if(x>=s->context_x&&x<s->context_x+236&&y>=s->context_y+36&&y<s->context_y+180)return 900+(y-s->context_y-36)/36;return -1;}
 if(s->app_context==2){if(x>=s->context_x&&x<s->context_x+320&&y>=s->context_y&&y<s->context_y+248)return 920+(y-s->context_y)/40;return -1;}
 if(s->mode==1){
   if(x>=s->width-126&&y>=20&&y<54)return 90;
   if(x>=16&&x<604&&y>=146&&y<562&&(x-16)%147<140&&(y-146)%104<96)return 100+(y-146)/104*4+(x-16)/147;
 }else if(s->mode==2){
   if(x>=16&&x<424&&y>=146&&y<461)return 200+(y-146)/35;
 }else if(s->mode==3){
   if(s->width>=780&&x>=12&&x<172&&y>=84&&y<436)return 300+(y-84)/44;
   if(x>=s->width-44&&y>=8&&y<44)return 310;
   if(s->settings_tab==0){int i=widget_hit_at(s,x,y);if(i>=0)return 10000+i;}
   x-=settings_origin(s);
   if(s->width<780&&y>=70&&y<106&&x>=20&&x<584)return 300+(x-20)/70;
   if(y>=164&&y<164+settings_rows(s)*40)return 320+(y-164)/40*4+(x<85?0:x>=510?3:x>=440?2:1);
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
      if(id==M_SPACER||id==M_CLOCK)return -1;
      return 1000+i*128+j;
   }
 }
 return -1;
}
static void hover_update(struct host*s){
 int next=zone(s,s->px,s->py);if(next!=s->hover_zone){
   s->hover_zone=next;
   if(s->app_context==1&&next>=900&&next<904){s->context_selection=next-900;s->pending|=REDRAW;return;}
   if(s->mode==4&&next>=400&&next<432){s->selected=next-400;}
   if(s->mode==6&&next>=600&&next<632){s->selected=next-600;s->tray_keyboard=false;}
   if(s->mode==1&&next>=100&&next<116){int pick=s->offset+next-100;if(pick<s->result_count+s->folder_count){s->last_selected=s->selected;s->selected=pick;}}
   if(s->mode==2&&s->query[0]!='>'&&next>=200&&next<209){int pick=s->offset+next-200;if(pick<s->result_count){s->last_selected=s->selected;s->selected=pick;}}
   transition(s);s->pending|=REDRAW;
 }
}
static bool hover(struct host*s,int x,int y,int w,int h){return s->inside&&s->px>=x&&s->px<x+w&&s->py>=y&&s->py<y+h;}
static void editor_event(struct host*s,unsigned kind){
 unsigned next=(s->editor_tail+1)%1024;
 if(next==s->editor_head){s->pending|=CLOSED;return;}
 s->editor_events[s->editor_tail]=((uint64_t)kind<<32)|((uint64_t)(uint16_t)s->px<<16)|(uint16_t)s->py;
 s->editor_tail=next;s->pending|=REDRAW;
}
static void start_code_event(struct host*s,unsigned code,bool eligible){
    unsigned next=(s->code_tail+1)%32;
    if(next==s->code_head){s->code_head=s->code_tail=0;code=0;eligible=false;next=1;}
    s->code_events[s->code_tail]=(millis()<<8)|(eligible?128:0)|code;
    s->code_tail=next;s->pending|=REDRAW;
}
static bool input_click(struct host*s,int x,int y);
static void pointer_enter(void *d, struct wl_pointer *p, uint32_t serial, struct wl_surface *surface, wl_fixed_t x, wl_fixed_t y) {
    (void)p; (void)serial;
    struct host *s = d;
    s->inside = surface == s->surface;
    s->px = wl_fixed_to_int(x); s->py = wl_fixed_to_int(y);hover_update(s);
}
static void pointer_leave(void *d, struct wl_pointer *p, uint32_t serial, struct wl_surface *surface) { (void)p; (void)serial; (void)surface; struct host*s=d;s->inside=false;hover_update(s); }
static void pointer_motion(void *d, struct wl_pointer *p, uint32_t t, wl_fixed_t x, wl_fixed_t y) {
    (void)p; (void)t;
    struct host *s = d;
    s->px = wl_fixed_to_int(x); s->py = wl_fixed_to_int(y);
    if(s->mode==70){editor_event(s,27);return;}
    if(s->mode==7){if(s->editor_down)editor_event(s,2);return;}
    if(s->mode==3&&s->settings_tab==0&&(s->pressed_widget||s->widget_zone>=0)&&(abs(s->px-s->press_x)>6||abs(s->py-s->press_y)>6)){s->widget_dragged=true;s->pending|=REDRAW;}
    if(s->pressed_task[0]&&(abs(s->px-s->press_x)>8||abs(s->py-s->press_y)>8)){s->task_dragged=true;s->pending|=REDRAW;}
    if(s->pressed_tray&&(abs(s->px-s->press_x)>6||abs(s->py-s->press_y)>6)){s->tray_dragged=true;s->pending|=REDRAW;}
    hover_update(s);
}
static void pointer_button(void *d, struct wl_pointer *p, uint32_t serial, uint32_t t, uint32_t button, uint32_t state) {
    (void)p; (void)serial; (void)t;
    struct host *s = d;
    if(s->mode==70){if(s->inside&&button==0x110&&state==WL_POINTER_BUTTON_STATE_PRESSED)editor_event(s,26);return;}
    if(s->mode==1&&state==WL_POINTER_BUTTON_STATE_PRESSED)start_code_event(s,0,false);
    if(s->mode==7){if(button==0x110){if(s->editor_entry_active&&input_click(s,s->px,s->py))return;s->editor_down=state==WL_POINTER_BUTTON_STATE_PRESSED;editor_event(s,s->editor_down?1:3);}return;}
    if(button==0x110)s->pointer_pressed=state==WL_POINTER_BUTTON_STATE_PRESSED;
    if(!s->menu&&s->mode==0&&s->inside&&state==WL_POINTER_BUTTON_STATE_PRESSED){
      int hover=task_hit_at(s,s->px);if(hover>=0)snprintf(s->hover_block,sizeof s->hover_block,"%s",s->task_hits[hover].key);
    }
    if(s->inside&&button==0x110&&state==WL_POINTER_BUTTON_STATE_PRESSED){
      if(s->toplevel&&s->seat){
        uint32_t edge=0;if(s->px<6)edge|=4;else if(s->px>=s->width-6)edge|=8;if(s->py<6)edge|=1;else if(s->py>=s->height-6)edge|=2;
        if(edge){xdg_toplevel_resize(s->toplevel,s->seat,serial,edge);return;}
        if(s->py<44&&s->px<s->width-44){xdg_toplevel_move(s->toplevel,s->seat,serial);return;}
      }
      s->press_x=s->px;s->press_y=s->py;s->pressed_task[0]=0;s->task_dragged=false;s->pressed_tray=0;s->tray_dragged=false;s->pressed_widget=0;s->widget_dragged=false;s->widget_zone=-1;
      if(s->mode==3&&s->settings_tab==0){int pick=widget_hit_at(s,s->px,s->py);if(pick>=0){s->pressed_widget=s->widget_hits[pick].id;s->widget_zone=s->widget_hits[pick].z;}else if(s->py>=140&&s->py<164)s->widget_zone=widget_zone_at(s,s->px,s->py);}
      if(s->mode==0){s->pressed_tray=tray_token(0,tray_panel_slot(s,s->px,s->py));s->hover_tray_block=s->pressed_tray;}
      else if(s->mode==6)s->pressed_tray=tray_token(1,overflow_slot(s,s->px,s->py));
      int i=task_hit_at(s,s->px);if(!s->menu&&i>=0)snprintf(s->pressed_task,sizeof s->pressed_task,"%s",s->task_hits[i].key);
    }
    if(!s->inside&&button==0x110&&state==WL_POINTER_BUTTON_STATE_RELEASED)s->pressed_task[0]=0;
    if(s->inside&&button==0x110&&state==WL_POINTER_BUTTON_STATE_RELEASED&&input_click(s,s->px,s->py))return;
    if ((s->inside||(button==0x110&&(s->pressed_tray||s->pressed_widget||(s->mode==3&&s->widget_zone>=0)))) && (button>=0x110&&button<=0x112) && state == WL_POINTER_BUTTON_STATE_RELEASED) {
        s->click_x = s->px; s->click_y = s->py; s->click_button=button; s->pending |= CLICK;
    }
}
static void pointer_axis(void *d, struct wl_pointer *p, uint32_t t, uint32_t axis, wl_fixed_t value) {
 (void)p;(void)t;struct host*s=d;
 if(s->mode==3&&s->settings_tab==0&&axis==WL_POINTER_AXIS_VERTICAL_SCROLL){
   int z=widget_zone_at(s,s->px,s->py),delta=value>0?3:-3;
   if(z>=0){int n=0;for(int i=0;i<cfg_nmodules();i++)if(cfg_zone(cfg_module(i))==z)n++;s->widget_scroll[z]=CLAMP(s->widget_scroll[z]+delta,0,MAX(0,((n+2)/3-2)*3));}
   else if(s->py>=300&&s->py<418)s->widget_library_scroll=CLAMP(s->widget_library_scroll+(value>0?5:-5),0,MAX(0,((10+cfg_plugin_count()+4)/5-2)*5));
   s->pending|=REDRAW;return;
 }
 if(s->mode==3&&axis==WL_POINTER_AXIS_VERTICAL_SCROLL){
   int max=settings_total(s)-settings_rows(s);if(max<0)max=0;s->settings_scroll+=(value>0?1:-1);if(s->settings_scroll<0)s->settings_scroll=0;if(s->settings_scroll>max)s->settings_scroll=max;s->pending|=REDRAW;
 }
 if(s->mode==4&&axis==WL_POINTER_AXIS_VERTICAL_SCROLL){s->tray_menu_offset=CLAMP(s->tray_menu_offset+(value>0?1:-1),0,MAX(0,tray_menu_count()-12));s->pending|=REDRAW;}
 if(s->mode==6&&axis==WL_POINTER_AXIS_VERTICAL_SCROLL&&!s->pressed_tray){int cols=overflow_cols(s),rows=(s->height-2*TRAY_PAD-18)/TRAY_CELL,max=((tray_group_count(1)+cols-1)/cols-rows)*cols;if(max<0)max=0;s->tray_scroll[1]+=(value>0?cols:-cols);if(s->tray_scroll[1]<0)s->tray_scroll[1]=0;if(s->tray_scroll[1]>max)s->tray_scroll[1]=max;s->pending|=REDRAW;}
}
static const struct wl_pointer_listener pointer_listener = { .enter = pointer_enter, .leave = pointer_leave, .motion = pointer_motion, .button = pointer_button, .axis = pointer_axis };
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
 bool text=(s->mode==1||s->mode==2)&&(s->app_context==2||(s->app_context==0&&s->entry_focus));
 int field=s->app_context==2;
 return s->focused&&(text||(s->mode==7&&s->editor_entry_active))&&s->cursor[field]==s->anchor[field];
}
static void caret_reset(struct host*s){s->caret_on=true;s->caret_deadline=millis()+500;s->pending|=REDRAW;}
static int caret_timeout(struct host*s,int timeout){
 if(!caret_eligible(s)||!cfg_motion())return timeout;
 uint64_t now=millis();int delay=s->caret_deadline>now?(int)(s->caret_deadline-now):0;return timeout<0||delay<timeout?delay:timeout;
}
static void caret_tick(struct host*s){
 if(!caret_eligible(s))return;uint64_t now=millis();
 if(!cfg_motion()){if(!s->caret_on){s->caret_on=true;s->pending|=REDRAW;}return;}
 if(now>=s->caret_deadline){uint64_t n=(now-s->caret_deadline)/500+1;if(n%2)s->caret_on=!s->caret_on;s->caret_deadline+=500*n;s->pending|=REDRAW;}
}
static char* input_value(struct host*s,int field){return field?s->edit_value:s->query;}
static void queue_edit(struct host*s,int field,int action,bool extend,int point,const char*utf,int len){
 unsigned next=(s->edit_tail+1)%64;if(next==s->edit_head)return;
 struct edit_packet*e=&s->edit_queue[s->edit_tail];e->code=(uint64_t)action|((uint64_t)field<<8)|((uint64_t)extend<<9)|((uint64_t)len<<16)|((uint64_t)point<<24);
 if(len>0)memcpy(e->text,utf,len);s->edit_tail=next;s->pending|=REDRAW;
}
static bool text_key(struct host*s,int field,xkb_keysym_t sym,uint32_t key,bool ctrl,bool shift){
 if(xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_ALT,XKB_STATE_MODS_EFFECTIVE)>0||xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_LOGO,XKB_STATE_MODS_EFFECTIVE)>0)return false;
 int action=0;
 if(ctrl&&(sym==XKB_KEY_a||sym==XKB_KEY_A||sym==XKB_KEY_Cyrillic_ef||sym==XKB_KEY_Cyrillic_EF))action=8;
 else if(sym==XKB_KEY_BackSpace)action=ctrl?3:2;
 else if(sym==XKB_KEY_Left)action=ctrl?11:4;
 else if(sym==XKB_KEY_Right)action=ctrl?12:5;
 else if(sym==XKB_KEY_Home)action=6;
 else if(sym==XKB_KEY_End)action=7;
 else if(sym==XKB_KEY_Delete&&!ctrl)action=9;
 if(action){queue_edit(s,field,action,shift,0,NULL,0);return true;}
 if(ctrl||sym==XKB_KEY_Return||sym==XKB_KEY_KP_Enter||sym==XKB_KEY_Tab||sym==XKB_KEY_Up||sym==XKB_KEY_Down||sym==XKB_KEY_Escape)return false;
 char utf[16];int len=xkb_state_key_get_utf8(s->keys,key+8,utf,sizeof utf);
 if(len>0&&len<(int)sizeof utf&&g_utf8_validate(utf,len,NULL)&&!g_unichar_iscntrl(g_utf8_get_char(utf))){queue_edit(s,field,1,false,0,utf,len);return true;}
 return false;
}
static void key_enter(void*d,struct wl_keyboard*k,uint32_t serial,struct wl_surface*surf,struct wl_array*keys){(void)k;(void)serial;(void)surf;(void)keys;struct host*s=d;s->focused=true;if(s->mode==1||s->mode==70)memset(s->code_down,0,sizeof s->code_down);if(s->mode==1)start_code_event(s,0,false);caret_reset(s);}
static void key_leave(void*d,struct wl_keyboard*k,uint32_t serial,struct wl_surface*surf){(void)k;(void)serial;(void)surf;struct host*s=d;s->focused=false;s->pending|=REDRAW;if(s->mode==70)editor_event(s,25);else if(s->menu&&s->mode!=3)s->pending|=CLOSED;}
static void key_event(void*d,struct wl_keyboard*k,uint32_t serial,uint32_t time,uint32_t key,uint32_t state){
 (void)k;(void)serial;(void)time;struct host*s=d;
 if(!s->menu||!s->keys)return;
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
 s->keycode=0;s->notice[0]=0;
 bool ctrl=xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_CTRL,XKB_STATE_MODS_EFFECTIVE)>0;
 bool shift=xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_SHIFT,XKB_STATE_MODS_EFFECTIVE)>0;
 if(s->mode==1&&!repeat&&s->focused){
   bool plain=!ctrl&&!shift&&xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_ALT,XKB_STATE_MODS_EFFECTIVE)<=0&&xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_LOGO,XKB_STATE_MODS_EFFECTIVE)<=0;
   unsigned code=0;
   if(plain&&!s->app_context&&!s->folder[0]){
     if(sym==XKB_KEY_Up)code=1;
     else if(sym==XKB_KEY_Down)code=2;
     else if(sym==XKB_KEY_Left)code=3;
     else if(sym==XKB_KEY_Right)code=4;
     else if(sym==XKB_KEY_b||sym==XKB_KEY_Cyrillic_i)code=5;
     else if(sym==XKB_KEY_a||sym==XKB_KEY_Cyrillic_ef)code=6;
   }
   start_code_event(s,code,!s->query[0]&&!s->app_context&&!s->folder[0]);
 }
 if(s->mode==7){
   if(sym==XKB_KEY_Escape){s->pending|=CLOSED;return;}
   if(sym==XKB_KEY_Return||sym==XKB_KEY_KP_Enter){editor_event(s,4);return;}
   if(s->editor_entry_active)text_key(s,0,sym,key,ctrl,shift);return;
 }
 if(s->app_context){
   if(sym==XKB_KEY_Escape){s->app_context=s->app_context==2?1:0;caret_reset(s);return;}
   if(s->app_context==2){if(sym==XKB_KEY_Return||sym==XKB_KEY_KP_Enter){s->keycode=1;s->pending|=KEY|REDRAW;}else text_key(s,1,sym,key,ctrl,shift);return;}
   if(sym==XKB_KEY_Return||sym==XKB_KEY_KP_Enter)s->keycode=1;else if(sym==XKB_KEY_Up)s->keycode=2;else if(sym==XKB_KEY_Down)s->keycode=3;else return;
   s->pending|=KEY|REDRAW;return;
 }
 if(s->mode==3&&(sym==XKB_KEY_Page_Up||sym==XKB_KEY_Page_Down)){
   int rows=settings_rows(s),max=settings_total(s)-rows;if(max<0)max=0;s->settings_scroll+=sym==XKB_KEY_Page_Up?-rows:rows;
   s->settings_scroll=CLAMP(s->settings_scroll,0,max);s->pending|=REDRAW;return;
 }
 if(sym==XKB_KEY_Escape){if(s->mode==4&&!tray_menu_back()){s->selected=0;s->tray_menu_offset=0;s->pending|=REDRAW|KEY;return;}if(s->folder[0]){s->folder[0]=0;s->selected=0;s->pending|=REDRAW;return;}s->pending|=CLOSED;return;}
 bool search=s->mode==1||s->mode==2;
 if(search&&!(ctrl||xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_ALT,XKB_STATE_MODS_EFFECTIVE)||xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_LOGO,XKB_STATE_MODS_EFFECTIVE))){
   if(s->entry_focus&&(sym==XKB_KEY_Down||sym==XKB_KEY_Up)){s->entry_focus=false;s->pending|=REDRAW;return;}
   if(!s->entry_focus&&sym==XKB_KEY_Up&&s->selected==0){s->entry_focus=true;caret_reset(s);return;}
 }
 if(search&&(s->entry_focus||!(sym==XKB_KEY_Left||sym==XKB_KEY_Right))&&text_key(s,0,sym,key,ctrl,shift)){s->entry_focus=true;return;}
 if(ctrl||xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_ALT,XKB_STATE_MODS_EFFECTIVE)||xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_LOGO,XKB_STATE_MODS_EFFECTIVE))return;
 if(sym==XKB_KEY_Return||sym==XKB_KEY_KP_Enter)s->keycode=1;
 else if(sym==XKB_KEY_Up)s->keycode=2;
 else if(sym==XKB_KEY_Down)s->keycode=3;
 else if(sym==XKB_KEY_Left)s->keycode=4;
 else if(sym==XKB_KEY_Right)s->keycode=5;
 else if(sym==XKB_KEY_Tab)s->keycode=6;
 else if(sym==XKB_KEY_space&&(s->mode==5||s->mode==6))s->keycode=7;
 else return;
 s->pending|=KEY|REDRAW;
}
static void mods(void*d,struct wl_keyboard*k,uint32_t serial,uint32_t dep,uint32_t lat,uint32_t lock,uint32_t group){(void)k;(void)serial;struct host*s=d;if(s->keys)xkb_state_update_mask(s->keys,dep,lat,lock,0,0,group);}
static const struct wl_keyboard_listener keyboard_listener={.keymap=keymap,.enter=key_enter,.leave=key_leave,.key=key_event,.modifiers=mods};
static void seat_caps(void *d, struct wl_seat *seat, uint32_t caps) {
    struct host *s = d;
    if(s->mode==9||s->mode==10)return;
    if(s->menu && (caps&WL_SEAT_CAPABILITY_KEYBOARD) && !s->keyboard){s->keyboard=wl_seat_get_keyboard(seat);if(s->keyboard)wl_keyboard_add_listener(s->keyboard,&keyboard_listener,s);}
    if(!(caps&WL_SEAT_CAPABILITY_KEYBOARD) && s->keyboard){wl_keyboard_destroy(s->keyboard);s->keyboard=NULL;}
    if ((caps & WL_SEAT_CAPABILITY_POINTER) && !s->pointer) {
        s->pointer = wl_seat_get_pointer(seat);
        if (s->pointer) wl_pointer_add_listener(s->pointer, &pointer_listener, s);
    } else if (!(caps & WL_SEAT_CAPABILITY_POINTER) && s->pointer) {
        wl_pointer_destroy(s->pointer); s->pointer = NULL; s->inside = false;
    }
}
static const struct wl_seat_listener seat_listener = { .capabilities = seat_caps };
static void shm_format(void *d, struct wl_shm *shm, uint32_t format) { (void)d; (void)shm; (void)format; }
static const struct wl_shm_listener shm_listener = { .format = shm_format };
static void global(void *d, struct wl_registry *reg, uint32_t name, const char *iface, uint32_t version) {
    struct host *s = d;
    if (!strcmp(iface, wl_compositor_interface.name) && !s->compositor && version >= 3) {
        s->compositor = wl_registry_bind(reg, name, &wl_compositor_interface, version < 4 ? version : 4);
    } else if (!strcmp(iface, wl_shm_interface.name) && !s->shm) {
        s->shm = wl_registry_bind(reg, name, &wl_shm_interface, 1);
        if (s->shm) wl_shm_add_listener(s->shm, &shm_listener, s);
    } else if (!strcmp(iface, zwlr_layer_shell_v1_interface.name) && !s->layer_shell) {
        s->layer_shell = wl_registry_bind(reg, name, &zwlr_layer_shell_v1_interface, version<4?version:4);
    } else if(!strcmp(iface,xdg_wm_base_interface.name)&&(s->mode==3||s->mode==70)&&!s->wm){
        s->wm=wl_registry_bind(reg,name,&xdg_wm_base_interface,version<3?version:3);if(s->wm)xdg_wm_base_add_listener(s->wm,&wm_listener,s);
    } else if(!strcmp(iface,sangui_focus_manager_interface.name)&&s->menu&&s->mode!=3&&s->mode!=7&&s->mode!=10&&s->mode!=70&&!s->focus_manager){
        s->focus_manager=wl_registry_bind(reg,name,&sangui_focus_manager_interface,1);
    } else if (!strcmp(iface, wl_seat_interface.name) && !s->seat) {
        s->seat = wl_registry_bind(reg, name, &wl_seat_interface, 1);
        s->seat_name = name;
        if (s->seat) wl_seat_add_listener(s->seat, &seat_listener, s);
    } else if (!strcmp(iface, wl_output_interface.name)) {
        for (int i = 0; i < OUTPUT_COUNT; ++i) if (!s->outputs[i].wl) {
            struct output *o = &s->outputs[i];
            o->owner = s; o->name = name; o->scale = 1;
            o->wl = wl_registry_bind(reg, name, &wl_output_interface, version < 2 ? version : 2);
            if (o->wl) wl_output_add_listener(o->wl, &output_listener, o);
            break;
        }
    }
}
static void global_remove(void *d, struct wl_registry *reg, uint32_t name) {
    (void)reg;
    struct host *s = d;
    for (int i = 0; i < OUTPUT_COUNT; ++i) if (s->outputs[i].wl && s->outputs[i].name == name) {
        wl_output_destroy(s->outputs[i].wl);
        memset(&s->outputs[i], 0, sizeof(s->outputs[i]));
        recompute_scale(s);
    }
    if (s->seat && s->seat_name == name) {
        if(s->keyboard) {wl_keyboard_destroy(s->keyboard);s->keyboard=NULL;}
        if (s->pointer) wl_pointer_destroy(s->pointer);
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
    if (stride <= 0 || h <= 0 || (uint64_t)stride * (uint64_t)h > 64u * 1024u * 1024u) return false;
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
static void destroy(struct host *s) {
    if (!s) return;
    if(s->menu)background_clear();
    if(s->frame_callback)wl_callback_destroy(s->frame_callback);
    if (s->cr) cairo_destroy(s->cr);
    if(s->material_path)cairo_path_destroy(s->material_path);

    if(s->keyboard) wl_keyboard_destroy(s->keyboard);
    if(s->keys) xkb_state_unref(s->keys);
    if(s->keymap) xkb_keymap_unref(s->keymap);
    if(s->xkb) xkb_context_unref(s->xkb);
    g_list_free_full(s->apps,g_object_unref);
    for(int i=0;i<s->folder_count;i++)g_free(s->folders[i]);
    for (int i = 0; i < BUFFER_COUNT; ++i) free_buffer(&s->buffers[i]);
    if (s->pointer) wl_pointer_destroy(s->pointer);
    if (s->seat) wl_seat_destroy(s->seat);
    for (int i = 0; i < OUTPUT_COUNT; ++i) if (s->outputs[i].wl) wl_output_destroy(s->outputs[i].wl);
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
    free(s);
}
static uint64_t open_layer(int32_t height, int mode, struct host *parent, int left, int width) {
    bool menu=mode!=0&&mode!=9;
    if (height <= 0 || height > 1024) return 0;
    struct host *s = calloc(1, sizeof(*s));
    if (!s) return 0;
    s->scale = 1; s->hover_zone=-1; s->popup_x=-1; s->bar_height = height; s->menu=menu; s->mode=mode;s->entry_focus=mode==1||mode==2;
    if(parent){s->popup_parent=parent;s->popup_left=left;s->requested_w=width;s->requested_h=height;}
    if(parent&&mode==10){s->hover_tray=parent->hover_tray;snprintf(s->hover_task,sizeof s->hover_task,"%s",parent->hover_task);snprintf(s->hover_address,sizeof s->hover_address,"%s",parent->hover_address);}
    if(parent&&mode==8){snprintf(s->context_task,sizeof s->context_task,"%s",parent->context_task);snprintf(s->context_address,sizeof s->context_address,"%s",parent->context_address);snprintf(s->context_id,sizeof s->context_id,"%s",parent->context_id);}
    s->display = wl_display_connect(NULL);
    if (!s->display) { destroy(s); return 0; }
    s->registry = wl_display_get_registry(s->display);
    if (!s->registry || wl_registry_add_listener(s->registry, &registry_listener, s) != 0 || wl_display_roundtrip(s->display) < 0 || !s->compositor || !s->shm || ((mode==3||mode==70)?!s->wm:!s->layer_shell)) { destroy(s); return 0; }
    s->surface = wl_compositor_create_surface(s->compositor);
    if (!s->surface) { destroy(s); return 0; }
    wl_surface_add_listener(s->surface, &surface_listener, s);
    if(mode==3||mode==70){
      s->next_width=mode==70?480:900;s->next_height=mode==70?560:680;s->xdg=xdg_wm_base_get_xdg_surface(s->wm,s->surface);
      if(!s->xdg){destroy(s);return 0;}xdg_surface_add_listener(s->xdg,&xdg_listener,s);
      s->toplevel=xdg_surface_get_toplevel(s->xdg);if(!s->toplevel){destroy(s);return 0;}xdg_toplevel_add_listener(s->toplevel,&top_listener,s);
      xdg_toplevel_set_title(s->toplevel,mode==70?"Pulse Breaker":"Sangui Settings");xdg_toplevel_set_app_id(s->toplevel,mode==70?"sangui.breaker":"sangui.settings");xdg_toplevel_set_min_size(s->toplevel,mode==70?480:600,mode==70?560:600);
      if(mode==70)xdg_toplevel_set_max_size(s->toplevel,480,560);
      wl_surface_commit(s->surface);return (uint64_t)(uintptr_t)s;
    }
    struct wl_output *target=NULL;
    if(parent)for(int i=0;i<OUTPUT_COUNT&&!target;i++)if(parent->outputs[i].entered)
        for(int j=0;j<OUTPUT_COUNT;j++)if(s->outputs[j].wl&&s->outputs[j].name==parent->outputs[i].name){target=s->outputs[j].wl;break;}
    s->layer = zwlr_layer_shell_v1_get_layer_surface(s->layer_shell, s->surface, target, mode==9?ZWLR_LAYER_SHELL_V1_LAYER_BACKGROUND:mode==7?ZWLR_LAYER_SHELL_V1_LAYER_OVERLAY:ZWLR_LAYER_SHELL_V1_LAYER_TOP, mode==9?"sangui-wallpaper":"sangui");
    if (!s->layer) { destroy(s); return 0; }
    zwlr_layer_surface_v1_add_listener(s->layer, &layer_listener, s);
    if(mode==7||mode==9){
      zwlr_layer_surface_v1_set_size(s->layer,0,0);
      zwlr_layer_surface_v1_set_anchor(s->layer,15);
      zwlr_layer_surface_v1_set_exclusive_zone(s->layer,-1);
    }else{
    zwlr_layer_surface_v1_set_size(s->layer, menu?(parent?(uint32_t)width:(mode==1?620:mode==3?600:mode==4||mode==5?360:440)):0, (uint32_t)height);
    bool centered=mode==2&&!cfg_runner_bottom();
    zwlr_layer_surface_v1_set_anchor(s->layer, centered?0:ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM | (menu?(parent?ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT:0):(ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT|ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT)));
    zwlr_layer_surface_v1_set_exclusive_zone(s->layer, centered?-1:menu?0:height);
    if(menu&&!centered) zwlr_layer_surface_v1_set_margin(s->layer,0,0,6,parent?left:0);
    }
    zwlr_layer_surface_v1_set_keyboard_interactivity(s->layer, menu&&mode!=10?(mode!=7&&wl_proxy_get_version((struct wl_proxy*)s->layer)>=4?ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_ON_DEMAND:ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_EXCLUSIVE):ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_NONE);
    wl_surface_commit(s->surface); /* initial commit must have no buffer */
    return (uint64_t)(uintptr_t)s;
}
uint64_t sangui_shm_open(int32_t height){return open_layer(height,0,NULL,0,0);}
uint64_t sangui_shm_menu(int32_t height,int32_t mode){return open_layer(height,mode,NULL,0,0);}
uint64_t sangui_shm_menu_at(uint64_t parent,int32_t height,int32_t mode,int32_t left,int32_t width){return open_layer(height,mode,host(parent),left,width);}
void sangui_shm_close(uint64_t h) { destroy(host(h)); }
void sangui_shm_resize_popup(uint64_t h,int32_t w,int32_t height,int32_t left){
 struct host*s=host(h);if(!s->layer||w<=0||height<=0||height>1024)return;
 if(s->requested_w==w&&s->requested_h==height&&s->popup_left==left)return;
 bool resize=s->requested_w!=w||s->requested_h!=height;s->requested_w=w;s->requested_h=height;s->bar_height=height;s->popup_left=left;
 zwlr_layer_surface_v1_set_size(s->layer,w,height);
 if(s->mode!=2||cfg_runner_bottom())zwlr_layer_surface_v1_set_margin(s->layer,0,0,6,left);
 if(resize)s->configured=false;
 wl_surface_commit(s->surface);wl_display_flush(s->display);
}
int32_t sangui_shm_poll(uint64_t h, int32_t timeout) {
    struct host *s = host(h);
    if (wl_display_dispatch_pending(s->display) < 0) return CLOSED;
    caret_tick(s);
    if(s->mode==0){
      int changed=ipc_events()|tray_events();
      for(int i=0;i<cfg_nmodules();i++)if(cfg_module(i)==M_WM_LAYOUT){changed|=ipc_layout_tick();break;}
      if(changed)s->pending|=REDRAW;
    }
    if (!s->pending) {
        struct pollfd fd = { .fd = wl_display_get_fd(s->display), .events = POLLIN };
        if (wl_display_flush(s->display) < 0) {
            if (errno != EAGAIN) return CLOSED;
            fd.events |= POLLOUT;
        }
        int ready = poll(&fd, 1, caret_timeout(s,timeout));
        if (ready < 0 && errno != EINTR) return CLOSED;
        if (ready > 0) {
            if (fd.revents & (POLLERR | POLLHUP | POLLNVAL)) return CLOSED;
            if ((fd.revents & POLLIN) && wl_display_dispatch(s->display) < 0) return CLOSED;
            if ((fd.revents & POLLOUT) && wl_display_flush(s->display) < 0 && errno != EAGAIN) return CLOSED;
        }
    }
    caret_tick(s);
    unsigned pending = s->pending;
    s->pending = 0;
    return (int32_t)pending;
}
int32_t sangui_shm_width(uint64_t h) { return host(h)->width; }
int32_t sangui_shm_height(uint64_t h) { return host(h)->height; }
int32_t sangui_shm_click_x(uint64_t h) { return host(h)->click_x; }
int32_t sangui_shm_click_y(uint64_t h) { return host(h)->click_y; }
int32_t sangui_shm_begin(uint64_t h) {
    struct host *s = host(h);
    if (!s->configured) return 0;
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
    s->cr = cairo_create(b->image);
    if (cairo_status(s->cr) != CAIRO_STATUS_SUCCESS) { cairo_destroy(s->cr); s->cr = NULL; s->drawing = NULL; return -1; }
    cairo_scale(s->cr, s->scale, s->scale);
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
 if(s->material_path&&s->material_w==s->width&&s->material_h==s->height&&s->material_radius==radius&&s->material_inset==inset)return;
 if(s->material_path)cairo_path_destroy(s->material_path);
 s->material_w=s->width;s->material_h=s->height;s->material_radius=radius;s->material_inset=inset;s->input_dirty=true;
 cairo_new_path(s->cr);material_shape(s->cr,inset+.5,inset+.5,s->width-2*inset-1,s->height-2*inset-1,radius);s->material_path=cairo_copy_path(s->cr);cairo_new_path(s->cr);
}
void sangui_shm_fill(uint64_t h,uint32_t rgb){
    struct host*s=host(h);cairo_t*cr=s->cr;s->opacity=s->mode==70?100:cfg_surface_opacity(s->mode);
    int radius=s->mode==0||s->mode==3||s->mode==7||s->mode==9||s->mode==70?0:10;
    prepare_material(s,radius,0);
    cairo_save(cr);cairo_set_operator(cr,CAIRO_OPERATOR_SOURCE);cairo_set_source_rgba(cr,0,0,0,0);cairo_paint(cr);
    cairo_set_source_rgba(cr,(rgb>>16&255)/255.,(rgb>>8&255)/255.,(rgb&255)/255.,s->opacity/100.);
    if(!radius){cairo_paint(cr);cairo_restore(cr);return;}
    cairo_append_path(cr,s->material_path);cairo_fill_preserve(cr);cairo_restore(cr);cairo_clip(cr);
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
int32_t sangui_shm_present(uint64_t h) {
    struct host *s = host(h);
    if (!s->cr || !s->drawing) return -1;
    cairo_status_t status = cairo_status(s->cr);
    cairo_destroy(s->cr); s->cr = NULL;
    struct buffer *b = s->drawing; s->drawing = NULL;
    cairo_surface_flush(b->image);
    if (status != CAIRO_STATUS_SUCCESS || cairo_surface_status(b->image) != CAIRO_STATUS_SUCCESS) return -1;
    if (!s->display) return 0; /* preview uses the same buffer and draw code */
    struct damage d=(s->mode==9||(s->mode==7&&!s->editor_entry_active))?(struct damage){0,0,b->w,b->h}:frame_damage(s->shown_scale==s->scale?s->shown:NULL,b);
    bool animate=s->animating&&cfg_motion()&&!s->frame_callback;
    if(!d.w&&!animate)return 0;
    wl_surface_set_buffer_scale(s->surface,s->scale);
    if(s->input_dirty){
      if(s->mode==9||s->mode==10){struct wl_region*r=wl_compositor_create_region(s->compositor);if(r){wl_surface_set_input_region(s->surface,r);wl_region_destroy(r);}}
      else if(s->material_radius||s->material_inset){
        int inset=s->material_inset,r=s->material_radius,w=s->width-2*inset,height=s->height-2*inset;
        struct wl_region*input=wl_compositor_create_region(s->compositor);
        if(input){if(height>2*r)wl_region_add(input,inset,inset+r,w,height-2*r);
          for(int y=0;y<r;y++){int dx=(int)ceil(r-sqrt(r*r-(r-y-.5)*(r-y-.5)));if(w>2*dx){wl_region_add(input,inset+dx,inset+y,w-2*dx,1);wl_region_add(input,inset+dx,inset+height-y-1,w-2*dx,1);}}
          wl_surface_set_input_region(s->surface,input);wl_region_destroy(input);}
      }else wl_surface_set_input_region(s->surface,NULL);
      s->input_dirty=false;
    }
    if(s->opacity==100&&!s->material_radius&&!s->material_inset&&(s->opaque_w!=s->width||s->opaque_h!=s->height)){
      struct wl_region*r=wl_compositor_create_region(s->compositor);if(r){wl_region_add(r,0,0,s->width,s->height);wl_surface_set_opaque_region(s->surface,r);wl_region_destroy(r);s->opaque_w=s->width;s->opaque_h=s->height;}
    }else if((s->opacity!=100||s->material_radius||s->material_inset)&&s->opaque_w){wl_surface_set_opaque_region(s->surface,NULL);s->opaque_w=s->opaque_h=0;}
    if(d.w){
        wl_surface_attach(s->surface,b->wl,0,0);
        if(wl_proxy_get_version((struct wl_proxy*)s->surface)>=4)wl_surface_damage_buffer(s->surface,d.x,d.y,d.w,d.h);
        else wl_surface_damage(s->surface,d.x/s->scale,d.y/s->scale,
             (d.x+d.w+s->scale-1)/s->scale-d.x/s->scale,(d.y+d.h+s->scale-1)/s->scale-d.y/s->scale);
        s->shown=b;s->shown_scale=s->scale;b->busy=true;
    }
    if(s->animating&&cfg_motion()&&!s->frame_callback){s->frame_callback=wl_surface_frame(s->surface);if(s->frame_callback)wl_callback_add_listener(s->frame_callback,&frame_listener,s);}
    wl_surface_commit(s->surface);
    if(s->focus_manager&&!s->focus_grab)s->focus_grab=focus_grab_start(s->focus_manager,s->surface,grab_cleared,s);
    if (wl_display_flush(s->display) < 0 && errno != EAGAIN) return -1;
    return 0;
}

/* Offscreen preview uses the same Cairo/memfd buffer and Blood layout, without
 * connecting to any compositor. It also makes the renderer measurable in CI. */
uint64_t sangui_shm_preview_scaled(int32_t w, int32_t height,int32_t scale) {
    if (w <= 0 || w > 16384 || height <= 0 || height > 16384||scale<1||scale>4) return 0;
    struct host *s = calloc(1, sizeof(*s));
    if (!s) return 0;
    s->width = w; s->height = height; s->scale = scale; s->hover_zone=-1;s->configured = true;
    return (uint64_t)(uintptr_t)s;
}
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
static void app_page(struct host*s){int total=s->result_count+s->folder_count;if(s->selected>=total)s->selected=total?total-1:0;int page=s->mode==1?16:9;s->offset=(s->selected/page)*page;}
int32_t sangui_shm_catalog_prepare(uint64_t h){
 struct host*s=host(h);
 if(s->filter_valid&&s->filter_revision==config_revision&&!strcmp(s->filtered_query,s->query)&&!strcmp(s->filtered_folder,s->folder)){app_page(s);return -1;}
 snprintf(s->filtered_query,sizeof s->filtered_query,"%s",s->query);snprintf(s->filtered_folder,sizeof s->filtered_folder,"%s",s->folder);
 s->filter_valid=true;s->filter_revision=config_revision;
 if(!s->apps)s->apps=g_list_sort(g_app_info_get_all(),app_compare);
 for(int i=0;i<s->folder_count;i++)g_free(s->folders[i]);s->folder_count=0;s->result_count=0;s->candidate_count=0;
 if(s->mode==1&&!s->query[0]&&!s->folder[0]){char**fs=cfg_folders();if(fs){for(int i=0;fs[i]&&s->folder_count<32;i++)if(strlen(fs[i])<sizeof s->folder)s->folders[s->folder_count++]=g_strdup(fs[i]);g_strfreev(fs);}}
 if(s->mode==1&&s->folder[0]&&!s->query[0]){
   char**apps=cfg_folder_apps(s->folder);if(apps)for(int i=0;apps[i]&&s->candidate_count<512;i++)for(GList*l=s->apps;l;l=l->next){
     GAppInfo*a=l->data;const char*id=g_app_info_get_id(a);if(id&&!strcmp(id,apps[i])&&app_eligible(s,a)){
       bool duplicate=false;for(int j=0;j<s->candidate_count;j++)if(s->candidates[j]==a)duplicate=true;
       if(!duplicate)s->candidates[s->candidate_count++]=a;break;
     }
   }g_strfreev(apps);
 }else for(GList*l=s->apps;l&&s->candidate_count<2048;l=l->next){GAppInfo*a=l->data;if(app_eligible(s,a))s->candidates[s->candidate_count++]=a;}
 return s->candidate_count;
}
static size_t folded_bytes(const char*text,uint8_t*out,size_t cap){
 char*f=search_fold(text);size_t n=strlen(f);if(n>cap){n=cap;while(n&&((unsigned char)f[n]&0xc0)==0x80)n--;}memcpy(out,f,n);g_free(f);return n;
}
int32_t sangui_shm_catalog_query(uint64_t h,uint8_t*out,uint64_t cap){return folded_bytes(host(h)->query,out,cap);}
uint32_t sangui_shm_catalog_record(uint64_t h,int32_t i,uint8_t*out,uint64_t cap){
 struct host*s=host(h);if(i<0||i>=s->candidate_count||cap<1024)return 0;
 GAppInfo*a=s->candidates[i];const char*id=g_app_info_get_id(a);char*custom=cfg_shortcut_field(id,0);
 size_t n=folded_bytes(custom?custom:g_app_info_get_display_name(a),out,512),d=folded_bytes(id,out+n,512);g_free(custom);return (uint32_t)n|((uint32_t)d<<16);
}
void sangui_shm_catalog_commit(uint64_t h,const int32_t*indices,uint64_t n){
 struct host*s=host(h);s->result_count=0;
 for(uint64_t i=0;i<n&&i<512;i++)if(indices[i]>=0&&indices[i]<s->candidate_count)s->results[s->result_count++]=s->candidates[indices[i]];
 app_page(s);
}
static void label(uint64_t h,const char*t,int x,int y,int height,int size,int bold,uint32_t color){
    if(!t || !g_utf8_validate(t,-1,NULL))return;
    sangui_shm_text(h,(const uint8_t*)t,strlen(t),x,y,height,size,bold,color);
}
static void section_header(struct host*s,const char*title,const char*sub){
 uint32_t accent=cfg_color(C_ACCENT),fg=cfg_color(C_TEXT),muted=cfg_color(C_MUTED);
 ui_mark(s->cr,20,17,34,accent);ui_text(s->cr,title,66,12,30,22,1,fg);ui_text(s->cr,sub,66,40,22,12,0,muted);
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
 if(active||(!field&&(s->mode==1||s->mode==2)&&s->app_context==0)){s->input_field=field;s->input_start=start;s->input_x=x;s->input_y=y;s->input_w=w;s->input_h=h;}
}
static bool input_click(struct host*s,int x,int y){
 if(!((s->mode==1||s->mode==2)&&s->app_context!=1||s->mode==7&&s->editor_entry_active))return false;
 if(s->app_context==2&&s->input_field!=1)return false;
 if(s->app_context==0&&s->input_field!=0)return false;
 if(x<s->input_x||x>=s->input_x+s->input_w||y<s->input_y||y>=s->input_y+s->input_h||!s->input_n)return false;
 double p=x-s->input_x+s->input_shift;int i=0;
 while(i+1<s->input_n&&p>(s->input_advances[i]+s->input_advances[i+1])/2)i++;
 bool extend=s->keys&&xkb_state_mod_name_is_active(s->keys,XKB_MOD_NAME_SHIFT,XKB_STATE_MODS_EFFECTIVE)>0;
 if(!s->input_field)s->entry_focus=true;
 queue_edit(s,s->input_field,10,extend,s->input_start+s->input_offsets[i],NULL,0);return true;
}
static void search_box(struct host*s,bool command){
 uint32_t fg=cfg_color(C_TEXT),muted=cfg_color(C_MUTED),accent=cfg_color(C_ACCENT);
 ui_fill(s->cr,16,70,s->width-32,42,12,cfg_color(C_CARD));
 ui_outline(s->cr,16,70,s->width-32,42,12,1,accent);
 if(command)ui_mono(s->cr,">",28,70,42,18,1,accent);else ui_search(s->cr,28,82,muted);
 draw_input(s,0,command?1:0,54,71,s->width-80,40,15,command,command?"Type a command":"Find an app…",s->app_context==0&&s->entry_focus);
}
static void footer(struct host*s,const char*help){
 separator(s,s->height-34);ui_text(s->cr,help,20,s->height-30,26,12,0,cfg_color(C_MUTED));
}
static void app_icon(struct host*s,GIcon*icon,const char*n,int x,int y,int size){
 if(icon_draw(s->cr,icon,x,y,size))return;
 ui_fill(s->cr,x,y,size,size,size/4,cfg_color(C_LINE));
 if(n&&*n&&g_utf8_validate(n,-1,NULL)){char*first=g_utf8_substring(n,0,1);ui_center(s->cr,first,x,y,size,size,size/2,1,cfg_color(C_TEXT));g_free(first);}
}
static bool pinned(char**pins,const char*id){if(!pins||!id)return false;for(int i=0;pins[i];i++)if(!strcmp(pins[i],id))return true;return false;}
static void edit_shortcut_field(struct host*s,int field){
 s->edit_field=field;char*v=cfg_shortcut_field(s->context_id,field);
 snprintf(s->edit_value,sizeof s->edit_value,"%s",v?v:"");g_free(v);s->cursor[1]=strlen(s->edit_value);s->anchor[1]=0;s->input_shift=0;caret_reset(s);
}
static void open_app_context(struct host*s,const char*id,int x,int y){
 if(!cfg_valid_desktop_id(id))return;snprintf(s->context_id,sizeof s->context_id,"%s",id);
 s->app_context=1;s->context_selection=0;s->context_x=x;s->context_y=y;
 if(s->context_x+236>s->width-8)s->context_x=s->width-244;if(s->context_x<8)s->context_x=8;
 if(s->context_y+180>s->height-8)s->context_y=s->height-188;if(s->context_y<8)s->context_y=8;
}
static void draw_app_context(struct host*s){
 if(!s->app_context)return;
 uint32_t fg=cfg_color(C_TEXT),muted=cfg_color(C_MUTED),accent=cfg_color(C_ACCENT);
 int x=s->context_x,y=s->context_y,w=s->app_context==1?236:320,h=s->app_context==1?180:248;
 ui_fill(s->cr,x,y,w,h,12,cfg_color(C_PANEL));ui_outline(s->cr,x,y,w,h,12,1.3,cfg_color(C_LINE));
 if(s->app_context==1){
   GDesktopAppInfo*a=g_desktop_app_info_new(s->context_id);char*custom=cfg_shortcut_field(s->context_id,0);
   cairo_save(s->cr);cairo_rectangle(s->cr,x+12,y+4,w-24,28);cairo_clip(s->cr);ui_text(s->cr,custom?custom:a?g_app_info_get_display_name(G_APP_INFO(a)):s->context_id,x+12,y+4,28,14,1,fg);cairo_restore(s->cr);g_free(custom);if(a)g_object_unref(a);
   const char*actions[]={"Open",cfg_is_pin(s->context_id)?"Unpin from panel":"Pin to panel",s->folder[0]?"Remove from folder":cfg_shortcut_hidden(s->context_id)?"Restore to Start":"Hide from Start","Edit shortcut"};
   for(int j=0;j<4;j++){int yy=y+36+j*36;if(hover(s,x+4,yy,w-8,32)||s->context_selection==j)ui_fill(s->cr,x+4,yy,w-8,32,8,cfg_color(C_HOVER));ui_text(s->cr,actions[j],x+14,yy,32,14,0,fg);}
 }else{
   ui_text(s->cr,"Edit local shortcut",x+14,y+6,30,17,1,fg);
   const char*fields[]={"Name","Icon","Command"};
   for(int j=0;j<3;j++){int yy=y+40+j*48;bool active=j==s->edit_field;char*v=active?NULL:cfg_shortcut_field(s->context_id,j);
     ui_text(s->cr,fields[j],x+14,yy,20,12,1,muted);
     ui_fill(s->cr,x+12,yy+20,w-24,25,5,active?cfg_color(C_SELECTED):cfg_color(C_CARD));
     if(active)ui_outline(s->cr,x+12,yy+20,w-24,25,5,1,accent);
     cairo_save(s->cr);cairo_rectangle(s->cr,x+18,yy+20,w-36,25);cairo_clip(s->cr);
     const char*value=active?s->edit_value:v?v:"";if(active)draw_input(s,1,0,x+18,yy+20,w-36,25,12,false,"Desktop default",true);else ui_text(s->cr,*value?value:"Desktop default",x+18,yy+20,25,12,0,*value?fg:muted);cairo_restore(s->cr);g_free(v);
   }
   ui_text(s->cr,s->notice[0]?s->notice:"Empty value restores the desktop default",x+14,y+185,22,10,0,muted);
   ui_fill(s->cr,x+12,y+212,142,28,7,cfg_color(C_CARD));ui_center(s->cr,"Back",x+12,y+212,142,28,12,1,fg);
   ui_fill(s->cr,x+166,y+212,142,28,7,accent);ui_center(s->cr,"Save field",x+166,y+212,142,28,12,1,cfg_color(C_ON_ACCENT));
 }
}
static int app_context_event(struct host*s,int event){
 int x=s->click_x-s->context_x,y=s->click_y-s->context_y;
 if(s->app_context==1){
   int pick=-1;if(event&KEY){if(s->keycode==1)pick=s->context_selection;else if(s->keycode==2&&s->context_selection>0)s->context_selection--;else if(s->keycode==3&&s->context_selection<3)s->context_selection++;}
   if(event&CLICK){if(x<0||x>=236||y<0||y>=180){s->app_context=0;return 0;}if(s->click_button==0x110&&y>=36)pick=(y-36)/36;}
   if(pick==0){s->app_context=0;return taskbar_launch(s->context_id)==0?1:0;}
   if(pick==1){s->app_context=0;if(!cfg_toggle_pin(s->context_id)){taskbar_invalidate();return 3;}return 0;}
   if(pick==2){s->app_context=0;int r=s->folder[0]?cfg_remove_from_folder(s->folder,s->context_id):cfg_shortcut_hide(s->context_id,!cfg_shortcut_hidden(s->context_id));if(!r){s->filter_valid=false;return 3;}return 0;}
   if(pick==3){s->app_context=2;edit_shortcut_field(s,0);if(s->context_x+320>s->width-8)s->context_x=s->width-328;if(s->context_y+248>s->height-8)s->context_y=s->height-256;}
 }else{
   bool save=(event&KEY)&&s->keycode==1;
   if(event&CLICK&&s->click_button==0x110){
     if(x<0||x>=320||y<0||y>=248)return 0;
     if(y>=40&&y<184){int field=(y-40)/48;if(field!=s->edit_field){edit_shortcut_field(s,field);s->notice[0]=0;}}
     else if(y>=212&&y<240){if(x<160){s->app_context=1;s->notice[0]=0;return 0;}save=true;}
   }
   if(save){if(cfg_shortcut_set(s->context_id,s->edit_field,s->edit_value)){snprintf(s->notice,sizeof s->notice,"Invalid value");return 0;}
     s->anchor[1]=s->cursor[1];caret_reset(s);s->filter_valid=false;taskbar_invalidate();snprintf(s->notice,sizeof s->notice,"Saved");return 3;}
 }
 return 0;
}
void sangui_shm_apps(uint64_t h){
 struct host*s=host(h);uint32_t fg=cfg_color(C_TEXT),muted=cfg_color(C_MUTED),accent=cfg_color(C_ACCENT),card=cfg_color(C_CARD);
 bool command=s->mode==2&&s->query[0]=='>';
 section_header(s,s->mode==2?"Quick run":"Start",s->mode==2?"Apps and local commands":"Installed apps, folders and pins");
 if(s->mode==1){ui_fill(s->cr,s->width-126,20,110,34,10,hover(s,s->width-126,20,110,34)?cfg_color(C_HOVER):card);ui_sliders(s->cr,s->width-116,28,muted);ui_text(s->cr,"Settings",s->width-88,20,34,13,1,fg);}
 search_box(s,command);
 if(command){
   char**argv=NULL;int argc=0;GError*err=NULL;bool valid=g_shell_parse_argv(s->query+1,&argc,&argv,&err)&&argc>0;
   ui_text(s->cr,"Command",20,118,26,14,1,muted);
   ui_fill(s->cr,16,152,408,108,14,card);
   ui_text(s->cr,valid?"Ready to run":"Type a command",28,162,28,18,1,fg);
   ui_text(s->cr,"Arguments are passed directly · no shell expansion",28,194,24,12,0,muted);
   ui_fill(s->cr,274,220,136,32,9,valid?accent:cfg_color(C_LINE));
   ui_center(s->cr,"Run",274,220,136,32,13,1,valid?cfg_color(C_ON_ACCENT):muted);
   ui_text(s->cr,s->notice[0]?s->notice:"Remove > to return to app search",20,278,30,13,0,s->notice[0]?accent:muted);
   g_strfreev(argv);g_clear_error(&err);footer(s,"Enter runs the command  ·  Esc closes");return;
 }
 int total=s->folder_count+s->result_count;
 char count[64];snprintf(count,sizeof count,"%d %s",total,total==1?"result":"results");
 ui_text(s->cr,s->folder[0]?s->folder:s->query[0]?"Search results":s->mode==1?"Applications & folders":"Applications",20,118,26,14,1,fg);
 ui_text(s->cr,count,s->width-20-ui_width(s->cr,count,12,0),118,26,12,0,muted);
 if(s->mode==1){
   char**pins=cfg_pins();
   for(int j=0;j<16&&s->offset+j<total;j++){
     int i=s->offset+j,x=16+(j%4)*147,y=146+(j/4)*104;
     bool selected=i==s->selected,hot=hover(s,x,y,140,96);
     if(selected||hot)ui_fill(s->cr,x,y,140,96,12,selected?blend(cfg_color(C_BG),cfg_color(C_SELECTED),motion_progress(s)):cfg_color(C_HOVER));
     if(selected)ui_outline(s->cr,x,y,140,96,12,1.8,accent);
     const char*n;GIcon*icon=NULL,*custom_icon=NULL;char*custom_name=NULL;bool pin=false;
     if(i<s->folder_count){n=s->folders[i];icon=g_themed_icon_new("folder");}
     else {GAppInfo*a=s->results[i-s->folder_count];const char*id=g_app_info_get_id(a);custom_name=cfg_shortcut_field(id,0);n=custom_name?custom_name:g_app_info_get_display_name(a);custom_icon=icon_override(id);icon=custom_icon?custom_icon:g_app_info_get_icon(a);pin=pinned(pins,id);}
     app_icon(s,icon,n,x+48,y+8,44);
     if(i<s->folder_count&&icon)g_object_unref(icon);
     if(pin||i<s->folder_count){ui_fill(s->cr,x+8,y+7,22,19,6,cfg_color(C_LINE));ui_center(s->cr,pin?"•":"↳",x+8,y+7,22,19,13,1,accent);}
     ui_two_lines(s->cr,n,x+8,y+53,124,39,13,fg);g_free(custom_name);if(custom_icon)g_object_unref(custom_icon);
   }
   g_strfreev(pins);
   if(total){
     char page[64];snprintf(page,sizeof page,"%d–%d of %d",s->offset+1,total<s->offset+16?total:s->offset+16,total);
     ui_text(s->cr,page,20,565,18,12,0,muted);
     ui_text(s->cr,"Right-click for actions",s->width-20-ui_width(s->cr,"Right-click for actions",12,0),565,18,12,0,muted);
   }
 }else{
   for(int j=0;j<9&&s->offset+j<s->result_count;j++){
     int i=s->offset+j,y=146+j*35;bool selected=i==s->selected,hot=hover(s,16,y,408,33);
     ui_fill(s->cr,16,y,408,33,8,selected?blend(cfg_color(C_BG),cfg_color(C_SELECTED),motion_progress(s)):hot?cfg_color(C_HOVER):cfg_color(C_BG));
     if(selected)ui_outline(s->cr,16,y,408,33,8,1.5,accent);
     GAppInfo*a=s->results[i];const char*id=g_app_info_get_id(a);char*name=cfg_shortcut_field(id,0);const char*n=name?name:g_app_info_get_display_name(a);GIcon*icon=icon_override(id);app_icon(s,icon?icon:g_app_info_get_icon(a),n,26,y+4,25);if(icon)g_object_unref(icon);
     cairo_save(s->cr);cairo_rectangle(s->cr,62,y,340,33);cairo_clip(s->cr);
     ui_text(s->cr,n,62,y,33,14,0,fg);cairo_restore(s->cr);g_free(name);
   }
 }
 if(!total){
   int cy=s->height/2-42;ui_fill(s->cr,s->width/2-25,cy-53,50,50,16,card);ui_search(s->cr,s->width/2-8,cy-37,accent);
   ui_center(s->cr,"No matching applications",16,cy,s->width-32,34,18,1,fg);
   ui_center(s->cr,"Try a different search or clear the query.",16,cy+35,s->width-32,25,13,0,muted);
 }
 footer(s,s->notice[0]?s->notice:s->mode==1?"Arrows select · Enter open · Tab settings · Esc back":"Arrows select · Enter open · Esc back");
 draw_app_context(s);
}

int32_t sangui_shm_menu_event(uint64_t h,int32_t event){
    if(!(event&(KEY|CLICK)))return 0;struct host*s=host(h);
    if(s->app_context)return app_context_event(s,event);
    if(s->mode==1&&((event&KEY)&&s->keycode==6))return 2;
    if(s->mode==1&&((event&CLICK)&&s->click_button==0x110&&s->click_x>=s->width-126&&s->click_y>=20&&s->click_y<54))return 2;
    if(s->mode==2 && s->query[0]=='>'){
        if(!(((event&KEY)&&s->keycode==1)||((event&CLICK)&&s->click_button==0x110&&s->click_x>=274&&s->click_x<410&&s->click_y>=220&&s->click_y<252)))return 0;
        GError*err=NULL;gchar**argv=NULL;gint argc=0;bool ok=false;
        if(g_shell_parse_argv(s->query+1,&argc,&argv,&err)&&argc>0)
          ok=g_spawn_async(NULL,argv,NULL,G_SPAWN_SEARCH_PATH,NULL,NULL,NULL,&err);
        g_strfreev(argv);if(err){snprintf(s->notice,sizeof s->notice,"Could not run command: %.130s",err->message);g_error_free(err);s->pending|=REDRAW;}return ok?1:0;
    }
    int pick=-1;
    int total=s->result_count+s->folder_count,step=s->mode==1?4:1;
    int old_selected=s->selected;
    if(event&KEY){if(s->keycode==1)pick=s->selected;else if(s->keycode==2&&s->selected>=step)s->selected-=step;else if(s->keycode==3&&s->selected<total-1){int next=s->selected+step;s->selected=next<total?next:total-1;}else if(s->keycode==4&&s->selected>0)s->selected--;else if(s->keycode==5&&s->selected+1<total)s->selected++;}

    if(s->selected!=old_selected){s->last_selected=old_selected;transition(s);}
    if((event&CLICK)&&(s->click_button==0x110||s->click_button==0x111)){
      if(s->mode==1&&s->click_x>=16&&s->click_x<604&&s->click_y>=146&&s->click_y<562&&(s->click_x-16)%147<140&&(s->click_y-146)%104<96)pick=s->offset+(s->click_y-146)/104*4+(s->click_x-16)/147;
      else if(s->mode!=1&&s->click_x>=16&&s->click_x<424&&s->click_y>=146&&s->click_y<461)pick=s->offset+(s->click_y-146)/35;
    }
    if((event&CLICK)&&s->click_button==0x111){
      if(pick>=s->folder_count&&pick<s->folder_count+s->result_count){open_app_context(s,g_app_info_get_id(s->results[pick-s->folder_count]),s->click_x,s->click_y);s->pending|=REDRAW;}
      return 0;
    }
    if(pick>=0&&pick<s->folder_count){snprintf(s->folder,sizeof s->folder,"%s",s->folders[pick]);s->query[0]=0;s->cursor[0]=s->anchor[0]=0;s->selected=0;s->pending|=REDRAW;return 0;}
    pick-=s->folder_count;
    if(pick>=0 && pick<s->result_count){
        return taskbar_launch(g_app_info_get_id(s->results[pick]))==0?1:0;
    }return 0;
}

int32_t sangui_shm_ipc_open(void){return ipc_open();}
void sangui_shm_ipc_close(void){ipc_close();}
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
    struct host*s=host(h);if(n<sizeof s->query&&g_utf8_validate((const char*)q,(gssize)n,NULL)){memcpy(s->query,q,n);s->query[n]=0;s->cursor[0]=s->anchor[0]=n;}
}

uint64_t sangui_shm_edit_pop(uint64_t h,uint8_t*out,uint64_t cap){
 struct host*s=host(h);if(s->edit_head==s->edit_tail||cap<16)return 0;
 struct edit_packet*e=&s->edit_queue[s->edit_head];uint64_t code=e->code;int len=code>>16&255;if(len)memcpy(out,e->text,len);s->edit_head=(s->edit_head+1)%64;return code;
}
int32_t sangui_shm_edit_read(uint64_t h,int32_t field,uint8_t*out,uint64_t cap){
 if(field<0||field>1)return 0;char*t=input_value(host(h),field);size_t n=strlen(t);if(n>cap)return 0;memcpy(out,t,n);return n;
}
uint64_t sangui_shm_edit_state(uint64_t h,int32_t field){struct host*s=host(h);return field>=0&&field<2?s->cursor[field]|((uint64_t)s->anchor[field]<<8):0;}
void sangui_shm_edit_write(uint64_t h,int32_t field,const uint8_t*t,uint64_t n,int32_t cursor,int32_t anchor){
 struct host*s=host(h);if(field<0||field>1||n>=256||cursor<0||anchor<0||cursor>(int)n||anchor>(int)n||(n&&(!t||!g_utf8_validate((const char*)t,n,NULL))))return;
 char*value=input_value(s,field);bool changed=strlen(value)!=n||(n&&memcmp(value,t,n));
 if(changed){if(n)memcpy(value,t,n);value[n]=0;if(!field){s->selected=0;s->filter_valid=false;}}
 s->cursor[field]=cursor;s->anchor[field]=anchor;caret_reset(s);
}
void sangui_shm_preview_caret_queue(uint64_t h){struct host*s=host(h);queue_edit(s,0,6,false,0,NULL,0);queue_edit(s,0,5,false,0,NULL,0);queue_edit(s,0,5,false,0,NULL,0);}
void sangui_shm_preview_caret_phase(uint64_t h,int32_t on){struct host*s=host(h);s->focused=true;s->preview_caret_explicit=true;s->caret_on=on!=0;}
void sangui_shm_wait(uint64_t main_handle,uint64_t menu_handle,uint64_t settings_handle,uint64_t wallpaper_handle,uint64_t tooltip_handle,int32_t timeout){
    struct host*a=host(main_handle),*b=host(menu_handle);
    struct host*hosts[]={a,b,host(settings_handle),host(wallpaper_handle),host(tooltip_handle)};struct pollfd fds[40];int n=0;
    for(int i=0;i<5;i++){
      struct host*s=hosts[i];if(!s)continue;
      if(wl_display_dispatch_pending(s->display)<0){s->pending|=CLOSED;return;}
      if(s->pending)return;
      timeout=caret_timeout(s,timeout);
      short events=POLLIN;if(wl_display_flush(s->display)<0){if(errno!=EAGAIN){s->pending|=CLOSED;return;}events|=POLLOUT;}
      fds[n++]=(struct pollfd){.fd=wl_display_get_fd(s->display),.events=events};
    }
    int fd=ipc_fd();if(fd>=0)fds[n++]=(struct pollfd){.fd=fd,.events=POLLIN};
    fd=ctl_fd();if(fd>=0)fds[n++]=(struct pollfd){.fd=fd,.events=POLLIN};
    fd=window_preview_fd();if(fd>=0)fds[n++]=(struct pollfd){.fd=fd,.events=POLLIN};
    timeout=tray_timeout(timeout);
    GMainContext*ctx=tray_active()?g_main_context_default():NULL;GPollFD glib[32];int gn=0,priority=0,gt=-1,base=n;
    bool acquired=ctx&&g_main_context_acquire(ctx);
    if(acquired){
      bool ready=g_main_context_prepare(ctx,&priority);
      gn=g_main_context_query(ctx,priority,&gt,glib,32);
      if(gn>=0&&gn<=32){for(int i=0;i<gn;i++)fds[n++]=(struct pollfd){.fd=glib[i].fd,.events=glib[i].events};}
      else gn=0;
      if(ready)timeout=0;else if(gt>=0&&(timeout<0||gt<timeout))timeout=gt;
    }
    int result=poll(fds,n,timeout);if(result<0&&errno!=EINTR)a->pending|=CLOSED;
    if(acquired){if(result>=0&&gn>0){for(int i=0;i<gn;i++)glib[i].revents=fds[base+i].revents;if(g_main_context_check(ctx,priority,glib,gn))g_main_context_dispatch(ctx);}g_main_context_release(ctx);}

}

int32_t sangui_shm_ctl_open(void){return ctl_open();}
void sangui_shm_ctl_close(void){ctl_close();}
int32_t sangui_shm_ctl_next(void){return ctl_next();}
int32_t sangui_shm_ctl_send(const uint8_t*c,uint64_t n){char b[32];if(n>=sizeof b||memchr(c,0,n))return -1;memcpy(b,c,n);b[n]=0;return ctl_send(b);}
void sangui_shm_mode(uint64_t h,int32_t mode){host(h)->mode=mode;host(h)->entry_focus=mode==1||mode==2;}

void sangui_shm_cfg_open(void){cfg_load();}
void sangui_shm_cfg_close(void){window_preview_shutdown();if(hover_image)cairo_surface_destroy(hover_image);hover_image=NULL;taskbar_clear();wallpaper_clear();icons_clear();cfg_close();}
void sangui_shm_cfg_reload(void){icons_clear();cfg_load();taskbar_invalidate();config_revision++;}
uint32_t sangui_shm_color(int32_t role){return cfg_color(role);}
void sangui_shm_background(uint64_t h){struct host*s=host(h);image_background(s->cr,cfg_background(),s->width,s->height);}

static int mod_width(int id){
 switch(id){
 case M_WORKSPACES:return ipc_count()?6+36*ipc_count():36;
 case M_START:return cfg_labels()?96:40;
 case M_RUNNER:return cfg_labels()?90:40;
 case M_TASKS:{int n=taskbar_count();return n>0?n*(cfg_labels()?156:40)+(n-1)*cfg_gap():0;}
 case M_SPACER:return 16;
 case M_WM_LAYOUT:return 40;
 case M_LANGUAGE:return cfg_lang_mode()==0?142:44;
 case M_CLOCK:return 68;
 case M_SETTINGS:return 44;
 case M_TRAY:return tray_count()+tray_group_count(1)?(tray_count()+1)*TRAY_SLOT:0;
 default:return id>=M_PLUGIN?96:0;
 }
}
int32_t sangui_shm_modules(void){return cfg_nmodules();}
int32_t sangui_shm_module_kind(int32_t i){return cfg_module(i);}
int32_t sangui_shm_module_zone(int32_t i){return cfg_zone(cfg_module(i));}
int32_t sangui_shm_panel_padding(void){return cfg_padding();}
int32_t sangui_shm_panel_gap(void){return cfg_gap();}
int32_t sangui_shm_module_width(int32_t i){int id=cfg_module(i),w=mod_width(id);return w>0?MAX(w,cfg_widget_width(id)):0;}
void sangui_shm_module(uint64_t h,int32_t i,int32_t x,int32_t w){
 struct host*s=host(h);if(i<0||i>=32||w<=0)return;int id=cfg_module(i);
 s->module_id[i]=id;s->module_x[i]=x;s->module_w[i]=w;if(i>=s->module_count)s->module_count=i+1;
 cairo_save(s->cr);cairo_rectangle(s->cr,x,0,w,s->height);cairo_clip(s->cr);
 int H=s->height;uint32_t fg=cfg_color(C_TEXT),accent=cfg_color(C_ACCENT),card=cfg_color(C_CARD);
 if(id==M_WORKSPACES){
   if(!ipc_count())ui_center(s->cr,"—",x,0,w,H,13,0,cfg_color(C_MUTED));
   for(int a=0;a<ipc_count()&&a*36+34<=w;a++){
     int xx=x+4+a*36;bool active=ipc_active(a),hot=hover(s,xx,4,32,H-8);
     ui_fill(s->cr,xx,4,32,H-8,10,active?accent:hot?blend(card,cfg_color(C_HOVER),motion_progress(s)):card);
     ui_center(s->cr,ipc_label(a),xx,4,32,H-8,14,1,active?cfg_color(C_ON_ACCENT):fg);
   }
 }else if(id==M_START){
   bool hot=hover(s,x,0,w,H);int tile=H-8,tx=cfg_labels()?x+4:x+(w-tile)/2;
   ui_fill(s->cr,tx,4,cfg_labels()?w-8:tile,tile,9,hot?blend(card,cfg_color(C_HOVER),motion_progress(s)):card);
   ui_mark(s->cr,cfg_labels()?x+12:x+(w-24)/2,(H-24)/2,24,accent);
   if(cfg_labels())ui_text(s->cr,"Start",x+44,0,H,14,1,fg);
 }else if(id==M_RUNNER){
   if(hover(s,x,0,w,H)){int tile=H-8;ui_fill(s->cr,cfg_labels()?x+4:x+(w-tile)/2,4,cfg_labels()?w-8:tile,tile,9,blend(card,cfg_color(C_HOVER),motion_progress(s)));}
   ui_search(s->cr,cfg_labels()?x+12:x+(w-18)/2,(H-18)/2,cfg_color(C_TEXT));if(cfg_labels())ui_text(s->cr,"Run",x+40,0,H,14,1,fg);
 }else if(id==M_TASKS){
   int n=taskbar_count(),tw=cfg_labels()?156:40,stride=tw+cfg_gap(),visible=(w+cfg_gap())/stride;bool truncated=visible<n;if(truncated&&visible>0)visible--;if(visible>n)visible=n;
   for(int a=0;a<visible;a++){
     int xx=x+a*stride,windows=taskbar_windows(a);bool active=taskbar_active(a),hot=hover(s,xx,0,tw,H);
     if(s->task_hit_count<TASKBAR_LIMIT){struct task_hit*t=&s->task_hits[s->task_hit_count++];t->x=xx;t->w=tw;snprintf(t->key,sizeof t->key,"%s",taskbar_key(a));}
     int tile=H-8,tx=cfg_labels()?xx+2:xx+(tw-tile)/2,tile_w=cfg_labels()?tw-4:tile;
     if(active||hot){ui_fill(s->cr,tx,4,tile_w,tile,9,active?blend(cfg_color(C_PANEL),fg,.08):blend(card,cfg_color(C_HOVER),motion_progress(s)));}
     if(windows)ui_fill(s->cr,xx+(tw-12)/2,H-3,12,2,1,active?fg:cfg_color(C_MUTED));
     int ix=cfg_labels()?xx+8:xx+(tw-24)/2;
     if(!taskbar_draw_icon(s->cr,a,ix,(H-24)/2,24)){
       if(!strcmp(taskbar_id(a),"sangui.settings.desktop"))ui_mark(s->cr,ix,(H-24)/2,24,accent);
       else {
       const char*c=taskbar_name(a);ui_fill(s->cr,ix,(H-24)/2,24,24,7,cfg_color(C_LINE));
       if(c&&*c&&g_utf8_validate(c,-1,NULL)){char*t=g_utf8_substring(c,0,1);ui_center(s->cr,t,ix,(H-24)/2,24,24,14,1,fg);g_free(t);}
       }
     }
     if(taskbar_attention(a)){ui_fill(s->cr,tx+tile_w-9,3,9,9,4.5,cfg_color(C_PANEL));ui_fill(s->cr,tx+tile_w-7,5,5,5,2.5,0xe7655d);}
     if(windows>1){char number[8];snprintf(number,sizeof number,"%d",windows);ui_fill(s->cr,xx+tw-15,2,14,13,5,cfg_color(C_PANEL));ui_center(s->cr,number,xx+tw-15,2,14,13,10,1,fg);}
     if(cfg_labels()&&tw>=70){cairo_save(s->cr);cairo_rectangle(s->cr,xx+40,0,tw-44,H);cairo_clip(s->cr);ui_text(s->cr,taskbar_title(a),xx+40,0,H,13,0,fg);cairo_restore(s->cr);}
   }
   if(truncated&&w>=tw){char b[16];snprintf(b,sizeof b,"+%d",n-visible);ui_center(s->cr,b,x+visible*stride,0,tw,H,12,1,cfg_color(C_MUTED));}
 }else if(id==M_WM_LAYOUT){
   const char*l=ipc_wm_layout();
   if(!strcmp(l,"scrolling")){for(int j=0;j<3;j++)sangui_shm_rect(h,x+8+j*9,8,7,20,j==1?accent:cfg_color(C_LINE));}
   else if(!strcmp(l,"dwindle")||!strcmp(l,"master")||!strcmp(l,"tile")||!strcmp(l,"tiled")){sangui_shm_rect(h,x+8,8,12,20,accent);sangui_shm_rect(h,x+22,8,10,9,fg);sangui_shm_rect(h,x+22,19,10,9,fg);}
   else if(!strcmp(l,"monocle"))ui_outline(s->cr,x+8,8,24,20,3,1.8,accent);
   else label(h,"—",x+12,0,H,14,0,cfg_color(C_MUTED));
 }else if(id==M_LANGUAGE){
   const char*l=ipc_layout();int mode=cfg_lang_mode();
   if(mode==0)label(h,l,x+6,0,H,12,0,fg);
   else {
     const char*shortname=NULL,*flag=NULL;
     if(g_str_has_prefix(l,"English")){shortname="EN";if(strstr(l,"US"))flag="US";else if(strstr(l,"UK"))flag="GB";}
     else if(g_str_has_prefix(l,"Russian")){shortname="RU";flag="RU";}
     else if(g_str_has_prefix(l,"German")){shortname="DE";flag="DE";}
     else if(g_str_has_prefix(l,"French")){shortname="FR";flag="FR";}
     else if(g_str_has_prefix(l,"Spanish"))shortname="ES";
     else if(g_str_has_prefix(l,"Ukrainian")){shortname="UK";flag="UA";}
     char fallback[4]="—";if(!shortname&&g_ascii_isalpha(l[0])&&g_ascii_isalpha(l[1])){fallback[0]=g_ascii_toupper(l[0]);fallback[1]=g_ascii_toupper(l[1]);fallback[2]=0;}if(!shortname)shortname=fallback;
     if(mode==2&&flag){
        int xx=x+10,yy=10;
        if(!strcmp(flag,"RU")||!strcmp(flag,"DE")){uint32_t a=!strcmp(flag,"RU")?0xffffff:0x111111,b=!strcmp(flag,"RU")?0x2858a3:0xc63438,c=!strcmp(flag,"RU")?0xbe3441:0xefc34e;sangui_shm_rect(h,xx,yy,27,6,a);sangui_shm_rect(h,xx,yy+6,27,6,b);sangui_shm_rect(h,xx,yy+12,27,6,c);}
        else if(!strcmp(flag,"UA")){sangui_shm_rect(h,xx,yy,27,9,0x366ac1);sangui_shm_rect(h,xx,yy+9,27,9,0xefce49);}
        else if(!strcmp(flag,"FR")){sangui_shm_rect(h,xx,yy,9,18,0x3455a1);sangui_shm_rect(h,xx+9,yy,9,18,0xffffff);sangui_shm_rect(h,xx+18,yy,9,18,0xb63343);}
        else if(!strcmp(flag,"US")){
            for(int j=0;j<13;j++){int y0=yy+j*18/13,y1=yy+(j+1)*18/13;sangui_shm_rect(h,xx,y0,27,y1-y0,j%2?0xffffff:0xb63343);}
            sangui_shm_rect(h,xx,yy,12,10,0x354871);
            for(int a=0;a<3;a++)for(int b=0;b<4;b++)sangui_shm_rect(h,xx+2+b*3,yy+1+a*3,1,1,0xffffff);
        }else if(!strcmp(flag,"GB")){
            sangui_shm_rect(h,xx,yy,27,18,0x344c89);
            cairo_save(s->cr);cairo_rectangle(s->cr,xx,yy,27,18);cairo_clip(s->cr);
            cairo_set_source_rgb(s->cr,1,1,1);cairo_set_line_width(s->cr,4);cairo_move_to(s->cr,xx,yy);cairo_line_to(s->cr,xx+27,yy+18);cairo_move_to(s->cr,xx+27,yy);cairo_line_to(s->cr,xx,yy+18);cairo_stroke(s->cr);cairo_restore(s->cr);
            sangui_shm_rect(h,xx+10,yy,7,18,0xffffff);sangui_shm_rect(h,xx,yy+6,27,6,0xffffff);sangui_shm_rect(h,xx+12,yy,3,18,0xb63343);sangui_shm_rect(h,xx,yy+8,27,2,0xb63343);
        }else {label(h,flag,x+12,0,H,13,1,fg);}
     }else ui_center(s->cr,shortname,x,0,w,H,13,1,fg);
   }
 }else if(id==M_SETTINGS){if(hover(s,x,0,w,H))ui_fill(s->cr,x+4,4,w-8,H-8,10,cfg_color(C_HOVER));ui_sliders(s->cr,x+13,(H-18)/2,fg);}
 else if(id==M_TRAY){
   int n=tray_count(),source=s->tray_dragged?tray_token_index(0,s->pressed_tray):-1;
   int target=s->tray_dragged?tray_panel_slot(s,s->px,s->py):-1;
   for(int a=0;a<n&&(a+1)*TRAY_SLOT<=w;a++){
     int xx=x+a*TRAY_SLOT;if(hover(s,xx,7,TRAY_SLOT,TRAY_SLOT))ui_fill(s->cr,xx,7,TRAY_SLOT,TRAY_SLOT,6,card);
     if(a==source){cairo_push_group(s->cr);tray_draw(s->cr,a,xx+4,(H-18)/2,18);cairo_pop_group_to_source(s->cr);cairo_paint_with_alpha(s->cr,.32);}
     else tray_draw(s->cr,a,xx+4,(H-18)/2,18);
     if(a==target&&a!=source)ui_fill(s->cr,xx+(source<a?TRAY_SLOT-2:0),8,2,24,1,accent);
   }
   int xx=x+n*TRAY_SLOT;if(xx+TRAY_SLOT<=x+w){
     if(hover(s,xx,0,TRAY_SLOT,H)||target==n)ui_fill(s->cr,xx,7,TRAY_SLOT,TRAY_SLOT,6,target==n?cfg_color(C_SELECTED):card);
     if(target==n)ui_outline(s->cr,xx,7,TRAY_SLOT,TRAY_SLOT,6,1.2,accent);
     color(s->cr,fg);cairo_set_line_width(s->cr,1.6);cairo_move_to(s->cr,xx+8,H/2+2);cairo_line_to(s->cr,xx+13,H/2-3);cairo_line_to(s->cr,xx+18,H/2+2);cairo_stroke(s->cr);
   }
   if(source>=0&&s->inside){ui_fill(s->cr,s->px-12,s->py-12,24,24,6,card);tray_draw(s->cr,source,s->px-9,s->py-9,18);}
 }
 else if(id>=M_PLUGIN){label(h,cfg_plugin_label(id),x+6,0,H,12,0,fg);}
 cairo_restore(s->cr);
}
void sangui_shm_module_reset(uint64_t h){struct host*s=host(h);s->module_count=0;s->task_hit_count=0;memset(s->module_w,0,sizeof s->module_w);}
static bool spawn_command(const char*cmd){
 if(!cmd||!*cmd)return false;GError*err=NULL;gchar**argv=NULL;gint argc=0;bool ok=false;
 if(g_shell_parse_argv(cmd,&argc,&argv,&err)&&argc>0)ok=g_spawn_async(NULL,argv,NULL,G_SPAWN_SEARCH_PATH,NULL,NULL,NULL,&err);
 g_strfreev(argv);if(err){fprintf(stderr,"sangui: %s\n",err->message);g_error_free(err);}return ok;
}
int32_t sangui_shm_panel_click(uint64_t h){
 struct host*s=host(h);int x=s->click_x;s->popup_x=-1;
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
   if(ti>=0){const char*dest=s->task_hits[ti].key;
     if(s->task_dragged||abs(s->press_x-x)>8)taskbar_move(s->pressed_task,dest);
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
   if(id==M_WORKSPACES&&dx>=4){int j=(dx-4)/36;if(j<ipc_count())ipc_focus(j);}
   
   if(id>=M_PLUGIN)spawn_command(cfg_plugin_command(id));
   return 0;
 }
 return 0;
}
int32_t sangui_shm_popup_center(uint64_t h,int32_t mode){
 struct host*s=host(h);
 if(mode==1)return s->width/2;
 if(mode==10&&s->hover_task_x>=0)return s->hover_task_x;
 if((mode==4||mode==8)&&s->popup_x>=0)return s->popup_x;
 int want=mode==1?M_START:mode==2?M_RUNNER:mode==3?M_SETTINGS:mode==4||mode==6?M_TRAY:0;
 if(mode==6)s->popup_x=-1;
 for(int i=0;i<s->module_count;i++)if(s->module_id[i]==want&&s->module_w[i]>0){
   if(want==M_TRAY){int offset=tray_count()*TRAY_SLOT;if(offset+TRAY_SLOT<=s->module_w[i])return s->module_x[i]+offset+TRAY_SLOT/2;}
   else return s->module_x[i]+s->module_w[i]/2;
 }
 return s->width/2;
}
static int module_pos(int id){for(int i=0;i<cfg_nmodules();i++)if(cfg_module(i)==id)return i;return -1;}
static const char*module_title(int id){
 const char*n[]={NULL,"Workspaces","Start","Open windows","Window layout","Keyboard language","Clock","Settings","System tray","Flexible space","Screenshot","Quick run"};
 return id>=1&&id<=M_RUNNER?n[id]:cfg_module_name(id);
}
static const char*module_short(int id){
 const char*n[]={NULL,"Spaces","Start","Tasks","Layout","Language","Clock","Settings","Tray","Spacer","Shot","Quick run"};
 return id>=1&&id<=M_RUNNER?n[id]:cfg_plugin_label(id);
}
static void widget_symbol(struct host*s,int id,int x,int y){
 uint32_t fg=cfg_color(C_TEXT),a=cfg_color(C_ACCENT);
 if(id==M_START)ui_mark(s->cr,x,y,18,a);
 else if(id==M_RUNNER)ui_search(s->cr,x,y,fg);
 else if(id==M_SETTINGS)ui_sliders(s->cr,x,y,fg);
 else if(id==M_WORKSPACES){for(int i=0;i<3;i++)ui_fill(s->cr,x+i*7,y+3,5,12,2,i==1?a:fg);}
 else if(id==M_TASKS){for(int i=0;i<2;i++)ui_fill(s->cr,x+i*10,y+2,8,14,2,i==0?fg:cfg_color(C_MUTED));}
 else if(id==M_TRAY){for(int i=0;i<3;i++)ui_fill(s->cr,x+i*7,y+6,5,5,2,fg);}
 else if(id==M_WM_LAYOUT){ui_fill(s->cr,x,y+2,8,14,1,a);ui_fill(s->cr,x+10,y+2,8,6,1,fg);ui_fill(s->cr,x+10,y+10,8,6,1,fg);}
 else if(id==M_CLOCK){ui_outline(s->cr,x+1,y+1,16,16,8,1.3,fg);ui_fill(s->cr,x+8,y+4,2,7,1,fg);ui_fill(s->cr,x+8,y+9,5,2,1,fg);}
 else if(id==M_LANGUAGE)ui_center(s->cr,"EN",x-1,y,20,18,11,1,fg);
 else ui_center(s->cr,id==M_SPACER?"···":"+ ",x-1,y,20,18,13,1,fg);
}
int32_t sangui_shm_designer_active(uint64_t h){return host(h)->settings_tab==0;}
int32_t sangui_shm_designer_module_id(int32_t i){return cfg_module(i);}
int32_t sangui_shm_designer_library_count(void){return 10+cfg_plugin_count();}
int32_t sangui_shm_designer_library_id(int32_t i){const int ids[]={M_WORKSPACES,M_START,M_RUNNER,M_TASKS,M_WM_LAYOUT,M_LANGUAGE,M_CLOCK,M_TRAY,M_SPACER,M_SETTINGS};return i>=0&&i<10?ids[i]:i>=10&&i<10+cfg_plugin_count()?M_PLUGIN+i-10:0;}
int32_t sangui_shm_designer_zone_scroll(uint64_t h,int32_t z){return host(h)->widget_scroll[z];}
int32_t sangui_shm_designer_library_scroll(uint64_t h){return host(h)->widget_library_scroll;}
void sangui_shm_designer_begin(uint64_t h){
 struct host*s=host(h);s->widget_hits_count=0;int ox=settings_origin(s);cairo_save(s->cr);cairo_translate(s->cr,ox,0);
 ui_text(s->cr,"Panel layout",20,108,28,15,1,cfg_color(C_TEXT));
 ui_text(s->cr,"Changes apply immediately",144,108,28,11,0,cfg_color(C_MUTED));
 ui_fill(s->cr,510,108,70,26,6,cfg_color(C_CARD));ui_center(s->cr,"Undo",510,108,70,26,12,1,cfg_panel_undo_available()?cfg_color(C_TEXT):cfg_color(C_MUTED));
 ui_text(s->cr,"Widget library",20,274,28,15,1,cfg_color(C_TEXT));
 ui_text(s->cr,"Drag to panel or click to select",166,274,28,11,0,cfg_color(C_MUTED));
}
void sangui_shm_designer_zone(uint64_t h,int32_t z,int32_t x,int32_t y,int32_t w,int32_t height){
 struct host*s=host(h);bool hot=s->widget_dragged&&widget_zone_at(s,s->px,s->py)==z;
 ui_fill(s->cr,x,y,w,height,9,cfg_color(C_PANEL));ui_outline(s->cr,x,y,w,height,9,hot?2:1,hot?cfg_color(C_ACCENT):cfg_color(C_LINE));
 const char*names[]={"LEFT","CENTER","RIGHT"};ui_text(s->cr,names[z],x+9,y+3,20,11,1,s->widget_dragged&&!s->pressed_widget&&s->widget_zone==z?cfg_color(C_ACCENT):cfg_color(C_MUTED));
}
void sangui_shm_designer_zone_count(uint64_t h,int32_t z,int32_t n){
 struct host*s=host(h);if(!n)ui_center(s->cr,"Drop widgets here",20+z*188,178,184,40,12,0,cfg_color(C_MUTED));
 if(n>6){char buf[32];snprintf(buf,sizeof buf,"%d–%d / %d",s->widget_scroll[z]+1,MIN(n,s->widget_scroll[z]+6),n);ui_center(s->cr,buf,20+z*188+98,143,80,20,10,0,cfg_color(C_MUTED));}
}
void sangui_shm_designer_module(uint64_t h,int32_t id,int32_t z,int32_t x,int32_t y,int32_t w,int32_t height){
 struct host*s=host(h);int ox=settings_origin(s),mx=s->px-ox;
 if(s->widget_hits_count<32)s->widget_hits[s->widget_hits_count++]=(struct widget_hit){id,z,x+ox,y,w,height};
 bool selected=s->widget_selected==id,hot=hover(s,x+ox,y,w,height),faded=s->widget_dragged&&s->pressed_widget==id;
 if(faded)cairo_push_group(s->cr);
 ui_fill(s->cr,x,y,w,height,7,z<0?cfg_color(C_CARD):selected?cfg_color(C_SELECTED):cfg_color(C_CARD));
 if(selected||hot)ui_outline(s->cr,x+.5,y+.5,w-1,height-1,7,1,selected?cfg_color(C_ACCENT):cfg_color(C_MUTED));
 if(z>=0){widget_symbol(s,id,x+(w-18)/2,y+5);ui_center(s->cr,module_short(id),x,y+23,w,17,10,0,cfg_color(C_TEXT));}
 else {widget_symbol(s,id,x+9,y+9);cairo_save(s->cr);cairo_rectangle(s->cr,x+32,y,w-35,height);cairo_clip(s->cr);ui_text(s->cr,module_short(id),x+34,y+4,23,12,1,cfg_color(C_TEXT));ui_text(s->cr,module_pos(id)>=0?"On panel":"Available",x+34,y+25,20,10,0,cfg_color(C_MUTED));cairo_restore(s->cr);}
 if(faded){cairo_pop_group_to_source(s->cr);cairo_paint_with_alpha(s->cr,.38);}
 if(z>=0&&s->widget_dragged&&id!=s->pressed_widget&&hot)ui_fill(s->cr,mx<x+w/2?x-2:x+w,y+1,2,height-2,1,cfg_color(C_ACCENT));
}
void sangui_shm_designer_end(uint64_t h){
 struct host*s=host(h);int id=s->widget_selected,ox=settings_origin(s);bool on=module_pos(id)>=0;
 ui_fill(s->cr,20,436,560,112,9,cfg_color(C_PANEL));ui_outline(s->cr,20,436,560,112,9,1,cfg_color(C_LINE));
 if(id){ui_text(s->cr,module_title(id),34,442,30,15,1,cfg_color(C_TEXT));const char*zone[]={"Left","Center","Right"};
   char width[32];int w=cfg_widget_width(id);if(w)snprintf(width,sizeof width,"%d px",w);else strcpy(width,"Auto");
   ui_text(s->cr,"Zone",34,480,28,12,0,cfg_color(C_MUTED));ui_fill(s->cr,84,480,102,28,6,cfg_color(C_CARD));ui_center(s->cr,zone[cfg_zone(id)],84,480,102,28,12,1,cfg_color(C_TEXT));
   ui_text(s->cr,"Min width",204,480,28,12,0,cfg_color(C_MUTED));ui_fill(s->cr,280,480,92,28,6,cfg_color(C_CARD));ui_center(s->cr,width,280,480,92,28,12,1,cfg_color(C_TEXT));
   ui_fill(s->cr,450,480,112,28,6,on?cfg_color(C_CARD):cfg_color(C_ACCENT));ui_center(s->cr,on?"Remove":"Add",450,480,112,28,12,1,on?cfg_color(C_TEXT):cfg_color(C_ON_ACCENT));
   ui_text(s->cr,"Drag the widget to change its position or use Zone.",34,516,22,11,0,cfg_color(C_MUTED));
 }else {ui_text(s->cr,"Select a widget to configure",34,455,30,15,1,cfg_color(C_TEXT));ui_text(s->cr,"Drag a zone heading to swap groups. Drop outside to cancel.",34,489,24,12,0,cfg_color(C_MUTED));}
 if(s->widget_dragged&&s->pressed_widget&&s->inside){int x=s->px-ox,y=s->py;ui_fill(s->cr,x-29,y-19,58,38,7,cfg_color(C_CARD));ui_outline(s->cr,x-29,y-19,58,38,7,1.4,cfg_color(C_ACCENT));widget_symbol(s,s->pressed_widget,x-9,y-15);ui_center(s->cr,module_short(s->pressed_widget),x-29,y+3,58,16,10,0,cfg_color(C_TEXT));}
 if(s->widget_dragged&&!s->pressed_widget&&s->widget_zone>=0&&s->inside){int x=s->px-ox,y=s->py;const char*names[]={"Left","Center","Right"};ui_fill(s->cr,x-38,y-15,76,30,7,cfg_color(C_CARD));ui_outline(s->cr,x-38,y-15,76,30,7,1.3,cfg_color(C_ACCENT));ui_center(s->cr,names[s->widget_zone],x-38,y-15,76,30,12,1,cfg_color(C_TEXT));}
 cairo_restore(s->cr);
}
static void toggle_pill(struct host*s,int x,int y,bool on){
 ui_fill(s->cr,x,y,38,22,11,on?cfg_color(C_ACCENT):cfg_color(C_LINE));
 ui_fill(s->cr,x+(on?19:3),y+3,16,16,8,on?cfg_color(C_ON_ACCENT):cfg_color(C_MUTED));
}
void sangui_shm_settings(uint64_t h){
 struct host*s=host(h);int actual_width=s->width,original_x=s->px,origin=settings_origin(s);bool wide=actual_width>=780;
 uint32_t fg=cfg_color(C_TEXT),accent=cfg_color(C_ACCENT),card=cfg_color(C_CARD),muted=cfg_color(C_MUTED);
 const char*tabs[]={"Panel","Themes",wide?"Appearance":"Look",wide?"Language":"Lang","Tray","Plugins",wide?"Transparency":"Opacity",wide?"Wallpaper":"Wall"};
 if(wide){
   ui_fill(s->cr,0,0,180,s->height,0,cfg_color(C_PANEL));ui_fill(s->cr,179,0,1,s->height,0,cfg_color(C_LINE));
   ui_mark(s->cr,18,18,28,accent);ui_text(s->cr,"Settings",54,14,38,19,1,fg);
   for(int i=0;i<8;i++){int yy=84+i*44;if(i==s->settings_tab||hover(s,12,yy,160,40))ui_fill(s->cr,12,yy,160,40,9,i==s->settings_tab?cfg_color(C_SELECTED):cfg_color(C_HOVER));if(i==s->settings_tab)ui_fill(s->cr,12,yy+8,3,24,1,accent);ui_text(s->cr,tabs[i],28,yy,40,14,i==s->settings_tab,fg);}
 }
 cairo_save(s->cr);cairo_translate(s->cr,origin,0);s->width=600;s->px-=origin;
 const char*titles[]={"Panel designer","Themes","Appearance","Keyboard language","System tray","Local plugins","Transparency","Wallpaper"};
 const char*descriptions[]={"Arrange your panel","Choose a fixed color palette","Make the shell yours","Choose how layouts are displayed","Organize visible and hidden icons","Manage installed local widgets","Adjust surface opacity","Choose a background and adaptive colors"};
 if(wide){ui_text(s->cr,titles[s->settings_tab],20,12,30,22,1,fg);ui_text(s->cr,descriptions[s->settings_tab],20,40,22,12,0,muted);}
 else section_header(s,titles[s->settings_tab],descriptions[s->settings_tab]);
 if(!wide)for(int i=0;i<8;i++){int x=20+i*70;ui_fill(s->cr,x,70,66,36,9,s->settings_tab==i?cfg_color(C_SELECTED):card);
   if(s->settings_tab==i)ui_outline(s->cr,x,70,66,36,9,1.3,accent);
   ui_center(s->cr,tabs[i],x,70,66,36,11,s->settings_tab==i,fg);}
 if(s->settings_tab==0){
   /* The Blood layout emits the constructor after the shared window chrome. */
 }else if(s->settings_tab==1){
   ui_text(s->cr,"Local palettes",20,116,28,15,1,fg);
   for(int j=0;j<settings_rows(s)&&j+s->settings_scroll<cfg_theme_count();j++){
     int i=j+s->settings_scroll,y=164+j*40;bool active=!strcmp(cfg_theme(),cfg_theme_at(i));
     ui_fill(s->cr,20,y,560,36,9,active?cfg_color(C_SELECTED):hover(s,20,y,560,36)?cfg_color(C_HOVER):card);
     if(active||s->selected==i)ui_outline(s->cr,20,y,560,36,9,1.3,accent);
     ui_text(s->cr,cfg_theme_at(i),34,y,36,14,active,fg);
     for(int k=0;k<4;k++)ui_fill(s->cr,430+k*24,y+8,20,20,6,cfg_theme_swatch(i,k));
     if(active)ui_center(s->cr,"✓",548,y,24,36,16,1,accent);
   }
 }else if(s->settings_tab==2){
   const char*b=cfg_background();char*name=g_path_get_basename(*b?b:"None");
   const char*titles[]={"Menu background","Panel labels","Animations","App dock alignment","Quick run position","Panel padding","Widget gap","Window preview delay"};
   char pad[32],gap[32],delay[32];snprintf(delay,sizeof delay,"%d ms",cfg_preview_delay());snprintf(pad,sizeof pad,"%d px",cfg_padding());snprintf(gap,sizeof gap,"%d px",cfg_gap());
   const char*z[]={"Left","Center","Right"};const char*values[]={name,cfg_labels()?"Show text":"Icons only",cfg_motion()?"On":"Reduced motion",z[cfg_dock_zone()],cfg_runner_bottom()?"Bottom":"Center",pad,gap,delay};
   for(int i=0;i<8;i++){int y=128+i*50;ui_fill(s->cr,20,y,560,48,10,i==s->selected?cfg_color(C_SELECTED):hover(s,20,y,560,48)?cfg_color(C_HOVER):card);
     ui_text(s->cr,titles[i],36,y,48,14,1,fg);cairo_save(s->cr);cairo_rectangle(s->cr,304,y,228,48);cairo_clip(s->cr);ui_text(s->cr,values[i],304,y,48,14,0,muted);cairo_restore(s->cr);ui_center(s->cr,"›",534,y,34,48,20,0,muted);
   }g_free(name);
 }else if(s->settings_tab==3){
   ui_text(s->cr,"Keyboard layout display",24,126,30,18,1,fg);
   const char*formats[]={"Full layout name","Two letters (EN / RU)","Layout flag"};
   const char*examples[]={"English (US)","EN","Flag when known"};
   for(int i=0;i<3;i++){int y=168+i*68;bool active=cfg_lang_mode()==i;
     ui_fill(s->cr,20,y,560,56,12,active?cfg_color(C_SELECTED):card);if(active||s->selected==i)ui_outline(s->cr,20,y,560,56,12,1.5,accent);
     ui_text(s->cr,formats[i],36,y+4,24,15,1,fg);ui_text(s->cr,examples[i],36,y+28,23,12,0,muted);
     ui_outline(s->cr,540,y+17,22,22,11,1.5,accent);if(active)ui_fill(s->cr,546,y+23,10,10,5,accent);
   }ui_text(s->cr,"Changes apply once and persist. The panel indicator is passive.",20,398,32,13,0,muted);
 }else if(s->settings_tab==4){
   char a[80],b[80];snprintf(a,sizeof a,"%d visible icons",tray_group_count(0));snprintf(b,sizeof b,"%d hidden icons",tray_group_count(1));
   ui_fill(s->cr,20,134,272,74,14,card);ui_fill(s->cr,308,134,272,74,14,card);ui_text(s->cr,a,36,134,74,18,1,fg);ui_text(s->cr,b,324,134,74,18,1,fg);
   ui_fill(s->cr,20,232,560,48,12,accent);ui_center(s->cr,"Manage tray icons",20,232,560,48,15,1,cfg_color(C_ON_ACCENT));ui_text(s->cr,"Drag icons between visible and hidden groups or reorder.",20,296,30,13,0,muted);
 }else if(s->settings_tab==5){
   ui_text(s->cr,"Local plugin modules",20,124,32,18,1,fg);
   for(int i=0;i<settings_rows(s)&&i+s->settings_scroll<cfg_plugin_count();i++){int id=M_PLUGIN+i+s->settings_scroll,y=164+i*40;ui_fill(s->cr,20,y,560,36,9,card);toggle_pill(s,30,y+7,module_pos(id)>=0);ui_text(s->cr,cfg_module_name(id),90,y,36,14,0,fg);}
   if(!cfg_plugin_count())ui_text(s->cr,"No local plugins installed. See the plugin API in the README.",20,176,32,14,0,muted);
 }else if(s->settings_tab==6){
   const char*presets[]={"Soft","Opaque"};
   ui_text(s->cr,"Surface transparency",20,116,32,18,1,fg);
   ui_fill(s->cr,20,156,560,44,10,card);ui_text(s->cr,"Preset",36,156,44,14,1,fg);ui_text(s->cr,presets[cfg_effect_preset()],360,156,44,14,0,fg);ui_center(s->cr,"›",534,156,34,44,20,0,muted);
   const char*names[]={"Panel","Start","Quick run","Settings","Tray & menus"};
   for(int i=0;i<5;i++){int y=212+i*56;char value[16];snprintf(value,sizeof value,"%d%%",cfg_surface_opacity(i));ui_fill(s->cr,20,y,560,48,9,card);if(s->selected==i+1)ui_outline(s->cr,20,y,560,48,9,1,accent);
     ui_text(s->cr,names[i],36,y,48,14,1,fg);ui_fill(s->cr,336,y+15,100,18,8,cfg_color(C_BG));ui_fill(s->cr,336,y+15,cfg_surface_opacity(i),18,8,accent);ui_center(s->cr,"−",448,y,32,48,17,1,fg);ui_center(s->cr,value,480,y,48,48,13,1,fg);ui_center(s->cr,"+",528,y,36,48,17,1,fg);
   }
   ui_text(s->cr,"Text and icons keep their own opacity.",20,s->height-55,22,12,0,muted);
 }else{
   int preview_height=wallpaper_preview_height(s),delta=preview_height-224;
   char*path=cfg_wallpaper_path();ui_text(s->cr,"Selected image",20,112,30,15,1,fg);
   ui_fill(s->cr,20,146,560,preview_height,10,card);if(path){cairo_save(s->cr);cairo_rectangle(s->cr,24,150,552,preview_height-8);cairo_clip(s->cr);wallpaper_draw(s->cr,path,24,150,552,preview_height-8,1);cairo_restore(s->cr);}else ui_center(s->cr,"Wallpaper file unavailable",20,146,560,preview_height,14,0,muted);g_free(path);
   char*name=g_path_is_absolute(cfg_wallpaper_name())?g_path_get_basename(cfg_wallpaper_name()):g_strdup(cfg_wallpaper_name());
   ui_fill(s->cr,20,378+delta,560,36,8,card);ui_text(s->cr,name,34,378+delta,36,14,1,fg);ui_center(s->cr,"Next ›",480,378+delta,88,36,13,1,fg);g_free(name);
   const char*labels[]={"Manage desktop wallpaper","Automatic wallpaper palette","Auto-export Hyprland theme"};
   int values[]={cfg_wallpaper_managed(),cfg_auto_palette(),cfg_theme_export_enabled()};
   for(int i=0;i<3;i++){int y=422+delta+i*38;toggle_pill(s,26,y+6,values[i]);ui_text(s->cr,labels[i],78,y,34,13,0,fg);}
   for(int j=0;j<7;j++)ui_fill(s->cr,344+j*28,536+delta,24,24,5,cfg_color(j));
   ui_fill(s->cr,20,538+delta,280,32,8,card);ui_center(s->cr,"Export Hyprland theme now",20,538+delta,280,32,12,1,fg);
   ui_text(s->cr,export_status>0?"Exported to sangui/generated/":export_status<0?"Theme export failed":"Generated files are separate from your compositor config.",20,s->height-55,22,11,0,muted);
 }
 footer(s,"Tab View  ·  Enter Select  ·  ↑ ↓ Move  ·  Esc close");
 s->width=actual_width;s->px=original_x;cairo_restore(s->cr);
 if(s->toplevel||actual_width>=780){ui_fill(s->cr,actual_width-44,8,36,36,8,hover(s,actual_width-44,8,36,36)?cfg_color(C_HOVER):cfg_color(C_CARD));ui_center(s->cr,"×",actual_width-44,8,36,36,22,0,fg);}
}
static void settings_scroll_to(struct host*s){
 int max=settings_total(s),rows=settings_rows(s);
 if(max<1){s->selected=0;return;}
 if(s->selected>=max)s->selected=max-1;if(s->selected<0)s->selected=0;
 if(s->selected<s->settings_scroll)s->settings_scroll=s->selected;
 if(s->selected>=s->settings_scroll+rows)s->settings_scroll=s->selected-rows+1;
}
static void appearance_change(int i){if(i==0)cfg_next_bg();else if(i==1)cfg_toggle_labels();else if(i==2)cfg_toggle_motion();else if(i==3)cfg_cycle_dock_zone();else if(i==4)cfg_toggle_runner_position();else if(i==5)cfg_cycle_padding();else if(i==6)cfg_cycle_gap();else if(i==7)cfg_cycle_preview_delay();}
int32_t sangui_shm_settings_event(uint64_t h,int32_t event){
 struct host*s=host(h);
 if(event&KEY){
   if(s->keycode==6){s->settings_tab=(s->settings_tab+1)%8;s->settings_scroll=s->selected=0;transition(s);return 1;}
   if(s->settings_tab==0){
      int n=sangui_shm_designer_library_count(),i=0;while(i<n&&sangui_shm_designer_library_id(i)!=s->widget_selected)i++;
      if(i>=n)i=0;
      if(s->keycode==2||s->keycode==3){i=CLAMP(i+(s->keycode==2?-1:1),0,n-1);s->widget_selected=sangui_shm_designer_library_id(i);if(i<s->widget_library_scroll||i>=s->widget_library_scroll+10)s->widget_library_scroll=(i/5)*5;return 1;}
      int id=s->widget_selected?s->widget_selected:sangui_shm_designer_library_id(i);s->widget_selected=id;
      if(s->keycode==1){if(module_pos(id)>=0)cfg_remove_widget(id);else cfg_place_widget(id,cfg_zone(id),0);return 1;}
      if(s->keycode==4||s->keycode==5){cfg_place_widget(id,(cfg_zone(id)+(s->keycode==4?2:1))%3,0);return 1;}
      return 0;
   }
   if(s->keycode==2||s->keycode==3){s->selected+=s->keycode==2?-1:1;settings_scroll_to(s);transition(s);return 1;}
   if(s->settings_tab==6&&(s->keycode==4||s->keycode==5)&&s->selected>0){cfg_change_opacity(s->selected-1,s->keycode==4?-5:5);return 1;}
   if(s->keycode==1){if(s->settings_tab==1){cfg_set_theme(s->selected);icons_clear();}else if(s->settings_tab==2)appearance_change(s->selected);else if(s->settings_tab==3)cfg_set_lang(s->selected);else if(s->settings_tab==4)return 2;else if(s->settings_tab==5)cfg_toggle(M_PLUGIN+s->selected);else if(s->settings_tab==6){if(s->selected==0)cfg_cycle_effect_preset();else cfg_change_opacity(s->selected-1,5);}
      else{if(s->selected==0)cfg_next_wallpaper();else if(s->selected==1)cfg_toggle_wallpaper();else if(s->selected==2)cfg_toggle_auto_palette();else if(s->selected==3)cfg_toggle_theme_export();else export_requested=true;}return 1;}
 }
 if(!(event&CLICK)||s->click_button!=0x110)return 0;
 int x=s->click_x,y=s->click_y,origin=settings_origin(s);
 if((s->toplevel||s->width>=780)&&x>=s->width-44&&y>=8&&y<44&&!s->pressed_widget){s->pending|=CLOSED;return 0;}
 if(s->width>=780&&x>=12&&x<172&&y>=84&&y<436&&!s->pressed_widget){s->settings_tab=(y-84)/44;s->settings_scroll=s->selected=0;return 1;}
 x-=origin;
 if(s->width<780&&y>=70&&y<106&&x>=20&&x<584&&!s->pressed_widget){s->settings_tab=(x-20)/70;s->settings_scroll=s->selected=0;transition(s);return 1;}
 if(s->settings_tab==0){
   int pressed=s->pressed_widget,z=widget_zone_at(s,s->click_x,y),hit=widget_hit_at(s,s->click_x,y),origin_zone=s->widget_zone;
   bool drag=s->widget_dragged||abs(s->press_x-s->click_x)>6||abs(s->press_y-y)>6;s->pressed_widget=0;s->widget_dragged=false;s->widget_zone=-1;
   if(drag&&pressed){if(z>=0){int before=0;
     if(hit>=0&&s->widget_hits[hit].z>=0){struct widget_hit*r=&s->widget_hits[hit];before=r->id;if(s->click_x>=r->x+r->w/2){before=0;for(int i=hit+1;i<s->widget_hits_count;i++)if(s->widget_hits[i].z==z){before=s->widget_hits[i].id;break;}}}
     if(before!=pressed&&cfg_place_widget(pressed,z,before)==0){s->widget_selected=pressed;return 1;}
   }return 0;}
   if(drag&&origin_zone>=0&&z>=0&&origin_zone!=z){cfg_swap_zones(origin_zone,z);return 1;}
   if(hit>=0){s->widget_selected=s->widget_hits[hit].id;return 1;}
   if(y>=108&&y<134&&x>=510&&x<580){cfg_panel_undo();return 1;}
   int id=s->widget_selected;if(!id)return 0;
   if(y>=480&&y<508){if(x>=84&&x<186){cfg_place_widget(id,(cfg_zone(id)+1)%3,0);return 1;}
     if(x>=280&&x<372){cfg_cycle_widget_width(id);return 1;}if(x>=450&&x<562){if(module_pos(id)>=0)cfg_remove_widget(id);else cfg_place_widget(id,cfg_zone(id),0);return 1;}}
   return 0;
 }
 if(s->settings_tab==1&&y>=164&&y<164+settings_rows(s)*40){int i=(y-164)/40+s->settings_scroll;if(i<cfg_theme_count()){cfg_set_theme(i);icons_clear();s->selected=i;return 1;}}
 if(s->settings_tab==2&&y>=128&&y<528){int i=(y-128)/50;if(i>=0&&i<8){appearance_change(i);s->selected=i;return 1;}}
 if(s->settings_tab==3&&y>=168&&y<372){int i=(y-168)/68;if(i<3){cfg_set_lang(i);s->selected=i;return 1;}}
 if(s->settings_tab==4&&y>=232&&y<280)return 2;
 if(s->settings_tab==7){
   y-=wallpaper_preview_height(s)-224;
   if(y>=378&&y<414){cfg_next_wallpaper();s->selected=0;return 1;}
   if(y>=422&&y<536){int i=(y-422)/38;if(i==0)cfg_toggle_wallpaper();else if(i==1)cfg_toggle_auto_palette();else if(i==2)cfg_toggle_theme_export();s->selected=i+1;return 1;}
   if(y>=538&&y<570&&x<300){export_requested=true;s->selected=4;return 1;}
 }
 if(s->settings_tab==6&&y>=156&&y<200){cfg_cycle_effect_preset();s->selected=0;return 1;}
 if(s->settings_tab==6&&y>=212&&y<492){int row=(y-212)/56;s->selected=row+1;if(x>=448)cfg_change_opacity(row,x<480?-5:x>=528?5:0);return 1;}
 if(s->settings_tab==5&&x<85&&y>=164&&y<164+settings_rows(s)*40){int i=(y-164)/40+s->settings_scroll;if(i<cfg_plugin_count()){cfg_toggle(M_PLUGIN+i);return 1;}}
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
 int n=tray_menu_count();if(!n)return 38;if(n>12)return 12*26+12;
 int height=12;for(int i=0;i<n;i++)height+=tray_menu_row_height(i);return height;
}
void sangui_shm_tray_menu(uint64_t h){
 struct host*s=host(h);int n=tray_menu_count(),w=s->width,y=6;
 for(int i=s->tray_menu_offset;i<n&&i<s->tray_menu_offset+12;i++){
   int row=tray_menu_row_height(i);if(y+row>s->height-6)break;
   bool enabled=tray_menu_enabled(i),selected=i==s->selected;
   if(tray_menu_separator(i)){ui_fill(s->cr,12,y+3,w-24,1,0,cfg_color(C_LINE));y+=row;continue;}
   if(enabled&&(selected||hover(s,6,y,w-12,row)))ui_fill(s->cr,6,y,w-12,row,6,cfg_color(C_HOVER));
   int state=tray_menu_toggle(i);
   if(state>=0){ui_outline(s->cr,12,y+6,13,13,3,1.3,cfg_color(C_MUTED));if(state){color(s->cr,cfg_color(C_TEXT));cairo_set_line_width(s->cr,1.6);cairo_move_to(s->cr,14,y+12);cairo_line_to(s->cr,17,y+15);cairo_line_to(s->cr,23,y+8);cairo_stroke(s->cr);}}
   cairo_save(s->cr);cairo_rectangle(s->cr,34,y,w-57,row);cairo_clip(s->cr);
   ui_text(s->cr,tray_menu_label(i),34,y,row,13,0,enabled?cfg_color(C_TEXT):cfg_color(C_MUTED));cairo_restore(s->cr);
   if(tray_menu_submenu(i))ui_center(s->cr,"›",w-24,y,16,row,16,1,cfg_color(C_MUTED));
   y+=row;
 }
 if(!n)ui_center(s->cr,"No actions available",8,0,w-16,s->height,12,0,cfg_color(C_MUTED));
}
int32_t sangui_shm_tray_menu_event(uint64_t h,int32_t event){
 struct host*s=host(h);int n=tray_menu_count(),pick=-1;
 if(event&KEY){
   if(s->keycode==1||s->keycode==5)pick=s->selected;
   else if(s->keycode==4&&!tray_menu_back()){s->selected=s->tray_menu_offset=0;return 0;}
   else if(s->keycode==2||s->keycode==3){int d=s->keycode==2?-1:1;
     for(int i=s->selected+d;i>=0&&i<n;i+=d)if(!tray_menu_separator(i)&&tray_menu_enabled(i)){s->selected=i;break;}
     if(s->selected<s->tray_menu_offset)s->tray_menu_offset=s->selected;
     if(s->selected>=s->tray_menu_offset+12)s->tray_menu_offset=s->selected-11;
   }
 }
 if((event&CLICK)&&s->click_button==0x110)pick=tray_menu_pick(s,s->click_x,s->click_y);
 if(pick>=0&&pick<n&&tray_menu_enabled(pick)&&!tray_menu_separator(pick)){
   bool sub=tray_menu_submenu(pick);int r=tray_menu_select(pick);if(sub)s->selected=s->tray_menu_offset=0;return r;
 }return 0;
}
void sangui_shm_tray_menu_close(void){tray_menu_close();}

int32_t sangui_shm_screenshot(int32_t mode,int32_t copy){return screenshot_run(mode,copy!=0);}
void sangui_shm_screenshot_menu(uint64_t h){
 struct host*s=host(h);section_header(s,"Screenshot","Choose what to capture");
 const char*labels[]={"Select a region","Entire screen(s)"};
 for(int i=0;i<2;i++){int y=70+i*48;bool sel=i==s->selected;ui_fill(s->cr,16,y,328,42,11,sel?cfg_color(C_SELECTED):hover(s,16,y,328,42)?cfg_color(C_HOVER):cfg_color(C_CARD));
 if(sel)ui_outline(s->cr,16,y,328,42,11,1.4,cfg_color(C_ACCENT));
 ui_text(s->cr,labels[i],34,y,42,15,1,cfg_color(C_TEXT));ui_center(s->cr,"›",308,y,28,42,19,0,cfg_color(C_MUTED));}
 toggle_pill(s,24,170,s->screenshot_copy);ui_text(s->cr,"Copy PNG to clipboard",78,160,40,13,0,cfg_color(C_TEXT));
 footer(s,"Pictures/Screenshots  ·  Space toggles copy");
}

int32_t sangui_shm_screenshot_event(uint64_t h,int32_t event){
 struct host*s=host(h);
 if(event&KEY){if(s->keycode==7){s->screenshot_copy=!s->screenshot_copy;return 0;}if(s->keycode==2||s->keycode==3){s->selected=1-s->selected;transition(s);return 0;}if(s->keycode==1)return screenshot_spawn(s->selected+1,s->screenshot_copy)==0?1:0;}
 if(!(event&CLICK)||s->click_button!=0x110||s->click_x<16||s->click_x>=344)return 0;
 if(s->click_y>=160&&s->click_y<194){s->screenshot_copy=!s->screenshot_copy;return 0;}
 int mode=s->click_y>=70&&s->click_y<112?1:s->click_y>=118&&s->click_y<160?2:0;
 return mode&&screenshot_spawn(mode,s->screenshot_copy)==0?1:0;
}

void sangui_shm_header_rule(uint64_t h){struct host*s=host(h);ui_fill(s->cr,16,0,s->width-32,2,1,cfg_color(C_ACCENT));}
int32_t sangui_shm_parse_int(const uint8_t*t,uint64_t n){if(!n||n>5)return 0;int v=0;for(uint64_t i=0;i<n;i++){if(t[i]<'0'||t[i]>'9')return 0;v=v*10+t[i]-'0';}return v;}

void sangui_shm_tray_preview(void){tray_menu_preview();}

void sangui_shm_tray_overflow(uint64_t h){
 struct host*s=host(h);int cols=overflow_cols(s),rows=(s->height-2*TRAY_PAD-18)/TRAY_CELL,n=tray_group_count(1);
 if(!n){ui_center(s->cr,"No hidden icons",4,0,s->width-8,s->height,12,0,cfg_color(C_MUTED));return;}
 int source=s->tray_dragged?tray_token_index(1,s->pressed_tray):-1,target=overflow_slot(s,s->px,s->py);
 for(int j=0;j<rows*cols&&j+s->tray_scroll[1]<n;j++){
   int i=j+s->tray_scroll[1],x=TRAY_PAD+j%cols*TRAY_CELL,y=TRAY_PAD+j/cols*TRAY_CELL;
   if(hover(s,x,y,TRAY_CELL,TRAY_CELL))ui_fill(s->cr,x+1,y+1,30,30,6,cfg_color(C_HOVER));
   if(s->tray_keyboard&&i==s->selected)ui_outline(s->cr,x+1,y+1,30,30,6,1.3,cfg_color(C_TEXT));
   if(i==source){cairo_push_group(s->cr);tray_draw_group(s->cr,1,i,x+7,y+7,18);cairo_pop_group_to_source(s->cr);cairo_paint_with_alpha(s->cr,.32);}
   else tray_draw_group(s->cr,1,i,x+7,y+7,18);
   if(source>=0&&target==i&&target!=source)ui_fill(s->cr,x+(source<target?30:0),y+3,2,26,1,cfg_color(C_ACCENT));
 }
 if(source>=0&&s->inside){ui_fill(s->cr,s->px-12,s->py-12,24,24,6,cfg_color(C_CARD));tray_draw_group(s->cr,1,source,s->px-9,s->py-9,18);}
 int bar_y=s->height+6;int bar_slot=s->popup_parent?tray_panel_slot(s->popup_parent,s->popup_left+s->px,s->py-bar_y):-1;
 const char*name=source>=0&&bar_slot>=0?"Show in panel":s->inside&&target>=0&&target<n?tray_group_name(1,target):s->tray_keyboard&&s->selected<n?tray_group_name(1,s->selected):"";
 cairo_save(s->cr);cairo_rectangle(s->cr,6,s->height-20,s->width-12,18);cairo_clip(s->cr);ui_center(s->cr,name,6,s->height-20,s->width-12,18,11,0,cfg_color(C_MUTED));cairo_restore(s->cr);
}
int32_t sangui_shm_tray_overflow_event(uint64_t h,int32_t event){
 struct host*s=host(h);int n=tray_group_count(1);
 if((event&KEY)&&n>0){
   s->tray_keyboard=true;if(s->selected>=n)s->selected=n-1;
   int cols=overflow_cols(s),rows=(s->height-2*TRAY_PAD-18)/TRAY_CELL;
   if(s->keycode==7)return !tray_move(1,s->selected,0,tray_count())?1:0;
   if(s->keycode==1)return tray_activate_group(1,s->selected,0x110,0,0)?2:1;
   int delta=s->keycode==2?-cols:s->keycode==3?cols:s->keycode==4?-1:s->keycode==5?1:0;
   s->selected=CLAMP(s->selected+delta,0,n-1);
   if(s->selected<s->tray_scroll[1])s->tray_scroll[1]=(s->selected/cols)*cols;
   if(s->selected>=s->tray_scroll[1]+cols*rows)s->tray_scroll[1]=(s->selected/cols-rows+1)*cols;
   return 0;
 }
 if(!(event&CLICK))return 0;
 int from=tray_token_index(1,s->pressed_tray),to=overflow_slot(s,s->click_x,s->click_y);
 bool drag=s->tray_dragged||abs(s->press_x-s->click_x)>6||abs(s->press_y-s->click_y)>6;
 s->pressed_tray=0;s->tray_dragged=false;s->pending|=REDRAW;
 if(s->click_button==0x110&&drag&&from>=0){
    int slot=s->popup_parent?tray_panel_slot(s->popup_parent,s->popup_left+s->click_x,s->click_y-s->height-6):-1;
    if(slot>=0&&slot<=tray_count()){if(!tray_move(1,from,0,slot))return 1;return 0;}
    if(to>=0){int n=tray_group_count(1);if(to>=n)to=n;else if(from<to)to++;if(!tray_move(1,from,1,to))return 3;}
    return 0;
 }
 if(s->click_button==0x110&&drag)return 0;
 if(to>=0&&to<tray_group_count(1)){
    if(s->popup_parent)s->popup_parent->popup_x=s->popup_left+TRAY_PAD+((to-s->tray_scroll[1])%overflow_cols(s))*TRAY_CELL+TRAY_CELL/2;
    return tray_activate_group(1,to,s->click_button,s->click_x,s->click_y)?2:1;
 }
 return 0;
}
int32_t sangui_shm_tray_hidden_count(void){return tray_group_count(1);}

void sangui_shm_tray_overflow_preview(void){tray_overflow_preview();}

void sangui_shm_ipc_preview_count(int32_t n){taskbar_preview_separate();ipc_preview_count(n);}
void sangui_shm_ipc_preview_attention(void){ipc_preview_attention();}

uint64_t sangui_shm_editor_load(const uint8_t*p,uint64_t n){
 if(!n||n>=4096||memchr(p,0,n))return 0;
 char path[4096];memcpy(path,p,n);path[n]=0;
 return (uintptr_t)editor_load(path);
}
uint64_t sangui_shm_editor_capture(int32_t mode){
 char*path=NULL;int rc=screenshot_capture(mode,&path);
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
 cairo_rectangle(cr,ix,iy,iw,ih);cairo_rectangle(cr,x,y,w,height);cairo_set_source_rgba(cr,0,0,0,.48);cairo_fill(cr);
 cairo_set_source_rgb(cr,1,1,1);cairo_set_line_width(cr,1.5);cairo_rectangle(cr,x+.75,y+.75,w-1.5,height-1.5);cairo_stroke(cr);cairo_restore(cr);
}
void sangui_shm_editor_free(uint64_t image){cairo_surface_destroy((cairo_surface_t*)(uintptr_t)image);}
int32_t sangui_shm_editor_w(uint64_t image){return cairo_image_surface_get_width((cairo_surface_t*)(uintptr_t)image);}
int32_t sangui_shm_editor_h(uint64_t image){return cairo_image_surface_get_height((cairo_surface_t*)(uintptr_t)image);}
void sangui_shm_editor_image(uint64_t h,uint64_t image,int32_t x,int32_t y,int32_t w,int32_t t){
 editor_image(host(h)->cr,(cairo_surface_t*)(uintptr_t)image,x,y,w,t);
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
void sangui_shm_editor_text_active(uint64_t h,int32_t active){struct host*s=host(h);s->editor_entry_active=active!=0;if(active)caret_reset(s);}
void sangui_shm_editor_entry(uint64_t h){struct host*s=host(h);int w=s->width-326;if(w<=0)return;ui_fill(s->cr,310,54,w,34,6,cfg_color(C_CARD));draw_input(s,0,0,318,54,w-16,34,13,false,"Text · Enter to place",true);}
int32_t sangui_shm_editor_export(uint64_t h,int32_t copy){struct host*s=host(h);for(int i=0;i<BUFFER_COUNT;i++)if(s->buffers[i].image)return screenshot_export(s->buffers[i].image,copy!=0);return 2;}

void sangui_shm_editor_button(uint64_t h,int32_t x,int32_t y,int32_t w,int32_t height,uint32_t bg){ui_fill(host(h)->cr,x,y,w,height,7,bg);}

void sangui_shm_task_menu(uint64_t h){
 struct host*s=host(h);int i=taskbar_find(s->context_task);
 const char*name=i>=0?taskbar_name(i):"Application";
 ui_text(s->cr,name,16,8,28,16,1,cfg_color(C_TEXT));
 cairo_save(s->cr);cairo_rectangle(s->cr,16,36,s->width-32,26);cairo_clip(s->cr);
 int win=ipc_task_index(s->context_address);
 ui_text(s->cr,win>=0?ipc_task_title(win):"Launcher",16,36,26,12,0,cfg_color(C_MUTED));cairo_restore(s->cr);
 separator(s,65);
 const char*labels[]={"Focus window","Open new instance",cfg_is_pin(s->context_id)?"Unpin from panel":"Pin to panel","Close window"};
 for(int j=0;j<4;j++){int y=70+j*38;bool enabled=(j==0||j==3)?win>=0:cfg_valid_desktop_id(s->context_id);
   if(hover(s,8,y,s->width-16,34)||s->selected==j)ui_fill(s->cr,8,y,s->width-16,34,8,cfg_color(C_HOVER));
   ui_text(s->cr,labels[j],20,y,34,14,0,enabled?cfg_color(C_TEXT):cfg_color(C_MUTED));
 }
}
int32_t sangui_shm_task_menu_event(uint64_t h,int32_t event){
 struct host*s=host(h);int pick=-1;
 if(event&KEY){if(s->keycode==1)pick=s->selected;else if(s->keycode==2&&s->selected>0)s->selected--;else if(s->keycode==3&&s->selected<3)s->selected++;}
 if((event&CLICK)&&s->click_button==0x110&&s->click_x>=8&&s->click_x<s->width-8&&s->click_y>=70&&s->click_y<222)pick=(s->click_y-70)/38;
 if(pick==0&&ipc_task_index(s->context_address)>=0){ipc_task_focus_address(s->context_address);return 1;}
 if(pick==1&&cfg_valid_desktop_id(s->context_id)){taskbar_launch(s->context_id);return 1;}
 if(pick==2&&cfg_valid_desktop_id(s->context_id)){if(!cfg_toggle_pin(s->context_id)){taskbar_invalidate();return 1;}return 0;}
 if(pick==3&&ipc_task_index(s->context_address)>=0){ipc_task_close_address(s->context_address);return 1;}
 return 0;
}

static unsigned palette_seen,export_seen;
int32_t sangui_shm_palette_pixels(uint32_t*out,uint64_t cap){
 unsigned rev=cfg_palette_revision();if(palette_seen==rev)return 0;palette_seen=rev;
 if(!cfg_auto_palette())return 0;char*path=cfg_wallpaper_path();int n=wallpaper_samples(path,out,cap);g_free(path);return n;
}
void sangui_shm_palette_set(const uint32_t*colors,uint64_t n){if(n==8)cfg_set_palette(colors,8);}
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
 struct host*s=host(h);char*p=cfg_wallpaper_path();wallpaper_draw(s->cr,p,0,0,s->width,s->height,0);g_free(p);
}
void sangui_shm_preview_wallpaper_settings(uint64_t h){host(h)->settings_tab=7;}

uint64_t sangui_shm_now_ms(void){return millis();}
int32_t sangui_shm_hover_delay(void){return cfg_preview_delay();}
uint64_t sangui_shm_hover_identity(uint64_t h){
 struct host*s=host(h);int hit=s->inside?task_hit_at(s,s->px):-1;
 int slot=s->inside?tray_panel_slot(s,s->px,s->py):-1;
 uint64_t tray=tray_token(0,slot);if(tray!=s->hover_tray_block)s->hover_tray_block=0;
 if(tray&&!s->hover_tray_block&&!s->pointer_pressed&&!s->pressed_tray&&!s->pressed_task[0]){
   if(s->hover_tray!=tray){s->hover_serial++;if(!s->hover_serial)s->hover_serial=1;}
   s->hover_tray=tray;s->hover_task[0]=s->hover_address[0]=0;
   for(int i=0;i<s->module_count;i++)if(s->module_id[i]==M_TRAY){s->hover_task_x=s->module_x[i]+slot*TRAY_SLOT+TRAY_SLOT/2;break;}
   return s->hover_serial;
 }
 s->hover_tray=0;
 const char*key=hit>=0?s->task_hits[hit].key:"";if(strcmp(key,s->hover_block))s->hover_block[0]=0;
 if(!*key||s->hover_block[0]||s->pointer_pressed||s->pressed_task[0]){s->hover_task[0]=s->hover_address[0]=0;return 0;}
 int i=taskbar_find(key);if(i<0){s->hover_task[0]=s->hover_address[0]=0;return 0;}
 const char*address="";for(int j=0;j<taskbar_windows(i);j++){const char*a=taskbar_address(i,j);if(!*address||ipc_task_active(ipc_task_index(a)))address=a;}
 if(strcmp(s->hover_task,key)||strcmp(s->hover_address,address)){
   snprintf(s->hover_task,sizeof s->hover_task,"%s",key);snprintf(s->hover_address,sizeof s->hover_address,"%s",address);s->hover_serial++;
   if(!s->hover_serial)s->hover_serial=1;
 }
 s->hover_task_x=s->task_hits[hit].x+s->task_hits[hit].w/2;return s->hover_serial;
}
void sangui_shm_hover_cancel(void){
 hover_result_token=hover_job_token=0;hover_result_tray=false;window_preview_cancel();if(hover_image)cairo_surface_destroy(hover_image);hover_image=NULL;
}
void sangui_shm_hover_reap(void){if(!hover_job_token&&window_preview_ready()){cairo_surface_t*unused=window_preview_take();if(unused)cairo_surface_destroy(unused);}}
int32_t sangui_shm_hover_step(uint64_t h,uint64_t token){
 struct host*s=host(h);if(!token||token!=s->hover_serial||(!s->hover_task[0]&&!s->hover_tray))return -1;
 if(s->hover_tray){hover_result_tray=true;hover_result_token=token;return 1;}
 if(hover_result_token==token)return 1;
 if(window_preview_busy()){
   if(!window_preview_ready())return 0;
   cairo_surface_t*image=window_preview_take();uint64_t old=hover_job_token;hover_job_token=0;
   if(old==token){hover_image=image;hover_result_token=token;return 1;}
   if(image)cairo_surface_destroy(image);
 }
 const char*hypr=getenv("HYPRLAND_INSTANCE_SIGNATURE"),*niri=getenv("NIRI_SOCKET");
 if(hypr&&*hypr&&(!niri||!*niri)&&ipc_task_index(s->hover_address)>=0&&window_preview_start(s->hover_address)){hover_job_token=token;return 0;}
 hover_result_token=token;return 1;
}
int32_t sangui_shm_hover_height(void){return hover_result_tray?42:hover_image?216:72;}
void sangui_shm_task_preview(uint64_t h){
 struct host*s=host(h);if(s->hover_tray){
   int tray=tray_token_index(0,s->hover_tray);if(tray<0)return;
   tray_draw(s->cr,tray,12,12,18);cairo_save(s->cr);cairo_rectangle(s->cr,38,5,s->width-48,32);cairo_clip(s->cr);ui_text(s->cr,tray_group_name(0,tray),38,5,32,12,0,cfg_color(C_TEXT));cairo_restore(s->cr);return;
 }
 int i=taskbar_find(s->hover_task);if(i<0)return;
 int w=s->width;taskbar_draw_icon(s->cr,i,14,12,24);
 cairo_save(s->cr);cairo_rectangle(s->cr,46,8,w-58,28);cairo_clip(s->cr);
 ui_text(s->cr,taskbar_title(i),46,8,28,13,1,cfg_color(C_TEXT));cairo_restore(s->cr);
 if(hover_image){
   int iw=cairo_image_surface_get_width(hover_image),ih=cairo_image_surface_get_height(hover_image);
   int x=(w-iw)/2,y=38+(146-ih)/2;
   cairo_set_source_surface(s->cr,hover_image,x,y);cairo_paint(s->cr);
   ui_text(s->cr,"Window preview",14,s->height-26,20,11,0,cfg_color(C_MUTED));
 }else ui_text(s->cr,taskbar_windows(i)?"Window title · preview unavailable":"Pinned launcher",46,38,24,11,0,cfg_color(C_MUTED));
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
