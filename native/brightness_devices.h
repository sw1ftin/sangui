#ifndef SANGUI_BRIGHTNESS_DEVICES_H
#define SANGUI_BRIGHTNESS_DEVICES_H
#include <stdint.h>
#include <stddef.h>
#define SANGUI_BRIGHTNESS_LIMIT 24
struct brightness_device {int kind,value,max;uint64_t device,inode;char name[96];};
struct brightness_devices {int count;struct brightness_device rows[SANGUI_BRIGHTNESS_LIMIT];};
typedef int (*brightness_dispatch)(const char*const*,void*);
int brightness_devices_read(const char*,struct brightness_devices*);
int brightness_device_apply(const char*,const struct brightness_device*,int,brightness_dispatch,void*);
struct brightness_ddc {uint32_t bus;uint64_t connector_device,connector_inode,bus_device,bus_inode;char connector[96],edid_sha256[65],model[16];};
struct brightness_ddc_list {int count;struct brightness_ddc rows[SANGUI_BRIGHTNESS_LIMIT];};
int brightness_ddc_read(const char*,struct brightness_ddc_list*);
int brightness_ddc_matches(const char*,const struct brightness_ddc*);
struct brightness_ddc_value {int raw,max;char reply[129];};
typedef int (*brightness_exchange)(const char*const*,char*,size_t,void*);
int brightness_ddc_probe(const char*,const struct brightness_ddc*,brightness_exchange,void*,struct brightness_ddc_value*);
int brightness_ddc_apply(const char*,const struct brightness_ddc*,int,int,brightness_exchange,void*,struct brightness_ddc_value*);
#endif
