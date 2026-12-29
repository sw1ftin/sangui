#define _GNU_SOURCE
#include "auth.h"
#include "paint.h"
#include "profile.h"
extern int cfg_animation_scheme(void);
#include "../../native/config_policy_abi.h"
#include "keyboard_group.h"
#include "ext-session-lock-v1-client-protocol.h"
#include <wayland-client.h>
#include <xkbcommon/xkbcommon.h>
#include <xkbcommon/xkbcommon-keysyms.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <poll.h>
#include <sys/mman.h>
#include <time.h>
#include <stdio.h>
#include <sys/socket.h>
#include <fcntl.h>

struct output;
struct frame {struct frame*next;struct output*owner;struct wl_buffer*buffer;void*memory;size_t bytes;int w,h,stride,scale,photo;bool busy;uint64_t generation;LockRect foreground;};
struct output {struct output*next;struct wl_callback*animation;uint32_t id;char name[128];struct wl_output*wl;struct wl_surface*surface;struct ext_session_lock_surface_v1*role;int w,h,scale,released;bool dirty;struct frame*frames;};
struct seat {struct seat*next;uint32_t id;struct wl_seat*wl;struct wl_keyboard*kbd;struct wl_pointer*pointer;struct wl_touch*touch;struct wl_surface*pointer_focus;bool touch_active;struct xkb_keymap*map;struct xkb_state*xkb;struct wl_surface*focus;struct lock_keyboard_group group;bool shown,focus_synced;};
static struct {struct wl_display*d;struct wl_registry*r;struct wl_compositor*c;struct wl_shm*shm;struct ext_session_lock_manager_v1*m;struct ext_session_lock_v1*l;
 struct output*outputs,*painting;struct frame*paint_frame;struct seat*seats,*active;struct xkb_context*xkb;struct lock_secret secret;struct lock_auth auth;bool secret_locked,locked,finished,accepted,auth_dead,current;int state;time_t minute;int64_t error_start,idle_activity,idle_started;int idle_from,idle_target,idle_progress;} L={.auth={.tx=-1,.rx=-1,.pid=-1}};
int pulse_lock_setting(int);
const char *pulse_lock_primary_output(void);
extern uint32_t pulse_lock_output_primary(uint32_t,uint32_t,uint32_t);
extern int32_t pulse_lock_output_role(int32_t,int32_t,int32_t);
static int observer_fd=-1;
int pulse_lock_live_observe(int fd){
 int type=0;socklen_t len=sizeof type;
 if(fd<3||getsockopt(fd,SOL_SOCKET,SO_TYPE,&type,&len)<0||type!=SOCK_SEQPACKET)return -1;
 struct sockaddr_storage address;socklen_t address_len=sizeof address;
 if(getsockname(fd,(struct sockaddr*)&address,&address_len)<0||address.ss_family!=AF_UNIX)return -1;
 int flags=fcntl(fd,F_GETFD);if(flags<0||fcntl(fd,F_SETFD,flags|FD_CLOEXEC)<0)return -1;
 observer_fd=fd;return 0;
}
static void observe(char event){if(observer_fd>=0)(void)send(observer_fd,&event,1,MSG_DONTWAIT|MSG_NOSIGNAL);}

