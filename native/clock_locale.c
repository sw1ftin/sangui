#define _GNU_SOURCE
#include "clock_locale.h"
#include <iconv.h>
#include <langinfo.h>
#include <locale.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <strings.h>
#include <time.h>

struct locale_item {char name[65];locale_t locale;bool used;};
static struct locale_item cache[8];
static unsigned next;
static int valid_name(const char*name){
 if(!name||!*name||strlen(name)>64)return 0;
 for(const unsigned char*p=(const unsigned char*)name;*p;p++){
  unsigned c=*p;
  if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='.'||c=='_'||c=='-'||c=='@'))return 0;
 }
 return 1;
}
static locale_t locale_for(const char*name){
 if(!valid_name(name))return (locale_t)0;
 for(int i=0;i<8;i++)if(cache[i].used&&!strcmp(cache[i].name,name))return cache[i].locale;
 struct locale_item*slot=&cache[next++%8];
 if(slot->locale)freelocale(slot->locale);
 strcpy(slot->name,name);slot->used=true;
 slot->locale=newlocale(LC_TIME_MASK|LC_CTYPE_MASK,!strcmp(name,"system")?"":name,(locale_t)0);
 return slot->locale;
}
void clock_locale_clear(void){
 for(int i=0;i<8;i++)if(cache[i].locale)freelocale(cache[i].locale);
 memset(cache,0,sizeof cache);next=0;
}
int clock_locale_week_start(const char*name){
 locale_t l=locale_for(name);if(!l)return -1;
 unsigned first=(unsigned char)*nl_langinfo_l(_NL_TIME_FIRST_WEEKDAY,l);
 uint32_t origin=(uint32_t)(uintptr_t)nl_langinfo_l(_NL_TIME_WEEK_1STDAY,l);
 if(first<1||first>7)return -1;
 int monday=origin==19971130?6:origin==19971201?0:-1;
 return monday<0?-1:(monday+(int)first-1)%7;
}
static int utf8(locale_t l,char*raw,size_t len,char*out,size_t cap){
 if(!cap)return -1;
 const char*codeset=nl_langinfo_l(CODESET,l);
 if(!strcasecmp(codeset,"UTF-8")){if(len>=cap)return -1;memcpy(out,raw,len);out[len]=0;return (int)len;}
 iconv_t converter=iconv_open("UTF-8",codeset);if(converter==(iconv_t)-1)return -1;
 char*src=raw,*dest=out;size_t left=len,space=cap-1;
 int n=-1;
 if(iconv(converter,&src,&left,&dest,&space)!=(size_t)-1&&!left){*dest=0;n=(int)(dest-out);}
 iconv_close(converter);return n;
}
int clock_locale_read(const char*name,int year,int month,int day,int weekday,int year_day,int token,char*out,size_t cap){
 static const char*formats[]={"%b","%B","%a","%A","%x","%p","%p","%OB"};
 if(!out||!cap||cap>256||year<1||year>9999||month<1||month>12||day<1||day>31||weekday<0||weekday>6||year_day<0||year_day>365||token<0||token>=8)return -1;
 out[0]=0;
 locale_t l=locale_for(name);if(!l)return -1;
 struct tm date={.tm_year=year-1900,.tm_mon=month-1,.tm_mday=day,.tm_wday=(weekday+1)%7,.tm_yday=year_day,.tm_hour=token==6?13:1,.tm_isdst=-1};
 char raw[256];size_t n=strftime_l(raw,sizeof raw,formats[token],&date,l);
 if(token==7&&(!n||!strcmp(raw,"%OB")))n=strftime_l(raw,sizeof raw,"%B",&date,l);
 if(!n)return token==5||token==6?0:-1;
 return utf8(l,raw,n,out,cap);
}
static int copy_name(const uint8_t*name,uint64_t size,char*out){if(!name||!size||size>64||memchr(name,0,size))return -1;memcpy(out,name,size);out[size]=0;return valid_name(out)?0:-1;}
int32_t sangui_shm_clock_locale_read(const uint8_t*name,uint64_t size,int32_t year,int32_t month,int32_t day,int32_t weekday,int32_t year_day,int32_t token,uint8_t*out,uint64_t cap){
 char locale[65];if(copy_name(name,size,locale)!=0||cap>256)return -1;
 return clock_locale_read(locale,year,month,day,weekday,year_day,token,(char*)out,(size_t)cap);
}
int32_t sangui_shm_clock_locale_week(const uint8_t*name,uint64_t size){char locale[65];return copy_name(name,size,locale)==0?clock_locale_week_start(locale):-1;}
void sangui_shm_clock_locale_clear(void){clock_locale_clear();}
