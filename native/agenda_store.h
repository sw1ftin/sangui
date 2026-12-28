#ifndef SANGUI_AGENDA_STORE_H
#define SANGUI_AGENDA_STORE_H
#include <stddef.h>
#include <stdint.h>
/* Zero length means a genuinely absent file, not invalid/empty contents. */
int agenda_store_read(uint8_t *out,size_t cap);
/* Compare exact last loaded bytes before replacing; expected length 0 means missing. */
int agenda_store_save(const uint8_t *expected,size_t expected_len,const uint8_t *data,size_t len);
#endif
