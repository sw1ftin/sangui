#include "clipboard_bridge.h"
#include "config.h"
void shell_clip_detach(struct shell_clipboard *c){
 if(c->adapter)clip_wayland_close(c->adapter);
 c->adapter=NULL;c->attempted=false;clip_clear(&c->history);c->revision++;
}
bool shell_clip_sync(struct shell_clipboard *c,struct wl_registry *r,struct wl_seat *seat,bool enabled){
 uint64_t revision=c->revision;
 if(enabled!=c->history.enabled){
   if(!enabled)shell_clip_detach(c);
   clip_enable(&c->history,enabled);c->revision++;
 }
 if(enabled&&r&&seat&&c->global&&!c->attempted){
   c->attempted=true;c->adapter=clip_wayland_open(r,seat,c->global,&c->history);c->revision++;
 }
 return revision!=c->revision;
}
bool shell_clip_tick(struct shell_clipboard *c,uint64_t now){
 bool available=c->observed_available;
 size_t count=c->observed_count;
 bool changed=clip_wayland_tick(c->adapter,now);
 if(!c->adapter)clip_expire(&c->history,now);
 c->observed_available=clip_wayland_available(c->adapter);c->observed_count=c->history.count;
 if(changed||count!=c->observed_count||available!=c->observed_available){c->revision++;return true;}
 return false;
}
void shell_clip_roles(uint32_t r[7]){
 r[0]=cfg_color(C_BG);r[1]=cfg_color(C_CARD);r[2]=cfg_color(C_TEXT);
 r[3]=cfg_color(C_MUTED);r[4]=cfg_color(C_ACCENT);r[5]=cfg_color(C_LINE);r[6]=cfg_color(C_SELECTED);
}

bool shell_clip_click_valid(bool pressed,bool inside,uint64_t press_revision,uint64_t render_revision,uint64_t current_revision,struct clip_target press,struct clip_target release){
 return pressed&&inside&&press_revision==render_revision&&render_revision==current_revision&&press.action!=0&&press.action==release.action&&press.id==release.id;
}
