#include "history.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
static bool contains_ci(const char *s,const char *q) {
 for(;*s;s++){size_t i=0;while(q[i]&&s[i]&&tolower((unsigned char)s[i])==tolower((unsigned char)q[i]))i++;if(!q[i])return true;} return false;
}
const char *clip_mime(const char *const *mimes,size_t count) {
 const char *text=NULL,*utf8=NULL,*png=NULL;
 if(count>64)return NULL;
 for(size_t i=0;i<count;i++){
   const char *s=mimes[i];if(!s||strlen(s)>128)return NULL;
   if(contains_ci(s,"password")||contains_ci(s,"secret")||contains_ci(s,"private")||contains_ci(s,"sensitive")||contains_ci(s,"keepass")||contains_ci(s,"bitwarden")||contains_ci(s,"1password")||contains_ci(s,"concealed")||contains_ci(s,"no-history"))return NULL;
   if(!strcmp(s,"text/plain;charset=utf-8"))utf8=s;
   else if(!strcmp(s,"text/plain")||!strcmp(s,"UTF8_STRING"))text=s;
   else if(!strcmp(s,"image/png"))png=s;
 }
 return png?png:utf8?utf8:text;
}
void clip_wipe(void *p,size_t n){volatile unsigned char *b=p;while(n--)*b++=0;}
static void drop(struct clip_history *h,size_t i) {
 struct clip_item *p=&h->items[i];clip_wipe(p->data,p->size);free(p->data);h->bytes-=p->size;
 memmove(p,p+1,(h->count-i-1)*sizeof *p);h->count--;h->revision++;memset(&h->items[h->count],0,sizeof *p);
}
void clip_clear(struct clip_history *h){while(h->count)drop(h,h->count-1);}
void clip_enable(struct clip_history *h,bool enabled){if(h->enabled!=enabled)h->revision++;h->enabled=enabled;if(!enabled)clip_clear(h);}
void clip_expire(struct clip_history *h,uint64_t now){for(size_t i=h->count;i>0;i--)if(!h->items[i-1].pinned&&now>=h->items[i-1].stamp&&now-h->items[i-1].stamp>=CLIP_TTL)drop(h,i-1);}
const struct clip_item *clip_get(const struct clip_history *h,uint64_t id){for(size_t i=0;i<h->count;i++)if(h->items[i].id==id)return &h->items[i];return NULL;}
bool clip_delete(struct clip_history *h,uint64_t id){for(size_t i=0;i<h->count;i++)if(h->items[i].id==id){drop(h,i);return true;}return false;}
static size_t first_recent(const struct clip_history *h){size_t i=0;while(i<h->count&&h->items[i].pinned)i++;return i;}
static void move_item(struct clip_history *h,size_t from,size_t to){
 if(from==to)return;
 struct clip_item item=h->items[from];
 if(from>to)memmove(h->items+to+1,h->items+to,(from-to)*sizeof item);
 else memmove(h->items+from,h->items+from+1,(to-from)*sizeof item);
 h->items[to]=item;
}
bool clip_pin(struct clip_history *h,uint64_t id,uint64_t now){
 if(!h->enabled)return false;
 for(size_t i=0;i<h->count;i++)if(h->items[i].id==id){
   size_t pins=first_recent(h);
   bool pin=!h->items[i].pinned;h->items[i].pinned=pin;
   if(!pin)h->items[i].stamp=now; /* Unpin starts a fresh ordinary lifetime. */
   move_item(h,i,pin?0:pins-1);h->revision++;return true;
 }
 return false;
}
bool clip_text_valid(const unsigned char *b,size_t n){
 for(size_t i=0;i<n;){unsigned char c=b[i++];if(!c)return false;if(c<128)continue;unsigned m;uint32_t u;
 if(c>=0xc2&&c<=0xdf){m=1;u=c&31;}else if(c>=0xe0&&c<=0xef){m=2;u=c&15;}else if(c>=0xf0&&c<=0xf4){m=3;u=c&7;}else return false;
 if(n-i<m)return false;
 unsigned len=m;while(m--){c=b[i++];if((c&0xc0)!=0x80)return false;u=(u<<6)|(c&63);}
 if((len==2&&u<0x800)||(len==3&&u<0x10000)||(u>=0xd800&&u<=0xdfff)||u>0x10ffff)return false;
 }return true;
}
bool clip_add(struct clip_history *h,enum clip_kind kind,const void *data,size_t size,uint64_t now){
 if(!h->enabled||!data||!size||size>CLIP_MAX_ITEM)return false;
 if(kind==CLIP_TEXT){if(!clip_text_valid(data,size))return false;}
 else if(kind==CLIP_PNG){if(size<24||memcmp(data,"\x89PNG\r\n\x1a\n",8))return false;}
 else return false;
 clip_expire(h,now);
 for(size_t i=0;i<h->count;i++)if(h->items[i].kind==kind&&h->items[i].size==size&&!memcmp(h->items[i].data,data,size)){
   h->items[i].stamp=now;if(!h->items[i].pinned)move_item(h,i,first_recent(h));h->revision++;return true;
 }
 size_t removable=0,unpinned=0;
 for(size_t i=0;i<h->count;i++)if(!h->items[i].pinned){removable+=h->items[i].size;unpinned++;}
 if((h->count==CLIP_MAX_ENTRIES&&!unpinned)||h->bytes+size>CLIP_MAX_BYTES+removable)return false;
 unsigned char *b=malloc(size);if(!b)return false;memcpy(b,data,size);
 while(h->count==CLIP_MAX_ENTRIES||h->bytes+size>CLIP_MAX_BYTES){
   size_t i=h->count;while(i&&h->items[i-1].pinned)i--;if(!i){clip_wipe(b,size);free(b);return false;}drop(h,i-1);
 }
 size_t at=first_recent(h);memmove(h->items+at+1,h->items+at,(h->count-at)*sizeof *h->items);
 h->items[at]=(struct clip_item){.id=++h->serial,.stamp=now,.kind=kind,.size=size,.data=b};h->count++;h->bytes+=size;h->revision++;return true;
}
