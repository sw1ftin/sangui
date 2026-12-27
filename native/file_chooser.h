#ifndef SANGUI_FILE_CHOOSER_H
#define SANGUI_FILE_CHOOSER_H
#include <gio/gio.h>
#include <stdbool.h>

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
/* Helpers also serve the optional Sangui picker; they never create/write files. */
bool file_chooser_path_valid(int kind,const char *path);
char *file_chooser_uri_path(int kind,const char *uri); /* g_free */
GVariant *file_chooser_options(int kind,const char *token,const char *current); /* ref owned */
#endif
