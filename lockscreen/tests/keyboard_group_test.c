#include "../native/keyboard_group.h"
#include <assert.h>
#include <stdio.h>
#include <xkbcommon/xkbcommon.h>
static struct xkb_keymap* map(struct xkb_context*c,const char*layout){struct xkb_rule_names rules={.layout=layout};struct xkb_keymap*m=xkb_keymap_new_from_names(c,&rules,XKB_KEYMAP_COMPILE_NO_FLAGS);assert(m);return m;}
int main(void){
 struct xkb_context*c=xkb_context_new(XKB_CONTEXT_NO_FLAGS);assert(c);
 struct xkb_keymap*m=map(c,"us,ru");struct xkb_state*s=xkb_state_new(m);assert(s);
 struct lock_keyboard_group g={0};
 assert(lock_group_label(&g,s)==0);
 lock_group_modifiers(&g,s,0,0,0,1,false,true);assert(lock_group_label(&g,s)==2);assert(!lock_group_ready(&g,s));
 lock_group_begin(&g,s,true);assert(lock_group_ready(&g,s));assert(lock_group_label(&g,s)==1);assert(xkb_state_key_get_one_sym(s,28)==XKB_KEY_t);
 lock_group_modifiers(&g,s,0,0,0,1,true,true);assert(lock_group_label(&g,s)==1); // repeated server mask preserves explicit local default
 assert(lock_group_cycle(&g,s));assert(lock_group_label(&g,s)==2);assert(xkb_state_key_get_one_sym(s,28)==XKB_KEY_Cyrillic_ie);
 lock_group_modifiers(&g,s,0,0,0,1,true,true);assert(lock_group_label(&g,s)==2); // same compositor group does not reset local selection
 lock_group_modifiers(&g,s,0,0,0,0,true,true);assert(lock_group_label(&g,s)==1);
 lock_group_modifiers(&g,s,0,0,0,1,true,true);assert(lock_group_label(&g,s)==2); // actual group change wins
 g=(struct lock_keyboard_group){0};lock_group_modifiers(&g,s,0,0,0,1,false,false);lock_group_begin(&g,s,false);assert(lock_group_label(&g,s)==2);
 xkb_state_unref(s);xkb_keymap_unref(m);
 m=map(c,"ru,de");s=xkb_state_new(m);g=(struct lock_keyboard_group){0};
 lock_group_modifiers(&g,s,0,0,0,1,false,true);lock_group_begin(&g,s,true);assert(lock_group_label(&g,s)==11);assert(lock_group_ready(&g,s));
 assert(lock_group_cycle(&g,s));assert(lock_group_label(&g,s)==2);
 lock_group_modifiers(&g,s,0,0,0,99,true,true);assert(!lock_group_ready(&g,s));assert(lock_group_label(&g,s)==0);
 xkb_state_unref(s);xkb_keymap_unref(m);
 m=map(c,"us,gb,ru");s=xkb_state_new(m);g=(struct lock_keyboard_group){0};
 lock_group_modifiers(&g,s,0,0,0,1,false,true);lock_group_begin(&g,s,true);assert(lock_group_label(&g,s)==1);assert(lock_group_effective(&g,s)==1);
 struct xkb_state*other=xkb_state_new(m);struct lock_keyboard_group independent={0};
 lock_group_modifiers(&independent,other,0,0,0,2,true,false);assert(lock_group_label(&independent,other)==2);assert(lock_group_effective(&g,s)==1);
 xkb_state_unref(other);xkb_state_unref(s);xkb_keymap_unref(m);xkb_context_unref(c);puts("XKB group: English override, actual Russian, last, no English, explicit cycle, actual compositor change");
}
