#include "../native/auth.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 struct lock_secret s={0};
 assert(lock_secret_append(&s,"a",1));
 assert(lock_secret_append(&s,"\xc3\xa9",2));
 assert(s.len==3 && lock_secret_count(&s)==2);
 lock_secret_backspace(&s); assert(s.len==1 && s.bytes[1]==0 && s.bytes[2]==0);
 assert(!lock_secret_append(&s,"\x01",1));
 lock_secret_clear(&s);assert(s.len==0);for(unsigned i=0;i<sizeof s.bytes;i++)assert(s.bytes[i]==0);
 assert(!lock_secret_append(&s,"",0));
 puts("secret buffer: UTF-8 count/backspace, no controls, clear");
}
