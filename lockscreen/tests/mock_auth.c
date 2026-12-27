// Fixture-only authentication backend: never part of the production package.
#include "../native/auth.h"
#include <unistd.h>
#include <string.h>
int lock_auth_start(struct lock_auth*a){int p[2];if(pipe(p))return -1;*a=(struct lock_auth){.tx=p[1],.rx=p[0],.pid=-1};return 0;}
int lock_auth_send(struct lock_auth*a,struct lock_secret*s){bool dead=s->len==4&&!memcmp(s->bytes,"dead",4);unsigned char r=s->len==4&&!memcmp(s->bytes,"test",4)?2:1;lock_secret_clear(s);if(dead&&!a->pending){close(a->tx);a->tx=-1;a->pending=true;return 0;}if(a->pending||write(a->tx,&r,1)!=1)return -1;a->pending=true;return 0;}
int lock_auth_result(struct lock_auth*a){unsigned char b;if(!a->pending)return 0;if(read(a->rx,&b,1)!=1)return -1;a->pending=false;return b;}
void lock_auth_close(struct lock_auth*a){if(a->tx>=0)close(a->tx);if(a->rx>=0)close(a->rx);}
