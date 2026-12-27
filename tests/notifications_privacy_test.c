#include "notifications_bus.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    assert(notice_privacy_allowed(true,true,true,true,false,false,false));
    assert(!notice_privacy_allowed(false,true,true,true,false,false,false));
    assert(!notice_privacy_allowed(true,false,true,true,false,false,false));
    assert(!notice_privacy_allowed(true,true,false,true,false,false,false));
    assert(!notice_privacy_allowed(true,true,true,false,false,false,false));
    assert(!notice_privacy_allowed(true,true,true,true,true,false,false));
    assert(!notice_privacy_allowed(true,true,true,true,false,true,false));
    assert(!notice_privacy_allowed(true,true,true,true,false,false,true));
    assert(!sangui_shm_notice_privacy_unlocked()); // no connection created
    puts("notification lock/unknown state: fail closed");
}
