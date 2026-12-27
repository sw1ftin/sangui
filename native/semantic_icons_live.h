#ifndef SANGUI_SEMANTIC_ICONS_LIVE_H
#define SANGUI_SEMANTIC_ICONS_LIVE_H
#include "semantic_icons.h"
/* One process config snapshot with bounded lazily prepared output-scale caches.
 * Passing NULL selects the ordinary XDG Sangui config root. */
void semantic_live_load(const char *root);
void semantic_live_close(void);
const char *semantic_live_pack(void);
const char *semantic_live_override(const char *role);
const char *semantic_live_resolved(const char *role);
int semantic_live_set_pack(const char *pack);
int semantic_live_set_role(const char *role,const char *asset);
int semantic_live_reset(const char *role);
int semantic_live_reset_all(void);
int semantic_live_import(const char *role,const char *absolute_png);
/* Only prepare on configuration/scale changes (no file access or mask decoding
 * in draw). Prepare is idempotent and can be called at shell frame begin. */
void semantic_live_prepare(int scale);
void semantic_live_prepare_preview(int scale);
int semantic_live_draw(cairo_t*,const char *role,double x,double y,int size,uint32_t color);
int semantic_live_preview(cairo_t*,const char *role,const char *asset,double x,double y,int size,uint32_t color);
#endif
