#ifndef SANGUI_FILE_CHOOSER_H
#define SANGUI_FILE_CHOOSER_H
#include <gio/gio.h>
#include <stdbool.h>
#include <stdint.h>
typedef struct _cairo cairo_t;

typedef struct FileChooser FileChooser;
enum FileChooseKind { FILE_CHOOSE_IMAGE=1,FILE_CHOOSE_VIDEO,FILE_CHOOSE_DIRECTORY,FILE_CHOOSE_PNG,
    FILE_CHOOSE_SAVE_PNG,FILE_CHOOSE_ANY,FILE_CHOOSE_AVATAR,FILE_CHOOSE_PLUGIN,FILE_CHOOSE_ICON };
enum FileChooseState { FILE_CHOOSE_IDLE=0,FILE_CHOOSE_PENDING,FILE_CHOOSE_SELECTED,FILE_CHOOSE_CANCELLED,
    FILE_CHOOSE_UNAVAILABLE,FILE_CHOOSE_ERROR };
/* System chooser is the default. Start only on an explicit Browse action.
 * `parent` can be empty for an unexported Wayland/layer-shell surface. */
FileChooser *file_chooser_begin(int kind,const char *current,const char *title,const char *parent);
int file_chooser_state(const FileChooser *);
const char *file_chooser_path(const FileChooser *); /* borrowed until free; selected only */
void file_chooser_cancel(FileChooser *);
void file_chooser_free(FileChooser *);
int file_chooser_pending(void); /* pending operations, including late cleanup */
int file_chooser_dispatch(void); /* bounded nonblocking default-context iteration */
/* Optional native chooser: same state/path/cancel/free contract. No portal
 * request or periodic idle wake. Only call this for the selected provider or
 * an explicit fallback. The host owns overlay draw/input routing. */
FileChooser *file_chooser_begin_native(int kind,const char *current,const char *title,const char *parent);
int file_chooser_is_native(const FileChooser *);
enum FilePickAction { FILE_PICK_UP=1,FILE_PICK_DOWN,FILE_PICK_PAGE_UP,FILE_PICK_PAGE_DOWN,
    FILE_PICK_ENTER,FILE_PICK_BACK,FILE_PICK_ESCAPE,FILE_PICK_TAB,FILE_PICK_HIDDEN,
    FILE_PICK_SCROLL_UP,FILE_PICK_SCROLL_DOWN,FILE_PICK_TEXT,FILE_PICK_HOME,FILE_PICK_OPEN,
    FILE_PICK_BACKSPACE,FILE_PICK_LEFT,FILE_PICK_RIGHT,FILE_PICK_SELECT_ALL };
/* Colors: surface, card, border, text, muted, accent, on-accent, hover. */
void file_chooser_native_draw(FileChooser *,cairo_t *,int x,int y,int w,int h,const uint32_t colors[8]);
int file_chooser_native_click(FileChooser *,int x,int y);
int file_chooser_native_hit(const FileChooser *,int x,int y); /* 0 passive,1 pointer,2 text */
int file_chooser_native_input(FileChooser *,int action,const char *text);
const char *file_chooser_native_text(const FileChooser *);
int file_chooser_native_text_focus(const FileChooser *);
/* Helpers also serve the optional Sangui picker; they never create/write files. */
bool file_chooser_path_valid(int kind,const char *path);
char *file_chooser_uri_path(int kind,const char *uri); /* g_free */
GVariant *file_chooser_options(int kind,const char *token,const char *current); /* ref owned */
#endif
