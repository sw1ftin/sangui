#include "app_theme_writer.h"
#include "config.h"
#include <stdint.h>
#include <string.h>
int32_t sangui_shm_app_theme_mask(void){return cfg_app_theme_mask();}
uint32_t sangui_shm_app_theme_revision(void){return cfg_palette_revision();}
int32_t sangui_shm_app_theme_font(uint8_t*out,uint64_t cap){
 if(!out||cap!=129)return -1;char*font=cfg_font_family();size_t size=font?strlen(font):0;
 if(!size||size>128){g_free(font);return -1;}memcpy(out,font,size);g_free(font);return (int32_t)size;
}
int32_t sangui_shm_app_theme_font_scale(void){return cfg_font_scale();}
int32_t sangui_shm_app_theme_write(int32_t format,const uint8_t*content,uint64_t size){
 if(size>16384)return -1;
 return app_theme_write(cfg_app_theme_root(),format,(const char*)content,(size_t)size);
}
