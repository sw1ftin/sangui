#include "../native/display_bridge.c"
#include <assert.h>
#include <sys/socket.h>
#include <unistd.h>
int main(void){
 /* Simulate an established private guardian handshake without spawning a real client. */
 assert(!sangui_shm_display_fixture(0));
 DisplaySnapshot fresh=current;for(int i=0;i<fresh.count;i++)fresh.heads[i].token=(uint64_t)i+31;
 DisplayHead swap=fresh.heads[0];fresh.heads[0]=fresh.heads[1];fresh.heads[1]=swap;
 DisplayMode m=fresh.heads[1].modes[0];fresh.heads[1].modes[0]=fresh.heads[1].modes[1];fresh.heads[1].modes[1]=m;fresh.heads[1].current=1;
 int head=-1,mode=-1;assert(!display_bridge_reconcile(&current,&fresh,0,1,&head,&mode)&&head==1&&mode==0);
 fresh.heads[0].x++;assert(display_bridge_reconcile(&current,&fresh,0,1,&head,&mode));fresh.heads[0].x--;
 fresh.heads[1].modes[0].mhz++;assert(display_bridge_reconcile(&current,&fresh,0,1,&head,&mode));
 assert(sangui_shm_display_edit_submit_checked(0,1,320,0,0,0)==-1); /* Never launch guardian for fixtures. */
 int f[2];assert(!socketpair(AF_UNIX,SOCK_SEQPACKET,0,f));
 process.fd=f[0];process.token=17;
 for(int i=0;i<current.count;i++)current.heads[i].token=(uint64_t)i+1;
 assert(!sangui_shm_display_edit_capable());
 assert(sangui_shm_display_load()==-1);
 assert(!sangui_shm_display_edit_valid(0,0,320,0,0,0));
 assert(!sangui_shm_display_edit_valid(2,0,256,0,0,0));
 assert(!sangui_shm_display_edit_valid(0,1,320,0,-500,0));
 assert(sangui_shm_display_edit_valid(0,1,320,0,0,0));
 assert(!sangui_shm_display_edit_submit(0,1,320,0,0,0));
 DisplayProcessRequest request;assert(recv(f[1],&request,sizeof request,0)==sizeof request);
 assert(request.token==17&&request.head_token==1&&request.edit.mhz==60000);
 assert(sangui_shm_display_edit_submit(0,2,320,0,0,0)==-1);
 assert(!sangui_shm_display_edit_valid(0,2,320,0,0,0));
 sangui_shm_display_edit_close();close(f[1]);

 assert(!sangui_shm_display_fixture(0)&&sangui_shm_display_edit_capable());
 assert(sangui_shm_display_edit_open()==-1); /* Synthetic preview can never spawn a real guardian. */
 assert(!sangui_shm_display_edit_valid(0,1,320,0,0,0));
 assert(sangui_shm_display_edit_submit(0,1,320,0,0,0)==-1);
 assert(sangui_shm_display_fixture(2)==-1&&!sangui_shm_display_edit_capable());
 return 0;
}
