#ifndef SANGUI_TEST_INPUT_EDIT_ENDPOINT_H
#define SANGUI_TEST_INPUT_EDIT_ENDPOINT_H
#include "input_edit_wire.h"
#include <stddef.h>
int input_edit_endpoint_path(const char*,const char*,char*,size_t);
int input_edit_local_observe(int,InputEditSeen*,int);
int input_edit_local_apply(const InputEditSeen*,int,int);
#endif
