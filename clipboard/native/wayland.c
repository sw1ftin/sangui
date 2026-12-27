#define _GNU_SOURCE
#include "wayland.h"
#include "ext-data-control-v1-client-protocol.h"
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#define OWN_MIME "application/x-sangui-no-history"
#define TIMEOUT 2500
struct offer {struct ext_data_control_offer_v1 *proxy; char *mimes[64];size_t count;bool invalid;};
struct transfer {int fd; unsigned char *data;size_t len,pos;enum clip_kind kind;uint64_t until;};
struct clip_wayland {
 struct ext_data_control_manager_v1 *manager;
 struct ext_data_control_device_v1 *device;
 struct ext_data_control_source_v1 *source;
 struct clip_history *history;struct offer *pending;
 struct transfer rx,tx,owned;
 bool available;uint64_t now;
};
static void reset(struct transfer *t){if(t->fd>=0)close(t->fd);if(t->data){clip_wipe(t->data,t->len);free(t->data);}*t=(struct transfer){.fd=-1};}
static uint64_t monotonic(void){struct timespec t;if(clock_gettime(CLOCK_MONOTONIC,&t))return 0;return (uint64_t)t.tv_sec*1000+(uint64_t)t.tv_nsec/1000000;}
static bool nonblock(int fd){int fl=fcntl(fd,F_GETFL);return fl>=0&&fcntl(fd,F_SETFL,fl|O_NONBLOCK)==0;}
static void drop_offer(struct offer *o){if(!o)return;ext_data_control_offer_v1_destroy(o->proxy);for(size_t i=0;i<o->count;i++)free(o->mimes[i]);free(o);}
static void mime(void *data,struct ext_data_control_offer_v1 *p,const char *s){
 (void)p;struct offer *o=data;
 if(o->count==64||strlen(s)>128){o->invalid=true;return;}
 char *copy=strdup(s);if(!copy){o->invalid=true;return;}o->mimes[o->count++]=copy;
}
static const struct ext_data_control_offer_v1_listener offer_listener={.offer=mime};
static void offered(void *data,struct ext_data_control_device_v1 *dev,struct ext_data_control_offer_v1 *p){
 (void)dev;struct clip_wayland *w=data;drop_offer(w->pending);w->pending=calloc(1,sizeof *w->pending);
 if(!w->pending){ext_data_control_offer_v1_destroy(p);return;}
 w->pending->proxy=p;ext_data_control_offer_v1_add_listener(p,&offer_listener,w->pending);
}
static struct offer *take(struct clip_wayland *w,struct ext_data_control_offer_v1 *p){
 if(!p||!w->pending||w->pending->proxy!=p)return NULL;
 struct offer *o=w->pending;w->pending=NULL;return o;
}
static void selected(void *data,struct ext_data_control_device_v1 *dev,struct ext_data_control_offer_v1 *p){
 (void)dev;struct clip_wayland *w=data;reset(&w->rx);
 struct offer *o=take(w,p);if(!o)return;
 const char *m=o->invalid?NULL:clip_mime((const char *const*)o->mimes,o->count);
 if(w->history->enabled&&m){
   int fd[2];if(pipe2(fd,O_CLOEXEC)==0){
     if(nonblock(fd[0])){
       unsigned char *buf=malloc(CLIP_MAX_ITEM+1);
       if(buf){w->rx=(struct transfer){.fd=fd[0],.data=buf,.len=CLIP_MAX_ITEM+1,.kind=!strcmp(m,"image/png")?CLIP_PNG:CLIP_TEXT,.until=monotonic()+TIMEOUT};ext_data_control_offer_v1_receive(p,m,fd[1]);fd[0]=-1;}
     }
     if(fd[0]>=0)close(fd[0]);close(fd[1]);
   }
 }
 drop_offer(o);
}
static void primary(void *data,struct ext_data_control_device_v1 *dev,struct ext_data_control_offer_v1 *p){(void)dev;drop_offer(take(data,p));}
static void discard_source(struct clip_wayland *w){
 if(w->source){ext_data_control_source_v1_destroy(w->source);w->source=NULL;}reset(&w->tx);reset(&w->owned);
}
static void finished(void *data,struct ext_data_control_device_v1 *dev){
 struct clip_wayland *w=data;w->available=false;discard_source(w);reset(&w->rx);drop_offer(w->pending);w->pending=NULL;ext_data_control_device_v1_destroy(dev);w->device=NULL;clip_clear(w->history);
}
static const struct ext_data_control_device_v1_listener device_listener={.data_offer=offered,.selection=selected,.primary_selection=primary,.finished=finished};
static void send_data(void *data,struct ext_data_control_source_v1 *src,const char *m,int fd){
 struct clip_wayland *w=data;
 bool ok=w->owned.kind==CLIP_PNG?!strcmp(m,"image/png"):(!strcmp(m,"text/plain")||!strcmp(m,"text/plain;charset=utf-8")||!strcmp(m,"UTF8_STRING"));
 if(src!=w->source||!w->history->enabled||!ok||w->tx.fd>=0||!nonblock(fd)){close(fd);return;}
 unsigned char *b=malloc(w->owned.len);if(!b){close(fd);return;}memcpy(b,w->owned.data,w->owned.len);
 w->tx=(struct transfer){.fd=fd,.data=b,.len=w->owned.len,.until=monotonic()+TIMEOUT};
}
static void cancelled(void *data,struct ext_data_control_source_v1 *src){struct clip_wayland *w=data;if(w->source==src)discard_source(w);}
static const struct ext_data_control_source_v1_listener source_listener={.send=send_data,.cancelled=cancelled};
struct clip_wayland *clip_wayland_open(struct wl_registry *r,struct wl_seat *seat,uint32_t ext_global,struct clip_history *h){
 if(!r||!seat||!ext_global||!h||!h->enabled)return NULL;
 struct clip_wayland *w=calloc(1,sizeof *w);if(!w)return NULL;
 w->history=h;w->rx.fd=w->tx.fd=w->owned.fd=-1;
 w->manager=wl_registry_bind(r,ext_global,&ext_data_control_manager_v1_interface,1);
 if(w->manager)w->device=ext_data_control_manager_v1_get_data_device(w->manager,seat);
 if(!w->device){clip_wayland_close(w);return NULL;}
 ext_data_control_device_v1_add_listener(w->device,&device_listener,w);w->available=true;return w;
}
bool clip_wayland_available(const struct clip_wayland *w){return w&&w->available&&w->history->enabled;}
void clip_wayland_clear(struct clip_wayland *w){if(!w)return;discard_source(w);reset(&w->rx);clip_clear(w->history);}
void clip_wayland_close(struct clip_wayland *w){
 if(!w)return;
 clip_wayland_clear(w);drop_offer(w->pending);
 if(w->device)ext_data_control_device_v1_destroy(w->device);
 if(w->manager)ext_data_control_manager_v1_destroy(w->manager);free(w);
}
bool clip_wayland_restore(struct clip_wayland *w,uint64_t id,uint64_t now){
 if(!clip_wayland_available(w))return false;
 clip_expire(w->history,now);const struct clip_item *p=clip_get(w->history,id);if(!p)return false;
 unsigned char *b=malloc(p->size);if(!b)return false;memcpy(b,p->data,p->size);
 discard_source(w);w->source=ext_data_control_manager_v1_create_data_source(w->manager);
 if(!w->source){clip_wipe(b,p->size);free(b);return false;}
 w->owned=(struct transfer){.fd=-1,.data=b,.len=p->size,.kind=p->kind,.until=now+CLIP_TTL};
 ext_data_control_source_v1_add_listener(w->source,&source_listener,w);
 if(p->kind==CLIP_PNG)ext_data_control_source_v1_offer(w->source,"image/png");
 else {ext_data_control_source_v1_offer(w->source,"text/plain;charset=utf-8");ext_data_control_source_v1_offer(w->source,"text/plain");ext_data_control_source_v1_offer(w->source,"UTF8_STRING");}
 ext_data_control_source_v1_offer(w->source,OWN_MIME);
 ext_data_control_device_v1_set_selection(w->device,w->source);return true;
}
size_t clip_wayland_fds(const struct clip_wayland *w,struct pollfd out[2]){
 if(!w)return 0;size_t n=0;if(w->rx.fd>=0)out[n++]=(struct pollfd){.fd=w->rx.fd,.events=POLLIN};if(w->tx.fd>=0)out[n++]=(struct pollfd){.fd=w->tx.fd,.events=POLLOUT};return n;
}
uint64_t clip_wayland_deadline(const struct clip_wayland *w,uint64_t now){
 if(!w)return UINT64_MAX;uint64_t d=UINT64_MAX;
 const struct transfer *ts[]={&w->rx,&w->tx,&w->owned};
 for(size_t i=0;i<3;i++)if(ts[i]->data&&ts[i]->until<d)d=ts[i]->until;
 for(size_t i=0;i<w->history->count;i++){if(w->history->items[i].pinned)continue;uint64_t t=w->history->items[i].stamp+CLIP_TTL;if(t<d)d=t;}
 return d<now?now:d;
}
/* Writing to a closed pipe must not terminate the shell. Preserve any pre-existing pending SIGPIPE. */
static ssize_t safe_write(int fd,const void *p,size_t n){
 sigset_t set,old,pending;sigemptyset(&set);sigaddset(&set,SIGPIPE);
 if(sigprocmask(SIG_BLOCK,&set,&old))return -1;
 sigpending(&pending);bool was=sigismember(&pending,SIGPIPE)==1;
 ssize_t r=write(fd,p,n);int err=errno;
 if(r<0&&err==EPIPE&&!was){struct timespec zero={0};(void)sigtimedwait(&set,NULL,&zero);}
 sigprocmask(SIG_SETMASK,&old,NULL);errno=err;return r;
}
bool clip_wayland_tick(struct clip_wayland *w,uint64_t now){
 if(!w)return false;
 size_t count=w->history->count;clip_expire(w->history,now);bool changed=count!=w->history->count;
 if(!w->history->enabled){clip_wayland_clear(w);return changed;}
 if(w->owned.data&&now>=w->owned.until)discard_source(w);
 struct transfer *r=&w->rx,*t=&w->tx;
 if(r->fd>=0){
   if(now>=r->until){reset(r);}else{
     ssize_t got=read(r->fd,r->data+r->pos,r->len-r->pos);
     if(got>0){r->pos+=(size_t)got;if(r->pos==r->len)reset(r);}
     else if(got==0){changed|=clip_add(w->history,r->kind,r->data,r->pos,now);reset(r);}
     else if(errno!=EAGAIN&&errno!=EINTR)reset(r);
   }
 }
 if(t->fd>=0){
   if(now>=t->until)reset(t);else{
     ssize_t sent=safe_write(t->fd,t->data+t->pos,t->len-t->pos);
     if(sent>0){t->pos+=(size_t)sent;if(t->pos==t->len)reset(t);}
     else if(sent==0||(errno!=EAGAIN&&errno!=EINTR))reset(t);
   }
 }return changed;
}
