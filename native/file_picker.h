#ifndef SANGUI_FILE_PICKER_INTERNAL_H
#define SANGUI_FILE_PICKER_INTERNAL_H
#include "file_chooser.h"
typedef struct NativePicker NativePicker;
NativePicker *picker_new(int kind,const char *current,const char *title);
void picker_free(NativePicker *);
const char *picker_result(const NativePicker *);
const char *picker_text(const NativePicker *);
int picker_text_focus(const NativePicker *);
int picker_count(const NativePicker *);
int picker_truncated(const NativePicker *);
int picker_input(NativePicker *,int action,const char *text);
int picker_click(NativePicker *,int x,int y);
int picker_hit(const NativePicker *,int x,int y);
void picker_draw(NativePicker *,cairo_t *,int x,int y,int w,int h,const uint32_t colors[8]);
#endif
