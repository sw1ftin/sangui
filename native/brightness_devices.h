#ifndef SANGUI_BRIGHTNESS_DEVICES_H
#define SANGUI_BRIGHTNESS_DEVICES_H
#include <stdint.h>
#define SANGUI_BRIGHTNESS_LIMIT 24
struct brightness_device {int kind,value,max;uint64_t device,inode;char name[96];};
struct brightness_devices {int count;struct brightness_device rows[SANGUI_BRIGHTNESS_LIMIT];};
typedef int (*brightness_dispatch)(const char*const*,void*);
int brightness_devices_read(const char*,struct brightness_devices*);
int brightness_device_apply(const char*,const struct brightness_device*,int,brightness_dispatch,void*);
#endif
