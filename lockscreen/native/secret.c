#define _GNU_SOURCE
#include "auth.h"
#include <glib.h>
#include <string.h>

void lock_secret_clear(struct lock_secret*s){explicit_bzero(s,sizeof *s);}
bool lock_secret_append(struct lock_secret*s,const char*t,size_t n){
 if(!n||n>4||s->len+n>=sizeof s->bytes||!g_utf8_validate(t,(gssize)n,NULL))return false;
 gunichar c=g_utf8_get_char(t);if(g_unichar_iscntrl(c)||g_utf8_next_char(t)!=t+n)return false;
 memcpy(s->bytes+s->len,t,n);s->len+=n;s->bytes[s->len]=0;return true;
}
void lock_secret_backspace(struct lock_secret*s){if(!s->len)return;size_t old=s->len;do{s->len--;}while(s->len&&(s->bytes[s->len]&0xc0)==0x80);explicit_bzero(s->bytes+s->len,old-s->len);}
int lock_secret_count(const struct lock_secret*s){return (int)g_utf8_strlen(s->bytes,(gssize)s->len);}
