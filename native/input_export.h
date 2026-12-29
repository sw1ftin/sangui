#ifndef SANGUI_INPUT_EXPORT_H
#define SANGUI_INPUT_EXPORT_H
/* Write only canonical allowlisted Lua in Sangui's own generated directory.
 * Return 0 for exact success, -1 for refusal/failure; does not reload anything. */
int input_export_write(const char *root,int id,int units);
#endif
