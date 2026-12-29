#ifndef SANGUI_TYPEFACE_H
#define SANGUI_TYPEFACE_H
#include <stdbool.h>
#include <cairo/cairo.h>
void typeface_configure(const char* family, int scale);
void typeface_font(cairo_t*, int size, int bold, int mono);
const char* typeface_effective(int bold);
void typeface_refresh(void);
int typeface_count(void);
const char* typeface_name(int index);
int typeface_index(const char* family);
bool typeface_matches(int index,const char* query);
bool typeface_family_valid(const char* family);
#endif
