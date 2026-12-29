#include "../native/google_calendar_http.h"
#include "../native/google_calendar_secret.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 GoogleHttpResponse response={0};GoogleSecret value={0};
 assert(!google_http_available()&&!google_secret_available());
 assert(google_http_get(GOOGLE_HTTP_EVENTS,"fixture",NULL,NULL,NULL,NULL,"inert",NULL,&response)<0&&!response.body);
 assert(google_http_oauth(GOOGLE_HTTP_TOKEN,(const uint8_t*)"code=x",6,NULL,&response)<0&&!response.body);
 assert(google_secret_load("00112233445566778899aabbccddeeff",FALSE,NULL,&value)==GOOGLE_SECRET_UNAVAILABLE&&!value.data);
 assert(google_secret_store("00112233445566778899aabbccddeeff",(const uint8_t*)"inert",5,TRUE,NULL)==GOOGLE_SECRET_UNAVAILABLE);
 assert(google_secret_erase("00112233445566778899aabbccddeeff",TRUE,NULL)==GOOGLE_SECRET_UNAVAILABLE);
 puts("PASS: optional Google transport and credentials fail closed without build headers");
}
