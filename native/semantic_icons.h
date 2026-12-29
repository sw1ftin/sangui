#ifndef SANGUI_SEMANTIC_ICONS_H
#define SANGUI_SEMANTIC_ICONS_H
#include <cairo/cairo.h>
#include <stdint.h>
#define SEMANTIC_ROLE_LIMIT 55

/* Opaque cache; one per host display/session. No XDG icon changes. */
typedef struct SemanticIcons SemanticIcons;
SemanticIcons *semantic_icons_new(void);
void semantic_icons_free(SemanticIcons *icons);
int semantic_icons_count(void);
const char *semantic_icons_role(int index);
int semantic_icons_cached(const SemanticIcons *icons);
int semantic_icons_role_index(const char *role);
const char *semantic_icons_default_asset(const char *pack,const char *role);
int semantic_icons_asset_valid(const char *role,const char *asset);
int semantic_icons_choice_count(const char *role);
const char *semantic_icons_choice(const char *role,int index);
int semantic_icons_has_local(const SemanticIcons *icons,const char *role);

/* Prepare outside draw/animation paths; at most 96 masks, up to 96 physical
 * pixels square. `asset` is Blood-resolved ID, not a path. Invalid/missing IDs
 * try one built-in rail default; unknown role returns 0 (legacy glyph).
 * Clear on config/scale change if desired; imports invalidate that role. */
int semantic_icons_prepare(SemanticIcons *,const char *role,const char *asset,int size,int scale);
void semantic_icons_clear(SemanticIcons *);
/* No file I/O, SVG/PNG decode, or mask allocation. Returns 0 on cache miss;
 * call the host's old vector glyph as final fallback. `rgb` is 0xRRGGBB. */
int semantic_icons_draw(SemanticIcons *,cairo_t *,const char *role,const char *asset,double x,double y,int size,int scale,uint32_t rgb);

/* Explicit selected absolute path only: bounded PNG and no symlinks in path.
 * store_dirfd must be an open owner-only directory controlled by host config.
 * Validates then atomically persists as <role>.png. On error the previous
 * imported icon remains unchanged. Only set local:<role> after success.
 * On startup load_local reads that exact managed slot, not the original path. */
int semantic_icons_import(SemanticIcons *,const char *role,const char *absolute_path,int store_dirfd);
int semantic_icons_load_local(SemanticIcons *,const char *role,int store_dirfd);
#endif
