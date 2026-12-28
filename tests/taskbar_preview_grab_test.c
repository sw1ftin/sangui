#include "../native/host.c"
#include <assert.h>

static int activations;
int __wrap_taskbar_activate(const char*key){assert(key&&*key);activations++;return 0;}
static void hits(uint64_t h){
 struct host*s=host(h);s->task_hit_count=0;
 for(int i=0;i<taskbar_count();i++)sangui_shm_panel_task_hit(h,i,100+i*(40+cfg_gap()),40);
}
static void press(struct host*s,int x){s->inside=true;s->px=x;s->py=20;pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_PRESSED);}
static void move(struct host*s,int x){pointer_motion(s,NULL,0,wl_fixed_from_int(x),wl_fixed_from_int(20));}
static void release_task(uint64_t h){struct host*s=host(h);pointer_button(s,NULL,0,0,0x110,WL_POINTER_BUTTON_STATE_RELEASED);if(s->pending&CLICK){s->pending&=~CLICK;sangui_shm_panel_click(h);}}

static int transport_fixture(void){
 cfg_load();uint64_t panel=sangui_shm_open(40);assert(panel);struct host*s=host(panel);
 assert(wl_display_roundtrip(s->display)>=0&&s->configured);ipc_preview_drag();taskbar_clear();assert(taskbar_count()==3);
 assert(sangui_shm_begin(panel)==1);sangui_shm_fill(panel,cfg_color(C_BG));hits(panel);assert(sangui_shm_present(panel)==0&&wl_display_roundtrip(s->display)>=0);
 uint64_t first=taskbar_token(0);int dest=120+2*(40+cfg_gap());
 while(!sangui_shm_group_probe(panel)){assert(!(sangui_shm_poll(panel,1000)&CLOSED));}
 assert(sangui_shm_group_probe(panel)==first&&sangui_shm_group_begin(panel,first)==1);
 assert(getenv("FIXTURE_POPUP_SOCKET"));setenv("WAYLAND_SOCKET",getenv("FIXTURE_POPUP_SOCKET"),1);
 uint64_t popup=sangui_shm_menu_at(panel,132,82,474,332);assert(popup);struct host*p=host(popup);
 assert(wl_display_roundtrip(p->display)>=0&&p->configured&&sangui_shm_begin(popup)==1);sangui_shm_fill(popup,cfg_color(C_BG));assert(!sangui_shm_present(popup));assert(wl_display_roundtrip(p->display)>=0);
 assert(!p->focus_manager&&!p->focus_grab);uint64_t t=millis();
 while(!sangui_shm_group_inside(popup)){assert(millis()-t<3000);assert(!(sangui_shm_poll(popup,100)&CLOSED));sangui_shm_poll(panel,0);}
 printf("preview hovered\n");fflush(stdout);
 while(!s->pointer_pressed){assert(millis()-t<3000);assert(!(sangui_shm_poll(panel,100)&CLOSED));sangui_shm_poll(popup,0);}
 assert(!strcmp(s->pressed_task,taskbar_key(0))&&sangui_shm_group_panel_busy(panel)&&sangui_shm_group_probe(panel)==0);
 sangui_shm_group_stop();sangui_shm_close(popup);printf("preview dismissed on press %d\n",dest);fflush(stdout);
 while(!s->task_dragged){assert(millis()-t<3000);assert(!(sangui_shm_poll(panel,100)&CLOSED));}
 int32_t info[8];uint64_t ids[3];assert(sangui_shm_task_drag_info(panel,100,40,40+cfg_gap(),3,info,8,ids,3)==3&&info[3]==0);
 while(s->pointer_pressed){assert(millis()-t<3000);int event=sangui_shm_poll(panel,100);assert(!(event&CLOSED));if(event&CLICK)sangui_shm_panel_click(panel);}
 assert(s->px==dest&&taskbar_token(2)==first&&!activations&&!sangui_shm_group_panel_busy(panel));
 sangui_shm_close(panel);cfg_close();puts("PASS: real panel + preview connections, pointer press during mapped preview, drag and drop without activation");return 0;
}
int main(int argc,char**argv){
 if(argc==2&&!strcmp(argv[1],"transport"))return transport_fixture();
 cfg_load();
 uint64_t panel=sangui_shm_preview(1280,40);assert(panel);
 uint64_t popup=sangui_shm_menu_at(panel,132,82,474,332);assert(popup);
 struct host*p=host(popup);
 assert(wl_display_roundtrip(p->display)>=0&&p->configured);
 assert(sangui_shm_begin(popup)==1);
 sangui_shm_fill(popup,cfg_color(C_BG));
 assert(sangui_shm_present(popup)==0&&wl_display_roundtrip(p->display)>=0);
 assert(!p->focus_manager&&!p->focus_grab && "hover preview must not grab the pointer away from its taskbar");
 struct host*s=host(panel);ipc_preview_drag();taskbar_clear();assert(taskbar_count()==3);hits(panel);
 uint64_t first=taskbar_token(0),last=taskbar_token(2);int dest=120+2*(40+cfg_gap());
 s->inside=true;move(s,120);assert(sangui_shm_group_probe(panel)==first);
 assert(sangui_shm_group_begin(panel,first)==1&&sangui_shm_group_valid(panel));
 press(s,120);assert(sangui_shm_group_panel_busy(panel)&&sangui_shm_group_probe(panel)==0);
 assert(s->pending&REDRAW);assert(!s->task_dragged);
 move(s,dest);assert(s->task_dragged&&sangui_shm_group_panel_busy(panel));
 int32_t info[8];uint64_t ids[3];assert(sangui_shm_task_drag_info(panel,100,40,40+cfg_gap(),3,info,8,ids,3)==3&&info[3]==0);
 release_task(panel);assert(!sangui_shm_group_panel_busy(panel)&&taskbar_token(2)==first&&!activations);
 hits(panel);press(s,120);move(s,dest);pointer_leave(s,NULL,0,NULL);release_task(panel);
 assert(!sangui_shm_group_panel_busy(panel)&&taskbar_token(2)==first&&taskbar_token(1)==last&&!activations);
 // Normal click stays a click, and dragging without a preview uses the same path.
 press(s,120);release_task(panel);assert(activations==1&&taskbar_token(2)==first);
 press(s,dest);move(s,120);release_task(panel);assert(taskbar_token(0)==first&&activations==1);
 sangui_shm_group_stop();sangui_shm_close(popup);sangui_shm_close(panel);cfg_close();
 puts("PASS: native group preview maps without intercepting taskbar presses");
}
