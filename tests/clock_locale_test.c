#define _GNU_SOURCE
#include <assert.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../native/clock_locale.h"

static void expect(const char*locale,int token,const char*want){
 char out[128];int n=clock_locale_read(locale,2026,12,27,6,360,token,out,sizeof out);
 assert(n==(int)strlen(want));assert(!strcmp(out,want));
}
int main(void){
 const char*before=setlocale(LC_TIME,NULL);assert(before);char*saved=strdup(before);assert(saved);
 expect("C",0,"Dec");expect("C",1,"December");expect("C",2,"Sun");expect("C",3,"Sunday");
 expect("C",4,"12/27/26");expect("C",5,"AM");expect("C",6,"PM");expect("C",7,"December");
 assert(clock_locale_week_start("C")==6);
 char out[128];assert(clock_locale_read("sangui_missing_LOCALE.UTF-8",2026,12,27,6,360,0,out,sizeof out)<0);
 assert(clock_locale_week_start("sangui_missing_LOCALE.UTF-8")<0);
 assert(clock_locale_read("../C",2026,12,27,6,360,0,out,sizeof out)<0);
 assert(clock_locale_read("C",2026,13,27,6,360,0,out,sizeof out)<0);
 assert(clock_locale_read("C",2026,12,27,6,360,10,out,sizeof out)<0);
 assert(clock_locale_read("C",2026,12,27,6,360,1,out,2)<0);
 locale_t russian=newlocale(LC_TIME_MASK|LC_CTYPE_MASK,"ru_RU.UTF-8",(locale_t)0);
 if(russian){
  freelocale(russian);expect("ru_RU.UTF-8",1,"декабря");expect("ru_RU.UTF-8",4,"27.12.2026");
  assert(clock_locale_week_start("ru_RU.UTF-8")==0);
 }
 locale_t british=newlocale(LC_TIME_MASK|LC_CTYPE_MASK,"en_GB.UTF-8",(locale_t)0);
 if(british){freelocale(british);assert(clock_locale_week_start("en_GB.UTF-8")==0);}
 assert(!strcmp(saved,setlocale(LC_TIME,NULL)));free(saved);
 clock_locale_clear();
 expect("C",0,"Dec");clock_locale_clear();
 puts("PASS: explicit installed locales, week start, bounded tokens, unknown locale rejection and no global locale mutation");
}
