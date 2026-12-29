#include "../native/host.c"
#include "../native/display_bridge.c"
#include <assert.h>
#include <sys/socket.h>
static void event(int fd,int status,uint64_t deadline){DisplayGuardEvent e={.token=71,.deadline_ms=(int64_t)deadline,.version=DISPLAY_GUARD_WIRE_VERSION,.status=status};assert(send(fd,&e,sizeof e,MSG_NOSIGNAL)==sizeof e);}
static void command(int fd,int action){DisplayGuardCommand c;assert(recv(fd,&c,sizeof c,MSG_DONTWAIT)==sizeof c&&c.token==71&&c.version==DISPLAY_GUARD_WIRE_VERSION&&c.action==action);}
static void no_command(int fd){DisplayGuardCommand c;assert(recv(fd,&c,sizeof c,MSG_DONTWAIT)<0&&(errno==EAGAIN||errno==EWOULDBLOCK));}
static uint64_t fixture(struct host **s,int *peer){
    uint64_t h=sangui_shm_preview(900,680);assert(h);*s=host(h);sangui_shm_mode(h,3);
    settings_navigate(*s,SG_PHYSICAL_DISPLAYS,0);assert(!(*s)->embedded_display[18]);
    int f[2];assert(!socketpair(AF_UNIX,SOCK_SEQPACKET,0,f));process=(DisplayProcess){.fd=f[0],.token=71,.submitted=true};*peer=f[1];
    (*s)->embedded_guard_owner=true;(*s)->embedded_guard_start=sangui_shm_display_edit_now();(*s)->embedded_display[19]=ED_TESTING;return h;
}
int main(void){
    char*root=g_dir_make_tmp("sangui-display-host-XXXXXX",NULL);assert(root);g_setenv("XDG_CONFIG_HOME",root,1);cfg_load();
    struct host*s;int peer;uint64_t h=fixture(&s,&peer);uint64_t now=sangui_shm_display_edit_now();
    assert(settings_restart_blocked(s));event(peer,DISPLAY_GUARD_READY,now+15000);embedded_display_guard_tick(s);assert(s->embedded_display[19]==ED_CONFIRM&&s->embedded_display[20]>=14&&!s->embedded_display[21]);
    assert(!embedded_display_action(s,11));no_command(peer); /* cannot Keep before a presented frame */
    s->display=(struct wl_display*)(uintptr_t)1;embedded_display_mark_painted(s);s->embedded_display[21]=1;
    assert(!embedded_display_target(s,settings_origin(s)+500,270));assert(embedded_display_action(s,11));no_command(peer);
    embedded_display_mark_painted(s);assert(embedded_display_target(s,settings_origin(s)+500,270)==11);
    assert(embedded_display_action(s,11));command(peer,DISPLAY_GUARD_KEEP);s->display=NULL;assert(s->embedded_display[19]==ED_KEEPING);
    event(peer,DISPLAY_GUARD_KEEP,0);embedded_display_guard_tick(s);assert(!s->embedded_guard_owner&&s->embedded_display[19]==ED_KEPT&&!settings_restart_blocked(s));close(peer);sangui_shm_close(h);
    h=fixture(&s,&peer);assert(embedded_display_action(s,10)&&s->embedded_display[19]==ED_REVERTING);no_command(peer);
    event(peer,DISPLAY_GUARD_READY,sangui_shm_display_edit_now()+15000);embedded_display_guard_tick(s);command(peer,DISPLAY_GUARD_REVERT);
    event(peer,DISPLAY_GUARD_RESTORED,0);embedded_display_guard_tick(s);assert(!s->embedded_guard_owner&&s->embedded_display[19]==ED_RESTORED);close(peer);sangui_shm_close(h);
    h=fixture(&s,&peer);event(peer,DISPLAY_GUARD_READY,sangui_shm_display_edit_now()-1);embedded_display_guard_tick(s);command(peer,DISPLAY_GUARD_REVERT);assert(s->embedded_display[19]==ED_REVERTING);
    event(peer,DISPLAY_GUARD_RESTORED,0);embedded_display_guard_tick(s);close(peer);sangui_shm_close(h);
    h=fixture(&s,&peer);event(peer,DISPLAY_GUARD_READY,sangui_shm_display_edit_now()+15000);embedded_display_guard_tick(s);
    settings_navigate(s,SG_PROFILE,0);assert(!s->embedded_guard_owner);DisplayGuardCommand c;assert(recv(peer,&c,sizeof c,MSG_DONTWAIT)==0);close(peer);sangui_shm_close(h);
    h=fixture(&s,&peer);event(peer,DISPLAY_GUARD_READY,sangui_shm_display_edit_now()+15000);embedded_display_guard_tick(s);sangui_shm_close(h);
    assert(recv(peer,&c,sizeof c,MSG_DONTWAIT)==0);close(peer);cfg_close();g_free(root);
    puts("PASS: embedded display confirmation requires presented frame, exact Keep/Revert, expiry and page/window close trigger independent rollback (mock transport only)");return 0;
}
