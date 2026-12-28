#include "session_guard.h"
#include <systemd/sd-login.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static SanguiPolkitSessionStatus evaluate(uid_t real,uid_t effective,uid_t session_uid,int active,int remote,const char *type,const char *class_name,const char *seat){
    return real!=0&&real==effective&&real==session_uid&&active==1&&remote==0&&type&&!strcmp(type,"wayland")&&class_name&&!strcmp(class_name,"user")&&seat&&*seat?
        SANGUI_POLKIT_SESSION_ELIGIBLE:SANGUI_POLKIT_SESSION_UNAVAILABLE;
}
SanguiPolkitSessionStatus sangui_polkit_session_check(void){
    uid_t real=getuid(),effective=geteuid(),session_uid=0;
    if(!real||real!=effective)return SANGUI_POLKIT_SESSION_UNAVAILABLE;
    char *session=NULL,*type=NULL,*class_name=NULL,*seat=NULL;
    SanguiPolkitSessionStatus status=SANGUI_POLKIT_SESSION_UNAVAILABLE;
    if(sd_pid_get_session(0,&session)<0||!session||sd_session_get_uid(session,&session_uid)<0||
       sd_session_get_type(session,&type)<0||sd_session_get_class(session,&class_name)<0||sd_session_get_seat(session,&seat)<0)goto done;
    status=evaluate(real,effective,session_uid,sd_session_is_active(session),sd_session_is_remote(session),type,class_name,seat);
done:
    free(session);free(type);free(class_name);free(seat);return status;
}
#ifdef SANGUI_POLKIT_TEST
SanguiPolkitSessionStatus sangui_polkit_fixture_session(uid_t real,uid_t effective,uid_t session_uid,int active,int remote,const char *type,const char *class_name,const char *seat){return evaluate(real,effective,session_uid,active,remote,type,class_name,seat);}
#endif
