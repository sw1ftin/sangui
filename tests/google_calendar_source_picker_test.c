#include "../native/google_calendar_source_picker.h"
#include <assert.h>
#include <string.h>
int main(void){
 static const uint8_t raw[]="first\0Personal\0second\0Work";GPtrArray*a=google_source_options_parse(raw,sizeof raw);
 assert(a&&a->len==2&&!strcmp(google_source_option_id(a,2),"second")&&!strcmp(google_source_option_label(a,2),"Work"));
 assert(google_source_option_index(a,"first")==1&&google_source_option_index(a,"missing")==-1&&google_source_option_index(a,"")==0);
 assert(!strcmp(google_source_option_id(a,0),"")&&!google_source_option_id(a,3));g_ptr_array_unref(a);
 assert(!google_source_options_parse(raw,sizeof raw-1));
 static const uint8_t dup[]="first\0Personal\0first\0Work";assert(!google_source_options_parse(dup,sizeof dup));
 static const uint8_t control[]="first\0Bad\nname";assert(!google_source_options_parse(control,sizeof control));
 a=google_source_options_parse(NULL,0);assert(a&&!a->len);g_ptr_array_unref(a);
 g_print("PASS: bounded complete source picker payload, exact identities and no duplicate or control labels\n");
}