static int64_t monotonic(void){struct timespec t;if(clock_gettime(CLOCK_MONOTONIC,&t))return 0;return (int64_t)t.tv_sec*1000+t.tv_nsec/1000000;}
static void dirty(void){for(struct output*o=L.outputs;o;o=o->next)o->dirty=true;}
extern int32_t pulse_lock_idle_eligible(int32_t,int32_t,int32_t,int32_t,int32_t);
extern int32_t pulse_lock_idle_progress(int32_t,int32_t,int32_t,int32_t);
int pulse_lock_live_caps(void);
static bool idle_eligible(void){return L.locked&&!L.finished&&pulse_lock_idle_eligible(pulse_lock_setting(10),pulse_lock_setting(0),L.state,L.secret.len!=0,pulse_lock_live_caps());}
static int idle_elapsed(int64_t now){int64_t ms=now-L.idle_started;return ms<0?0:ms>240?240:(int)ms;}
static void idle_update(int64_t now){
 bool eligible=idle_eligible();
 int old_target=L.idle_target,old_progress=L.idle_progress;
 int next=pulse_lock_idle_progress(L.idle_from,L.idle_target,idle_elapsed(now),pulse_lock_setting(6));
 if(!eligible){L.idle_activity=now;L.idle_from=L.idle_target=next=0;}
 else{
   int target=now-L.idle_activity>=pulse_lock_setting(11)?1000:0;
   if(target!=L.idle_target){L.idle_from=next;L.idle_target=target;L.idle_started=now;next=pulse_lock_idle_progress(next,target,0,pulse_lock_setting(6));}
 }
 L.idle_progress=next;
 // A transition start/reversal or terminal frame wakes every output. During
 // motion each output's own compositor frame callback determines its cadence.
 if(old_target!=L.idle_target||(old_progress!=next&&(!eligible||next==L.idle_target)))dirty();
}
static void idle_activity(void){if(!L.locked||L.finished)return;L.idle_activity=monotonic();idle_update(L.idle_activity);}
int pulse_lock_live_idle_progress(void){return L.idle_progress;}
static int idle_timeout(int timeout,int64_t now){
 if(!idle_eligible())return timeout;
 int64_t until=L.idle_activity+pulse_lock_setting(11)-now;
 int next=L.idle_progress!=L.idle_target?-1:L.idle_target==0?(until<=0?0:until>60000?60000:(int)until):-1;
 return next<0?timeout:timeout<0||next<timeout?next:timeout;
}
static void clear_secret(void){lock_secret_clear(&L.secret);}
// All keyboards of one Wayland seat share its XKB state. If multiple seats
// focus lock surfaces, the active focused seat alone accepts password input.
static void choose_active(void){
 if(L.active&&L.active->focus&&L.active->xkb)return;
 L.active=NULL;for(struct seat*s=L.seats;s;s=s->next)if(s->focus&&s->xkb){L.active=s;s->shown=false;break;}
}
static uint32_t primary_output(void){
 uint32_t focused=0,preferred=0,first=0;const char*configured=pulse_lock_primary_output();
 for(struct output*o=L.outputs;o;o=o->next){
   if(!o->role||o->w<=0||o->h<=0)continue;
   if(!first||o->id<first)first=o->id;
   if(*configured&&!strcmp(o->name,configured)&&(!preferred||o->id<preferred))preferred=o->id;
   if(L.active&&L.active->focus==o->surface)focused=o->id;
 }
 return pulse_lock_output_primary(focused,preferred,first);
}
static int output_presentation(struct output*o){int mode=pulse_lock_setting(12);return mode==1?pulse_lock_output_role(mode,pulse_lock_setting(13),o&&o->id==primary_output()):0;}
int pulse_lock_live_presentation(void){return L.painting?output_presentation(L.painting):0;}
static void discard_frame(struct frame*f){if(f->buffer)wl_buffer_destroy(f->buffer);if(f->memory&&f->memory!=MAP_FAILED)munmap(f->memory,f->bytes);free(f);}
static void buffer_release(void*data,struct wl_buffer*b){(void)b;struct frame*f=data;if(f->busy){f->busy=false;f->owner->released--;}}
static const struct wl_buffer_listener buffer_listener={.release=buffer_release};
static void configure(void*data,struct ext_session_lock_surface_v1*s,uint32_t serial,uint32_t w,uint32_t h){
 struct output*o=data;ext_session_lock_surface_v1_ack_configure(s,serial);o->w=w<=8192?(int)w:0;o->h=h<=8192?(int)h:0;dirty();
}
static const struct ext_session_lock_surface_v1_listener surface_listener={.configure=configure};
static void add_surface(struct output*o){if(!L.l||L.finished||o->surface)return;o->surface=wl_compositor_create_surface(L.c);if(!o->surface)return;o->role=ext_session_lock_v1_get_lock_surface(L.l,o->surface,o->wl);if(!o->role){wl_surface_destroy(o->surface);o->surface=NULL;return;}ext_session_lock_surface_v1_add_listener(o->role,&surface_listener,o);}
static void remove_surface(struct output*o){if(o->animation)wl_callback_destroy(o->animation);if(o->role)ext_session_lock_surface_v1_destroy(o->role);if(o->surface)wl_surface_destroy(o->surface);while(o->frames){struct frame*f=o->frames;o->frames=f->next;discard_frame(f);}if(o->wl)wl_output_destroy(o->wl);free(o);}
static void out_geometry(void*d,struct wl_output*o,int32_t x,int32_t y,int32_t pw,int32_t ph,int32_t sub,const char*m,const char*model,int32_t t){(void)d;(void)o;(void)x;(void)y;(void)pw;(void)ph;(void)sub;(void)m;(void)model;(void)t;}
static void out_mode(void*d,struct wl_output*o,uint32_t flags,int32_t w,int32_t h,int32_t r){(void)d;(void)o;(void)flags;(void)w;(void)h;(void)r;}
static void out_done(void*d,struct wl_output*w){(void)w;add_surface(d);}
static void out_scale(void*d,struct wl_output*w,int32_t scale){(void)w;struct output*o=d;if(scale>0&&scale<=3){o->scale=scale;o->dirty=true;}}
static void out_name(void*d,struct wl_output*w,const char*name){(void)w;struct output*o=d;size_t n=strlen(name);if(n<sizeof o->name){memcpy(o->name,name,n+1);dirty();}}
static void out_description(void*d,struct wl_output*w,const char*description){(void)d;(void)w;(void)description;}
static const struct wl_output_listener output_listener={.geometry=out_geometry,.mode=out_mode,.done=out_done,.scale=out_scale,.name=out_name,.description=out_description};
static void reset_keymap(struct seat*s){
 // A replacement keymap invalidates the previous translation immediately.
 // Do not accept secrets under a stale map when parsing the new map fails.
 if(s->xkb)xkb_state_unref(s->xkb);s->xkb=NULL;
 if(s->map)xkb_keymap_unref(s->map);s->map=NULL;
 s->group=(struct lock_keyboard_group){0};s->shown=false;s->focus_synced=false;choose_active();clear_secret();dirty();
}
static void keymap(void*d,struct wl_keyboard*k,uint32_t fmt,int32_t fd,uint32_t size){
 (void)k;struct seat*s=d;reset_keymap(s);if(fmt!=WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1||!size||size>16*1024*1024){close(fd);return;}
 char*map=mmap(NULL,size,PROT_READ,MAP_PRIVATE,fd,0);close(fd);if(map==MAP_FAILED)return;
 struct xkb_keymap*km=NULL;if(map[size-1]==0)km=xkb_keymap_new_from_string(L.xkb,map,XKB_KEYMAP_FORMAT_TEXT_V1,XKB_KEYMAP_COMPILE_NO_FLAGS);munmap(map,size);if(!km)return;
 struct xkb_state*state=xkb_state_new(km);if(!state){xkb_keymap_unref(km);return;}s->map=km;s->xkb=state;choose_active();dirty();
}
static void key_enter(void*d,struct wl_keyboard*k,uint32_t serial,struct wl_surface*surface,struct wl_array*keys){(void)k;(void)serial;(void)keys;struct seat*s=d;s->focus=NULL;for(struct output*o=L.outputs;o;o=o->next)if(o->surface==surface)s->focus=surface;s->shown=false;s->focus_synced=false;choose_active();dirty();}
static void key_leave(void*d,struct wl_keyboard*k,uint32_t serial,struct wl_surface*surface){(void)k;(void)serial;(void)surface;struct seat*s=d;s->focus=NULL;s->shown=false;s->focus_synced=false;choose_active();clear_secret();dirty();}
static void key_event(void*d,struct wl_keyboard*k,uint32_t serial,uint32_t time,uint32_t key,uint32_t action){
 (void)k;(void)serial;(void)time;struct seat*s=d;
 if(s!=L.active||!s->focus||!s->xkb||!s->shown||!s->focus_synced||!lock_group_ready(&s->group,s->xkb)||!L.locked||L.finished||action!=WL_KEYBOARD_KEY_STATE_PRESSED)return;
 idle_activity();
 if(L.auth.pending||L.auth_dead||L.accepted)return;
 xkb_keysym_t sym=xkb_state_key_get_one_sym(s->xkb,key+8);
 if(sym==XKB_KEY_Return||sym==XKB_KEY_KP_Enter){if(L.secret.len){if(lock_auth_send(&L.auth,&L.secret)==0){L.state=2;L.current=true;}else{L.auth_dead=true;L.state=4;}}}
 else if(sym==XKB_KEY_Escape){clear_secret();L.state=0;}
 else if(sym==XKB_KEY_BackSpace){lock_secret_backspace(&L.secret);L.state=L.secret.len?1:0;}
 else if(xkb_state_mod_name_is_active(s->xkb,XKB_MOD_NAME_CTRL,XKB_STATE_MODS_EFFECTIVE)>0){if(sym==XKB_KEY_space){if(lock_group_cycle(&s->group,s->xkb))s->shown=false;}else if(sym==XKB_KEY_u||sym==XKB_KEY_U){clear_secret();L.state=0;}}
 else {char text[8]={0};int n=xkb_state_key_get_utf8(s->xkb,key+8,text,sizeof text);if(n>0&&n<(int)sizeof text&&lock_secret_append(&L.secret,text,(size_t)n))L.state=1;explicit_bzero(text,sizeof text);}
 idle_update(monotonic());dirty();
}
static void mods(void*d,struct wl_keyboard*k,uint32_t serial,uint32_t dep,uint32_t lat,uint32_t locked,uint32_t group){(void)k;(void)serial;struct seat*s=d;if(s->xkb){
 // Pre-focus metadata is not the first authoritative lock keyboard snapshot.
 // wl_keyboard.enter is followed by modifiers; only then select the lock's
 // default layout. Ignore unfocused updates after selection so a focus loss
 // reset cannot masquerade as an explicit user layout switch.
 if(!s->focus&&s->group.initialized)return;
 if(s->focus)s->focus_synced=true;
 xkb_layout_index_t before=lock_group_effective(&s->group,s->xkb);bool ready=lock_group_ready(&s->group,s->xkb);
 lock_group_modifiers(&s->group,s->xkb,dep,lat,locked,group,L.locked&&s->focus_synced,pulse_lock_setting(9)==0);
 if(before!=lock_group_effective(&s->group,s->xkb)||ready!=lock_group_ready(&s->group,s->xkb))s->shown=false;
 dirty();}}
