#define _GNU_SOURCE
#include "../native/config.h"
#include <assert.h>
#include <glib/gstdio.h>
#include <string.h>

extern void sangui_shm_palette_sample(const uint32_t*,uint64_t,const uint32_t*,uint64_t,uint64_t,uint64_t,uint32_t*,uint64_t);

int main(void){
 char *root=g_dir_make_tmp("sangui-palette-XXXXXX",NULL);assert(root);g_setenv("XDG_CONFIG_HOME",root,TRUE);
 cfg_load();uint32_t a[11],b[11],mid[11];sangui_shm_palette_target(a,11);sangui_shm_palette_present(a,11);
 assert(cfg_animation_enabled(MOTION_PALETTE)&&cfg_animation_ms(MOTION_PALETTE)==220);
 assert(cfg_set_theme(1)==0);sangui_shm_palette_target(b,11);assert(memcmp(a,b,sizeof a));
 for(int role=0;role<11;role++)assert(cfg_color(role)==a[role]);
 uint32_t target_border=cfg_theme_border();assert(target_border==b[C_FOCUS]);
 sangui_shm_palette_sample(a,11,b,11,110,220,mid,11);sangui_shm_palette_present(mid,11);
 for(int role=0;role<11;role++)assert(cfg_color(role)==mid[role]);
 assert(cfg_theme_border()==target_border&&cfg_target_color(C_ACCENT)==b[C_ACCENT]);
 sangui_shm_palette_sample(a,11,b,11,220,220,mid,11);sangui_shm_palette_present(mid,11);
 for(int role=0;role<11;role++)assert(cfg_color(role)==b[role]);
 assert(!cfg_set_animation_ms(MOTION_PALETTE,0)&&cfg_animation_ms(MOTION_PALETTE)==0);
 cfg_close();cfg_load();assert(cfg_animation_ms(MOTION_PALETTE)==0&&cfg_color(C_ACCENT)==b[C_ACCENT]);
 char *path=g_build_filename(root,"sangui","config.ini",NULL),*dir=g_path_get_dirname(path);cfg_close();g_remove(path);g_rmdir(dir);g_rmdir(root);g_free(path);g_free(dir);g_free(root);
 g_print("PASS palette frames share all roles, target export stays final, zero duration persists\n");
}
