#ifndef SANGUI_POLKIT_SESSION_GUARD_H
#define SANGUI_POLKIT_SESSION_GUARD_H
#include <sys/types.h>
typedef enum {SANGUI_POLKIT_SESSION_UNAVAILABLE=0,SANGUI_POLKIT_SESSION_ELIGIBLE=1} SanguiPolkitSessionStatus;
/* Read-only check; does not register with Polkit or start authentication. */
SanguiPolkitSessionStatus sangui_polkit_session_check(void);
#ifdef SANGUI_POLKIT_TEST
SanguiPolkitSessionStatus sangui_polkit_fixture_session(uid_t real,uid_t effective,uid_t session_uid,int active,int remote,const char *type,const char *class_name,const char *seat);
#endif
#endif
