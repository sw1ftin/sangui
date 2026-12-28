#include "../native/paste_transport.h"
#include <assert.h>
#include <string.h>
int main(void){
 assert(paste_text_valid((const unsigned char*)"/home/demo/Проект",strlen("/home/demo/Проект")));
 assert(!paste_text_valid((const unsigned char*)"a\nb",3));
 assert(!paste_text_valid((const unsigned char*)"a\rb",3));
 assert(!paste_text_valid((const unsigned char*)"a\tb",3));
 assert(!paste_text_valid((const unsigned char*)"a\0b",3));
 assert(!paste_text_valid((const unsigned char*)"\xc0\xaf",2));
 assert(!paste_text_valid((const unsigned char*)"a\xe2\x80\xa8" "b",5));
 assert(paste_focused_field(150,true,true,0,false,false,false)==0);
 assert(paste_focused_field(150,false,true,0,false,false,false)==-1);
 assert(paste_focused_field(150,true,false,0,false,false,false)==-1);
 assert(paste_focused_field(71,true,true,0,false,false,true)==0);
 assert(paste_focused_field(71,false,true,0,false,false,true)==-1);
 assert(paste_focused_field(71,true,true,0,false,false,false)==-1);
 assert(paste_focused_field(3,true,true,0,false,true,false)==1);
 assert(paste_focused_field(3,true,true,0,false,false,false)==-1);
 assert(paste_focused_field(1,true,true,0,true,false,false)==0);
 assert(paste_focused_field(1,true,true,0,false,false,false)==-1);
 assert(paste_focused_field(1,true,true,2,false,false,false)==1);
 assert(paste_focused_field(9,true,true,0,true,true,true)==-1);
 assert(paste_focused_field(70,true,true,0,true,true,true)==-1);
}
