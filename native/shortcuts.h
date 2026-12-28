#ifndef SANGUI_SHORTCUTS_H
#define SANGUI_SHORTCUTS_H
#include <stddef.h>
#include <stdint.h>

#define SHORTCUT_MAX_COUNT 1024
#define SHORTCUT_MAX_REPLY (1024*1024)
enum {
 SHORTCUT_RELEASE=1, SHORTCUT_REPEAT=2, SHORTCUT_LOCKED=4, SHORTCUT_MOUSE=8,
 SHORTCUT_CATCH_ALL=16, SHORTCUT_LONG_PRESS=32, SHORTCUT_NON_CONSUMING=64,
 SHORTCUT_UNIVERSAL=128
};
typedef struct {
 int32_t mask,keycode,flags;
 char key[96],submap[96],dispatcher[96],description[256],safe_arg[16];
} ShortcutRecord;
typedef struct {
 int count,omitted,truncated;
 ShortcutRecord records[SHORTCUT_MAX_COUNT];
} ShortcutSnapshot;
/* Parse a complete bounded read-only j/binds reply. Raw arg is deliberately
 * not retained: only narrow numeric or direction operands of known dispatchers. */
int shortcuts_fetch_fd(int fd,ShortcutSnapshot*out);
int shortcuts_fetch(ShortcutSnapshot*out);
int shortcuts_parse(const char*wire,size_t length,ShortcutSnapshot*out);
#endif