static const struct wl_keyboard_listener keyboard_listener={.keymap=keymap,.enter=key_enter,.leave=key_leave,.key=key_event,.modifiers=mods};
static void drop_keyboard(struct seat*s){if(s->kbd)wl_keyboard_destroy(s->kbd);s->kbd=NULL;s->focus=NULL;if(s->xkb)xkb_state_unref(s->xkb);s->xkb=NULL;if(s->map)xkb_keymap_unref(s->map);s->map=NULL;s->group=(struct lock_keyboard_group){0};s->shown=false;s->focus_synced=false;choose_active();clear_secret();dirty();}
static bool own_surface(struct wl_surface *surface){for(struct output*o=L.outputs;o;o=o->next)if(o->surface==surface)return true;return false;}
static void pointer_enter(void*d,struct wl_pointer*p,uint32_t serial,struct wl_surface*surface,wl_fixed_t x,wl_fixed_t y){(void)p;(void)serial;(void)x;(void)y;struct seat*s=d;s->pointer_focus=own_surface(surface)?surface:NULL;if(s->pointer_focus)idle_activity();}
static void pointer_leave(void*d,struct wl_pointer*p,uint32_t serial,struct wl_surface*surface){(void)p;(void)serial;(void)surface;((struct seat*)d)->pointer_focus=NULL;}
static void pointer_motion(void*d,struct wl_pointer*p,uint32_t time,wl_fixed_t x,wl_fixed_t y){(void)p;(void)time;(void)x;(void)y;if(((struct seat*)d)->pointer_focus)idle_activity();}
static void pointer_button(void*d,struct wl_pointer*p,uint32_t serial,uint32_t time,uint32_t button,uint32_t state){(void)p;(void)serial;(void)time;(void)button;(void)state;if(((struct seat*)d)->pointer_focus)idle_activity();}
static void pointer_axis(void*d,struct wl_pointer*p,uint32_t time,uint32_t axis,wl_fixed_t value){(void)p;(void)time;(void)axis;(void)value;if(((struct seat*)d)->pointer_focus)idle_activity();}
static const struct wl_pointer_listener pointer_listener={.enter=pointer_enter,.leave=pointer_leave,.motion=pointer_motion,.button=pointer_button,.axis=pointer_axis};
static void touch_down(void*d,struct wl_touch*t,uint32_t serial,uint32_t time,struct wl_surface*surface,int32_t id,wl_fixed_t x,wl_fixed_t y){(void)t;(void)serial;(void)time;(void)id;(void)x;(void)y;struct seat*s=d;s->touch_active=own_surface(surface);if(s->touch_active)idle_activity();}
static void touch_up(void*d,struct wl_touch*t,uint32_t serial,uint32_t time,int32_t id){(void)t;(void)serial;(void)time;(void)id;struct seat*s=d;if(s->touch_active)idle_activity();s->touch_active=false;}
static void touch_motion(void*d,struct wl_touch*t,uint32_t time,int32_t id,wl_fixed_t x,wl_fixed_t y){(void)t;(void)time;(void)id;(void)x;(void)y;if(((struct seat*)d)->touch_active)idle_activity();}
static void touch_frame(void*d,struct wl_touch*t){(void)d;(void)t;}
static void touch_cancel(void*d,struct wl_touch*t){(void)t;((struct seat*)d)->touch_active=false;}
static const struct wl_touch_listener touch_listener={.down=touch_down,.up=touch_up,.motion=touch_motion,.frame=touch_frame,.cancel=touch_cancel};
static void drop_pointer(struct seat*s){if(s->pointer)wl_pointer_destroy(s->pointer);s->pointer=NULL;s->pointer_focus=NULL;}
static void drop_touch(struct seat*s){if(s->touch)wl_touch_destroy(s->touch);s->touch=NULL;s->touch_active=false;}
static void caps(void*d,struct wl_seat*wl,uint32_t bits){
 struct seat*s=d;if((bits&WL_SEAT_CAPABILITY_KEYBOARD)&&!s->kbd){s->kbd=wl_seat_get_keyboard(wl);if(s->kbd)wl_keyboard_add_listener(s->kbd,&keyboard_listener,s);}else if(!(bits&WL_SEAT_CAPABILITY_KEYBOARD)&&s->kbd)drop_keyboard(s);
 if((bits&WL_SEAT_CAPABILITY_POINTER)&&!s->pointer){s->pointer=wl_seat_get_pointer(wl);if(s->pointer)wl_pointer_add_listener(s->pointer,&pointer_listener,s);}else if(!(bits&WL_SEAT_CAPABILITY_POINTER)&&s->pointer)drop_pointer(s);
 if((bits&WL_SEAT_CAPABILITY_TOUCH)&&!s->touch){s->touch=wl_seat_get_touch(wl);if(s->touch)wl_touch_add_listener(s->touch,&touch_listener,s);}else if(!(bits&WL_SEAT_CAPABILITY_TOUCH)&&s->touch)drop_touch(s);
}
static const struct wl_seat_listener seat_listener={.capabilities=caps};
static void shm_format(void*d,struct wl_shm*s,uint32_t format){(void)d;(void)s;(void)format;}
static const struct wl_shm_listener shm_listener={.format=shm_format};
static void registry(void*d,struct wl_registry*r,uint32_t name,const char*iface,uint32_t version){
 (void)d;if(!strcmp(iface,"wl_compositor")&&version>=4&&!L.c)L.c=wl_registry_bind(r,name,&wl_compositor_interface,4);
 else if(!strcmp(iface,"wl_shm")&&!L.shm){L.shm=wl_registry_bind(r,name,&wl_shm_interface,1);if(L.shm)wl_shm_add_listener(L.shm,&shm_listener,NULL);}
 else if(!strcmp(iface,"ext_session_lock_manager_v1")&&!L.m)L.m=wl_registry_bind(r,name,&ext_session_lock_manager_v1_interface,1);
 else if(!strcmp(iface,"wl_output")&&version>=2){struct output*o=calloc(1,sizeof *o);if(!o)return;o->id=name;o->scale=1;o->wl=wl_registry_bind(r,name,&wl_output_interface,version>=4?4:2);if(!o->wl){free(o);return;}o->next=L.outputs;L.outputs=o;wl_output_add_listener(o->wl,&output_listener,o);add_surface(o);}
 else if(!strcmp(iface,"wl_seat")){struct seat*s=calloc(1,sizeof *s);if(!s)return;s->id=name;s->wl=wl_registry_bind(r,name,&wl_seat_interface,1);if(!s->wl){free(s);return;}s->next=L.seats;L.seats=s;wl_seat_add_listener(s->wl,&seat_listener,s);}
}
static void remove_global(void*d,struct wl_registry*r,uint32_t id){(void)d;(void)r;struct output**o=&L.outputs;while(*o){if((*o)->id==id){struct output*old=*o;*o=old->next;for(struct seat*s=L.seats;s;s=s->next){if(s->pointer_focus==old->surface)s->pointer_focus=NULL;}for(struct seat*s=L.seats;s;s=s->next)if(s->focus==old->surface){s->focus=NULL;s->shown=false;s->focus_synced=false;clear_secret();}choose_active();remove_surface(old);dirty();return;}o=&(*o)->next;}
 struct seat**s=&L.seats;while(*s){if((*s)->id==id){struct seat*old=*s;*s=old->next;drop_keyboard(old);drop_pointer(old);drop_touch(old);wl_seat_destroy(old->wl);free(old);return;}s=&(*s)->next;}}
