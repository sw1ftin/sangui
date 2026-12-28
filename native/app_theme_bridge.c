#include "app_theme_writer.h"
#include "config.h"
#include <stdint.h>
int32_t sangui_shm_app_theme_mask(void){return cfg_app_theme_mask();}
uint32_t sangui_shm_app_theme_revision(void){return cfg_palette_revision();}
int32_t sangui_shm_app_theme_write(int32_t format,const uint8_t*content,uint64_t size){
 if(size>16384)return -1;
 return app_theme_write(cfg_app_theme_root(),format,(const char*)content,(size_t)size);
}
