#pragma once
#include <stddef.h>
#include <stdint.h>
/* Saves only an explicitly selected and validated image. Returns owned path. */
char *wallhaven_store_image(const char *root,const char *url,const uint8_t *bytes,size_t size,int width,int height);
/* Converts a bounded JPEG thumbnail into a small trusted PNG. */
uint8_t *wallhaven_thumbnail(const uint8_t *bytes,size_t size,size_t *out_size);
