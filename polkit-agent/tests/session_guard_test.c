#include "../native/session_guard.h"
#include <assert.h>
#include <stdio.h>
#define CHECK(real,effective,session,active,remote,type,cls,seat) sangui_polkit_fixture_session(real,effective,session,active,remote,type,cls,seat)
int main(void){
 assert(CHECK(1000,1000,1000,1,0,"wayland","user","seat0")==SANGUI_POLKIT_SESSION_ELIGIBLE);
 assert(CHECK(0,0,0,1,0,"wayland","user","seat0")==SANGUI_POLKIT_SESSION_UNAVAILABLE);
 assert(!CHECK(1000,0,1000,1,0,"wayland","user","seat0"));assert(!CHECK(1000,1000,1001,1,0,"wayland","user","seat0"));
 assert(!CHECK(1000,1000,1000,0,0,"wayland","user","seat0"));assert(!CHECK(1000,1000,1000,-1,0,"wayland","user","seat0"));
 assert(!CHECK(1000,1000,1000,1,1,"wayland","user","seat0"));assert(!CHECK(1000,1000,1000,1,-1,"wayland","user","seat0"));
 assert(!CHECK(1000,1000,1000,1,0,"tty","user","seat0"));assert(!CHECK(1000,1000,1000,1,0,"x11","user","seat0"));assert(!CHECK(1000,1000,1000,1,0,NULL,"user","seat0"));
 assert(!CHECK(1000,1000,1000,1,0,"wayland","greeter","seat0"));assert(!CHECK(1000,1000,1000,1,0,"wayland",NULL,"seat0"));assert(!CHECK(1000,1000,1000,1,0,"wayland","user",NULL));assert(!CHECK(1000,1000,1000,1,0,"wayland","user",""));
 puts("PASS: fail-closed local graphical-session eligibility; no real session queried");
}