static const struct wl_registry_listener registry_listener={.global=registry,.global_remove=remove_global};
static void locked(void*d,struct ext_session_lock_v1*l){(void)d;(void)l;L.locked=true;observe('L');L.idle_activity=monotonic();for(struct seat*s=L.seats;s;s=s->next){if(s->focus_synced)lock_group_begin(&s->group,s->xkb,pulse_lock_setting(9)==0);s->shown=false;}choose_active();dirty();}
static void finished(void*d,struct ext_session_lock_v1*l){(void)d;(void)l;L.finished=true;observe('U');clear_secret();}
static const struct ext_session_lock_v1_listener lock_listener={.locked=locked,.finished=finished};
// Prepare secure preconditions before sending any lock request, including an actual keyboard.
int pulse_lock_live_prepare(void){
 if(mlock(&L.secret,sizeof L.secret)<0)return -1;L.secret_locked=true;
 if(lock_auth_start(&L.auth)<0)return -1;
 return 0;
}
int pulse_lock_live_preflight(void){
 L.xkb=xkb_context_new(XKB_CONTEXT_NO_FLAGS);if(!L.xkb)return -1;
 L.d=wl_display_connect(NULL);if(!L.d)return -1;L.r=wl_display_get_registry(L.d);if(!L.r)return -1;
 wl_registry_add_listener(L.r,&registry_listener,NULL);if(wl_display_roundtrip(L.d)<0||wl_display_roundtrip(L.d)<0||wl_display_roundtrip(L.d)<0)return -1;
 bool keyboard=false;for(struct seat*s=L.seats;s;s=s->next)if(s->kbd&&s->xkb)keyboard=true;
 if(!L.c||!L.m||!L.shm||!L.outputs||!keyboard)return -1;
 return 0;
}
int pulse_lock_live_open(void){
 if(!L.d||!L.c||!L.m||!L.shm||!L.outputs)return -1;
 L.l=ext_session_lock_manager_v1_lock(L.m);if(!L.l)return -1;
 ext_session_lock_v1_add_listener(L.l,&lock_listener,NULL);for(struct output*o=L.outputs;o;o=o->next)add_surface(o);L.minute=time(NULL)/60;return 0;
}
extern int32_t pulse_lock_preview_valid(int32_t,int32_t,int32_t);
static struct frame* prepare_frame(struct output*o){
 if(!pulse_lock_preview_valid(o->w,o->h,o->scale))return NULL;
 int w=o->w*o->scale,h=o->h*o->scale,stride=cairo_format_stride_for_width(CAIRO_FORMAT_RGB24,w);
 if(stride<=0)return NULL;
 size_t bytes=(size_t)stride*(size_t)h;if(bytes>INT32_MAX)return NULL;
 struct frame *available=NULL,**link=&o->frames;
 while(*link){struct frame*f=*link;if(!f->busy&&(f->w!=w||f->h!=h||f->stride!=stride||f->scale!=o->scale)){*link=f->next;discard_frame(f);continue;}
   if(!f->busy)available=f;link=&f->next;
 }
 if(available)return available;
 struct frame*f=calloc(1,sizeof *f);if(!f)return NULL;f->owner=o;f->bytes=bytes;f->w=w;f->h=h;f->stride=stride;f->scale=o->scale;
 int fd=memfd_create("pulse-lock",MFD_CLOEXEC|MFD_ALLOW_SEALING);if(fd<0){free(f);return NULL;}
 if(ftruncate(fd,(off_t)bytes)<0){close(fd);free(f);return NULL;}
 f->memory=mmap(NULL,bytes,PROT_READ|PROT_WRITE,MAP_SHARED,fd,0);if(f->memory==MAP_FAILED){close(fd);free(f);return NULL;}
 struct wl_shm_pool*pool=wl_shm_create_pool(L.shm,fd,(int32_t)bytes);close(fd);if(!pool){discard_frame(f);return NULL;}
 f->buffer=wl_shm_pool_create_buffer(pool,0,w,h,stride,WL_SHM_FORMAT_XRGB8888);wl_shm_pool_destroy(pool);if(!f->buffer){discard_frame(f);return NULL;}
 f->next=o->frames;o->frames=f;wl_buffer_add_listener(f->buffer,&buffer_listener,f);return f;
}
uint64_t pulse_lock_live_next(void){
 L.painting=NULL;L.paint_frame=NULL;for(struct output*o=L.outputs;o;o=o->next)if(o->dirty&&o->role&&o->w>0&&o->h>0&&o->released<2){o->dirty=false;struct frame*f=prepare_frame(o);if(!f)continue;uint64_t h=pulse_lock_mapped_canvas(o->w,o->h,o->scale,f->memory,f->stride);if(h){Canvas*p=(Canvas*)(uintptr_t)h;p->previous=f->foreground;p->generation=f->generation;p->photo=f->photo;L.painting=o;L.paint_frame=f;return h;}}
 return 0;
}
int pulse_lock_live_elapsed(void){if(L.state!=3||!L.error_start)return 0;int64_t t=monotonic()-L.error_start;return t>1000?1000:t<0?0:(int)t;}
static void frame_done(void*d,struct wl_callback*c,uint32_t time){(void)time;struct output*o=d;wl_callback_destroy(c);o->animation=NULL;
 // A final idle frame may already have been presented after another output
 // or buffer event. An outstanding callback must not redraw it again.
 if(L.state==3||L.idle_progress!=L.idle_target)o->dirty=true;
}
static const struct wl_callback_listener animation_listener={.done=frame_done};
int pulse_lock_live_present(uint64_t canvas){
 Canvas*p=(Canvas*)(uintptr_t)canvas;struct output*o=L.painting;struct frame*f=L.paint_frame;L.painting=NULL;L.paint_frame=NULL;if(!o||!p||!f||f->owner!=o||f->busy)return -1;
 // Cairo rendered directly into this released (or freshly allocated) SHM slot.
 // Do not touch it again until the compositor returns wl_buffer.release.
 if(cairo_status(p->cr)!=CAIRO_STATUS_SUCCESS||cairo_surface_status(p->image)!=CAIRO_STATUS_SUCCESS){f->generation=0;return -1;}
 cairo_surface_flush(p->image);f->foreground=p->foreground;f->generation=p->generation;f->photo=p->photo;int w=f->w,h=f->h;f->busy=true;o->released++;
 wl_surface_set_buffer_scale(o->surface,p->s);wl_surface_attach(o->surface,f->buffer,0,0);wl_surface_damage_buffer(o->surface,0,0,w,h);if(((L.state==3&&pulse_lock_live_elapsed()<pulse_lock_setting(7))||(output_presentation(o)==0&&L.idle_progress!=L.idle_target))&&!o->animation){o->animation=wl_surface_frame(o->surface);if(o->animation)wl_callback_add_listener(o->animation,&animation_listener,o);}wl_surface_commit(o->surface);if(L.active&&L.active->focus==o->surface)L.active->shown=output_presentation(o)==0&&L.active->focus_synced&&lock_group_ready(&L.active->group,L.active->xkb);return 0;
}
int pulse_lock_live_locked(void){return L.locked;}
int pulse_lock_live_accepted(void){return L.accepted;}
int pulse_lock_live_current(void){return L.current;}
int pulse_lock_live_state(void){return L.state;}
int pulse_lock_live_count(void){return lock_secret_count(&L.secret);}
int pulse_lock_live_caps(void){return L.active&&L.active->focus&&L.active->focus_synced&&L.active->xkb&&xkb_state_mod_name_is_active(L.active->xkb,XKB_MOD_NAME_CAPS,XKB_STATE_MODS_EFFECTIVE)>0;}
int pulse_lock_live_layout(void){return L.active&&L.active->focus&&L.active->focus_synced&&lock_group_ready(&L.active->group,L.active->xkb)?lock_group_label(&L.active->group,L.active->xkb):0;}
int pulse_lock_live_time(uint8_t*out,uint64_t cap,int date){time_t now=time(NULL);struct tm t;if(!localtime_r(&now,&t)||cap<32)return 0;return (int)strftime((char*)out,(size_t)cap,date==2?"%b %d":date==1?"%A, %B %d":"%H:%M",&t);}
static bool avatar_visible(void){
 if(!pulse_lock_profile_animated()||!pulse_lock_setting(6)||cfg_animation_scheme()>=2||!L.locked||L.finished||L.idle_progress>=1000)return false;
 for(struct output*o=L.outputs;o;o=o->next)if(o->role&&o->w>0&&o->h>0&&output_presentation(o)==0)return true;return false;
}
static void avatar_tick(int64_t now){
 if(!avatar_visible())return;
 if(pulse_lock_profile_frame((unsigned)sangui_shm_cfg_avatar_frame((uint64_t)now,1)))for(struct output*o=L.outputs;o;o=o->next)if(output_presentation(o)==0)o->dirty=true;
}
static int avatar_timeout(int timeout,int64_t now){
 if(!avatar_visible())return timeout;int delay=sangui_shm_cfg_avatar_delay((uint64_t)now);return timeout<0||timeout>delay?delay:timeout;
}
int pulse_lock_live_poll(void){
 if(L.finished)return 1;
 while(wl_display_prepare_read(L.d)!=0){
   if(wl_display_dispatch_pending(L.d)<0)return -1;if(L.finished)return 1;
   // A queued frame/release can already permit drawing. Do not sleep again
   // waiting for an event that was just consumed by dispatch_pending.
   idle_update(monotonic());avatar_tick(monotonic());
   for(struct output*o=L.outputs;o;o=o->next)if(o->dirty&&o->role&&o->w>0&&o->h>0&&o->released<2)return 0;
 }
 int wr=wl_display_flush(L.d);if(wr<0&&errno!=EAGAIN){wl_display_cancel_read(L.d);return -1;}
 struct pollfd fds[2]={{.fd=wl_display_get_fd(L.d),.events=POLLIN|(wr<0?POLLOUT:0)},{.fd=L.auth_dead?-1:L.auth.rx,.events=POLLIN}};
 int timeout=pulse_lock_setting(0)||pulse_lock_setting(1)||(pulse_lock_setting(12)==1&&pulse_lock_setting(13)==0&&L.outputs&&L.outputs->next)?(60-(int)(time(NULL)%60))*1000:-1;
 timeout=avatar_timeout(idle_timeout(timeout,monotonic()),monotonic());
 int n=poll(fds,2,timeout);if(n<0){wl_display_cancel_read(L.d);if(errno==EINTR)return 0;return -1;}
 if(fds[0].revents&(POLLHUP|POLLERR|POLLNVAL)){wl_display_cancel_read(L.d);return -1;}
 if(fds[0].revents&POLLIN){if(wl_display_read_events(L.d)<0)return -1;}else wl_display_cancel_read(L.d);
 if(wl_display_dispatch_pending(L.d)<0)return -1;
 if(fds[1].revents){int a=lock_auth_result(&L.auth);if(a<0){L.auth_dead=true;L.current=false;L.state=4;clear_secret();dirty();}else if(a==1){L.current=false;L.state=3;L.error_start=monotonic();dirty();}else if(a==2&&L.current&&L.locked&&!L.finished){L.accepted=true;}}
 idle_update(monotonic());avatar_tick(monotonic());time_t minute=time(NULL)/60;if(minute!=L.minute){L.minute=minute;dirty();}
 return L.finished?1:0;
}
int pulse_lock_live_unlock(void){
 if(!L.l||!L.locked||!L.accepted||!L.current||L.finished||L.auth_dead)return -1;observe('U');clear_secret();ext_session_lock_v1_unlock_and_destroy(L.l);L.l=NULL;
 // Synchronize unlock before ending the client; never send it on auth failure.
 return wl_display_roundtrip(L.d)<0?-1:0;
}
void pulse_lock_live_close(void){
 observe('U');if(observer_fd>=0){close(observer_fd);observer_fd=-1;}
 clear_secret();if(L.secret_locked)munlock(&L.secret,sizeof L.secret);lock_auth_close(&L.auth);
 // If the compositor explicitly ends the ext-session-lock object, follow its required cleanup.
 // On all other post-lock failures, disconnect WITHOUT an unlock request (compositor retains lock).
 if(L.l&&L.finished){if(L.locked)ext_session_lock_v1_unlock_and_destroy(L.l);else ext_session_lock_v1_destroy(L.l);L.l=NULL;if(L.d)wl_display_roundtrip(L.d);}
 while(L.outputs){struct output*o=L.outputs;L.outputs=o->next;remove_surface(o);}
 while(L.seats){struct seat*s=L.seats;L.seats=s->next;drop_keyboard(s);drop_pointer(s);drop_touch(s);wl_seat_destroy(s->wl);free(s);}
 if(L.m)ext_session_lock_manager_v1_destroy(L.m);if(L.shm)wl_shm_destroy(L.shm);if(L.c)wl_compositor_destroy(L.c);if(L.r)wl_registry_destroy(L.r);if(L.d)wl_display_disconnect(L.d);if(L.xkb)xkb_context_unref(L.xkb);
}
