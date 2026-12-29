#ifndef SANGUI_INPUT_SNAPSHOT_H
#define SANGUI_INPUT_SNAPSHOT_H
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#define INPUT_LIMIT 96
#define INPUT_REPLY_LIMIT (256*1024)
enum {INPUT_POINTER=1,INPUT_KEYBOARD=2};
enum {INPUT_UNKNOWN=0,INPUT_BOOL,INPUT_INT,INPUT_FLOAT,INPUT_STRING};
enum {INPUT_SENSITIVITY,INPUT_ACCEL,INPUT_NATURAL,INPUT_TAP,INPUT_DWT,INPUT_TOUCH_NATURAL,INPUT_TOUCH_SCROLL,INPUT_CLICKFINGER,INPUT_LAYOUT,INPUT_REPEAT_RATE,INPUT_REPEAT_DELAY,INPUT_OPTION_COUNT};
typedef struct {int kind,enabled,main,active_index;char name[192],layout[128],variant[128],options[256],active[192];bool speed_known,scroll_known;double speed,scroll;} InputDevice;
typedef struct {int type,explicit_set;int32_t integer;double number;char text[256];} InputValue;
typedef struct {int count,omitted;bool truncated;InputDevice devices[INPUT_LIMIT];InputValue options[INPUT_OPTION_COUNT];} InputSnapshot;
int input_devices_parse(const char*,size_t,InputSnapshot*);
int input_option_parse(int,const char*,size_t,InputValue*);
int input_query_fd(int fd,int option,bool legacy,char*,size_t,int timeout_ms);
int input_snapshot_load(InputSnapshot*);
int input_layout_count(const char*);
bool input_layout_device_name(const char*);
int input_devices_load(InputSnapshot*);
/* The only mutating helper: one explicitly named device, literal next. */
int input_layout_next_fd(int fd,const char*name,int timeout_ms);
int input_layout_next_device(const char*name);
#endif
