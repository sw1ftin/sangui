/* Exercise the real host packet boundary with the socketpair data-device
 * fixture. No compositor, physical keyboard or real clipboard. */
#define main standalone_paste_wire_test
#define destroy wire_destroy
#include "paste_wire_test.c"
#undef destroy
#undef main
#include "../native/host.c"

static void focused_fixture(int mode){
 int sock[2];assert(!socketpair(AF_UNIX,SOCK_STREAM,0,sock));pid_t pid=fork();assert(pid>=0);
 if(!pid){close(sock[0]);server(sock[1],1);}
 close(sock[1]);struct wl_display *d=wl_display_connect_to_fd(sock[0]);assert(d);
 struct wl_registry *r=wl_display_get_registry(d);struct globals g={0};wl_registry_add_listener(r,&reg_listener,&g);
 assert(wl_display_roundtrip(d)>=0);
 struct host *h=calloc(1,sizeof *h);assert(h);
 h->mode=mode;h->menu=h->focused=true;h->editor_entry_active=mode==71;h->paste_field=-1;
 assert(paste_mode(mode)&&caret_eligible(h));
 h->paste=paste_transport_open(r,g.seat,g.manager,g.version);assert(h->paste);
 assert(wl_display_roundtrip(d)>=0);
 strcpy(h->query,"/old/project");h->cursor[0]=h->anchor[0]=12;
 /* A select-all event queued earlier must execute before a single paste. */
 queue_edit(h,0,8,false,0,NULL,0);assert(focused_paste_field(h)==0);
 assert(paste_transport_request(h->paste,now()));h->paste_field=0;
 assert(wl_display_roundtrip(d)>=0);assert(complete(h->paste));
 unsigned char out[256];uint64_t handle=(uintptr_t)h,code=sangui_shm_edit_pop(handle,out,sizeof out);
 assert((code&255)==8);sangui_shm_edit_write(handle,0,(const unsigned char*)h->query,12,12,0);
 code=sangui_shm_edit_pop(handle,out,sizeof out);int len=(code>>16)&255;
 assert((code&255)==1&&len==sizeof path-1&&!memcmp(out,path,len));
 /* Blood edit_text consumes this entire packet, not UTF-8 fragments. */
 sangui_shm_edit_write(handle,0,out,len,len,len);
 assert(!strcmp(h->query,path)&&h->cursor[0]==(unsigned)len&&h->anchor[0]==(unsigned)len);
 assert(!sangui_shm_edit_pop(handle,out,sizeof out));
 if(mode==71){h->editor_entry_active=false;assert(focused_paste_field(h)==-1);}
 h->focused=false;assert(focused_paste_field(h)==-1&&!caret_eligible(h));
 h->focused=true;h->pending|=CLOSED;assert(focused_paste_field(h)==-1);
 paste_close(h);free(h);wl_seat_destroy(g.seat);wl_registry_destroy(r);wl_display_disconnect(d);
 int status;assert(waitpid(pid,&status,0)==pid&&WIFEXITED(status)&&WEXITSTATUS(status)==0);
 }
int main(void){
 focused_fixture(71);focused_fixture(150);
 puts("PASS: Agent Hub and shortcut search host focused paste, atomic selection and caret gating");
}
