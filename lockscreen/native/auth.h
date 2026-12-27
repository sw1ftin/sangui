#ifndef PULSE_LOCK_AUTH_H
#define PULSE_LOCK_AUTH_H
#include <stddef.h>
#include <stdbool.h>
#include <sys/types.h>
#define LOCK_SECRET_CAP 512
struct lock_secret {size_t len; char bytes[LOCK_SECRET_CAP];};
void lock_secret_clear(struct lock_secret*);
bool lock_secret_append(struct lock_secret*,const char*,size_t);
void lock_secret_backspace(struct lock_secret*);
int lock_secret_count(const struct lock_secret*);
struct lock_auth {int tx,rx;pid_t pid;bool pending;};
int lock_auth_start(struct lock_auth*); // requires existing administrative PAM service
int lock_auth_send(struct lock_auth*,struct lock_secret*); // always clears original
int lock_auth_result(struct lock_auth*); // -1 backend failed, 0 no result, 1 rejected, 2 accepted
void lock_auth_close(struct lock_auth*);
#endif
