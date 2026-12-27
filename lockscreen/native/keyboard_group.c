#include "keyboard_group.h"
#include <string.h>
#include <strings.h>

static xkb_layout_index_t group_count(struct xkb_state*s){return s?xkb_keymap_num_layouts(xkb_state_get_keymap(s)):0;}
static bool named(const char*name,const char*kind){size_t n=strlen(kind);return name&&!strncasecmp(name,kind,n)&&(!name[n]||name[n]==' '||name[n]=='(');}
static void apply(struct lock_keyboard_group*g,struct xkb_state*s){if(g->known&&s)xkb_state_update_mask(s,g->depressed,g->latched,g->locked,0,0,g->local);}
xkb_layout_index_t lock_group_effective(const struct lock_keyboard_group*g,struct xkb_state*s){return g->known&&s?xkb_state_serialize_layout(s,XKB_STATE_LAYOUT_EFFECTIVE):XKB_LAYOUT_INVALID;}
bool lock_group_ready(const struct lock_keyboard_group*g,struct xkb_state*s){return g->initialized&&lock_group_effective(g,s)<group_count(s);}
void lock_group_begin(struct lock_keyboard_group*g,struct xkb_state*s,bool english){
    if(g->initialized||!g->known||!s)return;
    g->local=g->server;
    if(english){struct xkb_keymap*m=xkb_state_get_keymap(s);if(!named(xkb_keymap_layout_get_name(m,g->local),"English"))for(xkb_layout_index_t i=0;i<group_count(s);i++)if(named(xkb_keymap_layout_get_name(m,i),"English")){g->local=i;break;}}
    g->initialized=true;apply(g,s);
}
void lock_group_modifiers(struct lock_keyboard_group*g,struct xkb_state*s,xkb_mod_mask_t dep,xkb_mod_mask_t lat,xkb_mod_mask_t locked,xkb_layout_index_t group,bool session_locked,bool english){
    if(!s||group>=group_count(s)){g->known=false;g->initialized=false;return;}
    if(!g->known||group!=g->server||!session_locked)g->local=group;
    g->known=true;g->server=group;g->depressed=dep;g->latched=lat;g->locked=locked;
    if(session_locked&&!g->initialized)lock_group_begin(g,s,english);else apply(g,s);
}
bool lock_group_cycle(struct lock_keyboard_group*g,struct xkb_state*s){
    if(!lock_group_ready(g,s)||group_count(s)<2)return false;
    g->local=(lock_group_effective(g,s)+1)%group_count(s);apply(g,s);return true;
}
int lock_group_label(const struct lock_keyboard_group*g,struct xkb_state*s){
    xkb_layout_index_t i=lock_group_effective(g,s);if(i>=group_count(s))return 0;
    const char*name=xkb_keymap_layout_get_name(xkb_state_get_keymap(s),i);
    if(named(name,"English"))return 1;
    if(named(name,"Russian"))return 2;
    return i<999?(int)i+10:0;
}
