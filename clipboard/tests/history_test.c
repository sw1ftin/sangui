#include "../native/history.h"
#include <assert.h>
#include <string.h>
#include <stdlib.h>
int main(void) {
 struct clip_history h={0};
 const char *secret[]={"text/plain","application/x-kde-passwordManagerHint"};
 const char *private[]={"application/x-keepassxc","text/plain"};
 const char *regular[]={"text/plain","text/plain;charset=utf-8"};
 assert(!clip_mime(secret,2)); assert(!clip_mime(private,2));
 assert(!strcmp(clip_mime(regular,2),"text/plain;charset=utf-8"));
 assert(!clip_add(&h,CLIP_TEXT,"abc",3,1));
 clip_enable(&h,true);
 assert(clip_add(&h,CLIP_TEXT,"abc",3,1));
 uint64_t a=h.items[0].id;
 assert(clip_add(&h,CLIP_TEXT,"abc",3,2));assert(h.count==1&&h.items[0].id==a);
 assert(clip_add(&h,CLIP_TEXT,"def",3,3));uint64_t b=h.items[0].id;
 assert(clip_pin(&h,a,3));assert(h.items[0].id==a&&h.items[0].pinned);
 assert(clip_add(&h,CLIP_TEXT,"ghi",3,4));uint64_t c=h.items[1].id;
 assert(h.items[0].id==a&&h.items[1].id==c&&h.items[2].id==b);
 assert(clip_pin(&h,b,4));assert(h.items[0].id==b&&h.items[1].id==a&&h.items[2].id==c);
 assert(clip_add(&h,CLIP_TEXT,"abc",3,5));assert(h.count==3&&h.items[1].id==a);
 clip_expire(&h,CLIP_TTL+6);
 assert(h.count==2&&h.items[0].id==b&&h.items[1].id==a&&h.bytes==6);
 assert(clip_pin(&h,b,CLIP_TTL+6));assert(!h.items[1].pinned&&h.items[0].id==a);
 assert(clip_delete(&h,a));assert(h.count==1&&h.items[0].id==b);
 clip_expire(&h,2*CLIP_TTL+5);assert(h.count==1);clip_expire(&h,2*CLIP_TTL+6);assert(!h.count);
 clip_clear(&h);assert(!h.count&&!h.bytes);
 for(unsigned i=0;i<CLIP_MAX_ENTRIES;i++){char v=(char)('a'+i);assert(clip_add(&h,CLIP_TEXT,&v,1,1));assert(clip_pin(&h,h.items[i].id,2));}
 assert(!clip_add(&h,CLIP_TEXT,"overflow",8,CLIP_TTL+1));assert(h.count==CLIP_MAX_ENTRIES);
 clip_expire(&h,CLIP_TTL+1);assert(h.count==CLIP_MAX_ENTRIES);
 clip_clear(&h);
 unsigned char *large=malloc(CLIP_MAX_ITEM);assert(large);
 for(unsigned i=0;i<4;i++){memset(large,'A'+i,CLIP_MAX_ITEM);assert(clip_add(&h,CLIP_TEXT,large,CLIP_MAX_ITEM,2));assert(clip_pin(&h,h.items[i].id,2));}
 assert(h.count==4&&h.bytes==CLIP_MAX_BYTES);
 memset(large,'E',CLIP_MAX_ITEM);assert(!clip_add(&h,CLIP_TEXT,large,CLIP_MAX_ITEM,CLIP_TTL+2));assert(h.count==4&&h.bytes==CLIP_MAX_BYTES);
 assert(clip_pin(&h,h.items[0].id,CLIP_TTL+2));assert(clip_add(&h,CLIP_TEXT,large,CLIP_MAX_ITEM,CLIP_TTL+2));assert(h.count==4&&h.bytes==CLIP_MAX_BYTES&&!h.items[3].pinned);
 free(large);
 assert(!clip_add(&h,CLIP_TEXT,"x",CLIP_MAX_ITEM+1,3));
 assert(!clip_add(&h,CLIP_TEXT,"a\0b",3,3));
 assert(!clip_add(&h,CLIP_TEXT,"\xc0\xaf",2,3));
 assert(!clip_add(&h,CLIP_PNG,"not a png",9,3));
 clip_enable(&h,false);assert(!h.count&&!h.bytes);
}
