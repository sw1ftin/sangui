#define _GNU_SOURCE
#include "paste_transport.h"
#include <errno.h>
#include <fcntl.h>
#include <glib.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

struct paste_offer {
 struct wl_data_offer *proxy;
 bool utf8,plain,utf8_string;
};
struct paste_transport {
 struct wl_data_device_manager *manager;
 struct wl_data_device *device;
 struct paste_offer *selection,*pending[8];
 int fd;
 bool ready;
 size_t size;
 uint64_t deadline;
 unsigned char data[PASTE_LIMIT+1];
};
static void wipe(void *ptr,size_t n){volatile unsigned char *p=ptr;while(n--)*p++=0;}
bool paste_text_valid(const unsigned char *s,size_t n){
 if(!s||!n||n>PASTE_LIMIT||memchr(s,0,n)||!g_utf8_validate((const char*)s,(gssize)n,NULL))return false;
 const char *p=(const char*)s,*end=p+n;
 while(p<end){gunichar c=g_utf8_get_char(p);
   if(g_unichar_iscntrl(c)||c==0x2028||c==0x2029||g_unichar_type(c)==G_UNICODE_FORMAT)return false;
   p=g_utf8_next_char(p);
 }
 return true;
}
int paste_focused_field(int mode,bool focused,bool menu,int context,bool entry_focus,bool setting_edit,bool editor_active){
 if(!focused||!menu)return -1;
 if(mode==71||mode==7||mode==230)return editor_active?0:-1;
 if(mode==3)return setting_edit?1:-1;
 if(mode==72||mode==150)return 0;
 if(mode==1||mode==2)return context==2?1:context==0&&entry_focus?0:-1;
 return -1;
}
void paste_transport_cancel(struct paste_transport *p){
 if(!p)return;
 if(p->fd>=0)close(p->fd);
 p->fd=-1;p->ready=false;p->size=0;p->deadline=0;wipe(p->data,sizeof p->data);
}
static void offer_free(struct paste_offer *o){if(o){wl_data_offer_destroy(o->proxy);free(o);}}
void paste_transport_focus_lost(struct paste_transport *p){if(p){paste_transport_cancel(p);offer_free(p->selection);p->selection=NULL;}}
static void offer_mime(void *data,struct wl_data_offer *proxy,const char *mime){
 (void)proxy;struct paste_offer *o=data;
 if(!strcmp(mime,"text/plain;charset=utf-8"))o->utf8=true;
 else if(!strcmp(mime,"UTF8_STRING"))o->utf8_string=true;
 else if(!strcmp(mime,"text/plain"))o->plain=true;
}
static void offer_actions(void *d,struct wl_data_offer *o,uint32_t a){(void)d;(void)o;(void)a;}
static const struct wl_data_offer_listener offer_listener={.offer=offer_mime,.source_actions=offer_actions,.action=offer_actions};
static void new_offer(void *data,struct wl_data_device *device,struct wl_data_offer *offer){
 (void)device;struct paste_transport *p=data;
 for(size_t i=0;i<8;i++)if(!p->pending[i]){
   struct paste_offer *o=calloc(1,sizeof *o);if(!o)break;
   o->proxy=offer;p->pending[i]=o;wl_data_offer_add_listener(offer,&offer_listener,o);return;
 }
 wl_data_offer_destroy(offer);
}
static struct paste_offer *take_offer(struct paste_transport *p,struct wl_data_offer *offer){
 if(!offer)return NULL;
 for(size_t i=0;i<8;i++)if(p->pending[i]&&p->pending[i]->proxy==offer){
   struct paste_offer *o=p->pending[i];p->pending[i]=NULL;return o;
 }
 return NULL;
}
static void drag_enter(void *data,struct wl_data_device *d,uint32_t serial,struct wl_surface *s,wl_fixed_t x,wl_fixed_t y,struct wl_data_offer *o){
 (void)d;(void)serial;(void)s;(void)x;(void)y;offer_free(take_offer(data,o));
}
static void drag_leave(void *d,struct wl_data_device *o){(void)d;(void)o;}
static void drag_motion(void *d,struct wl_data_device *o,uint32_t t,wl_fixed_t x,wl_fixed_t y){(void)d;(void)o;(void)t;(void)x;(void)y;}
static void selected(void *data,struct wl_data_device *device,struct wl_data_offer *offer){
 (void)device;struct paste_transport *p=data;
 paste_transport_cancel(p);offer_free(p->selection);p->selection=take_offer(p,offer);
}
static const struct wl_data_device_listener device_listener={
 .data_offer=new_offer,.enter=drag_enter,.leave=drag_leave,.motion=drag_motion,.drop=drag_leave,.selection=selected
};
struct paste_transport *paste_transport_open(struct wl_registry *r,struct wl_seat *seat,uint32_t name,uint32_t version){
 if(!r||!seat||!name||!version)return NULL;
 struct paste_transport *p=calloc(1,sizeof *p);if(!p)return NULL;p->fd=-1;
 p->manager=wl_registry_bind(r,name,&wl_data_device_manager_interface,version>3?3:version);
 if(p->manager)p->device=wl_data_device_manager_get_data_device(p->manager,seat);
 if(!p->device){paste_transport_close(p);return NULL;}
 wl_data_device_add_listener(p->device,&device_listener,p);return p;
}
void paste_transport_close(struct paste_transport *p){
 if(!p)return;
 paste_transport_cancel(p);offer_free(p->selection);
 for(size_t i=0;i<8;i++)offer_free(p->pending[i]);
 if(p->device){if(wl_proxy_get_version((struct wl_proxy*)p->device)>=2)wl_data_device_release(p->device);else wl_data_device_destroy(p->device);}
 if(p->manager)wl_data_device_manager_destroy(p->manager);
 free(p);
}
bool paste_transport_request(struct paste_transport *p,uint64_t now){
 if(!p)return false;paste_transport_cancel(p);
 struct paste_offer *o=p->selection;if(!o)return false;
 const char *mime=o->utf8?"text/plain;charset=utf-8":o->utf8_string?"UTF8_STRING":o->plain?"text/plain":NULL;
 if(!mime)return false;
 int fd[2];if(pipe2(fd,O_CLOEXEC))return false;
 if(fcntl(fd[0],F_SETFL,O_NONBLOCK)<0){close(fd[0]);close(fd[1]);return false;}
 p->fd=fd[0];p->deadline=now+PASTE_TIMEOUT_MS;
 wl_data_offer_receive(o->proxy,mime,fd[1]);close(fd[1]);return true;
}
bool paste_transport_tick(struct paste_transport *p,uint64_t now,bool focused){
 if(!p)return false;
 if(!focused){paste_transport_cancel(p);return false;}
 if(p->fd<0)return false;
 if(now>=p->deadline){paste_transport_cancel(p);return false;}
 ssize_t n=read(p->fd,p->data+p->size,sizeof p->data-p->size);
 if(n>0){p->size+=(size_t)n;if(p->size>PASTE_LIMIT)paste_transport_cancel(p);return false;}
 if(n<0){if(errno!=EAGAIN&&errno!=EINTR)paste_transport_cancel(p);return false;}
 close(p->fd);p->fd=-1;
 if(!paste_text_valid(p->data,p->size)){paste_transport_cancel(p);return false;}
 p->ready=true;return true;
}
size_t paste_transport_poll(const struct paste_transport *p,struct pollfd *fd,int *timeout,uint64_t now){
 if(!p||p->fd<0)return 0;
 *fd=(struct pollfd){.fd=p->fd,.events=POLLIN};
 uint64_t left=p->deadline>now?p->deadline-now:0;
 if(left<2147483647u&&(*timeout<0||left<(uint64_t)*timeout))*timeout=(int)left;
 return 1;
}
int paste_transport_take(struct paste_transport *p,unsigned char *out,size_t cap){
 if(!p||!p->ready)return 0;
 if(!out||cap<p->size){paste_transport_cancel(p);return 0;}
 int n=(int)p->size;memcpy(out,p->data,p->size);paste_transport_cancel(p);return n;
}
