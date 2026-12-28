#include "../native/night_gamma.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
struct fixture {struct night_gamma *night;struct wl_output *outputs[2];int count;};
static void global(void *data,struct wl_registry*r,uint32_t name,const char*iface,uint32_t version){
 struct fixture*f=data;
 if(!strcmp(iface,"wl_output")){assert(f->count<2);struct wl_output*o=wl_registry_bind(r,name,&wl_output_interface,1);f->outputs[f->count++]=o;night_gamma_output_add(f->night,o);}
 else if(!strcmp(iface,"zwlr_gamma_control_manager_v1"))night_gamma_bind(f->night,r,name,version);
}
static void removed(void*d,struct wl_registry*r,uint32_t name){(void)d;(void)r;(void)name;}
static const struct wl_registry_listener reg={global,removed};
static void roundtrip(struct wl_display*d){assert(wl_display_roundtrip(d)>=0);}
static void counts(struct night_gamma*n,int a,int b,int c,int d){int32_t v[4];night_gamma_counts(n,v,4);assert(v[0]==a&&v[1]==b&&v[2]==c&&v[3]==d);}
int main(void){
 struct wl_display*d=wl_display_connect(NULL);assert(d);
 struct fixture f={.night=night_gamma_new()};assert(f.night);
 struct wl_registry*r=wl_display_get_registry(d);assert(!wl_registry_add_listener(r,&reg,&f));
 roundtrip(d);assert(f.count==2&&night_gamma_status(f.night)==0);counts(f.night,2,0,0,0);
 assert(night_gamma_configure(f.night,2999)==-1);assert(night_gamma_configure(f.night,4200)==0);
 counts(f.night,2,2,0,0);roundtrip(d);roundtrip(d);counts(f.night,2,0,1,1);assert(night_gamma_status(f.night)==3);
 assert(!night_gamma_configure(f.night,3500));roundtrip(d);counts(f.night,2,0,1,1);
 assert(!night_gamma_configure(f.night,6500));roundtrip(d);counts(f.night,2,0,0,0);assert(night_gamma_status(f.night)==0);
 assert(!night_gamma_configure(f.night,4200));roundtrip(d);roundtrip(d);counts(f.night,2,0,1,1);
 night_gamma_output_remove(f.night,f.outputs[1]);counts(f.night,1,0,1,0);assert(night_gamma_status(f.night)==2);
 night_gamma_free(f.night);roundtrip(d);
 for(int i=0;i<2;i++)wl_output_destroy(f.outputs[i]);
 wl_registry_destroy(r);wl_display_disconnect(d);
 puts("PASS: optional native gamma control lifecycle and failure recovery");
}
