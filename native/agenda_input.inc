/* Native host transport only: reuse the existing text fields and Blood edit queue. */
int32_t sangui_shm_agenda_enabled(void){return cfg_agenda_enabled();}
void sangui_shm_agenda_edit_active(uint64_t h,int32_t active){
 struct host*s=host(h);if(!s||s->mode!=74)return;
 if(s->agenda_remote_phase){s->agenda_remote_phase=0;s->agenda_remote_presented=s->agenda_remote_pressed=0;s->editor_head=s->editor_tail=0;s->pending&=~CLICK;}
 paste_cancel(s);s->editor_entry_active=active!=0;s->agenda_repeat_open=false;s->agenda_tab_allowed=false;s->edit_field=0;s->input_shift=0;s->input_w=0;s->input_n=0;
 memset(s->query,0,sizeof s->query);memset(s->edit_value,0,sizeof s->edit_value);
 s->cursor[0]=s->anchor[0]=s->cursor[1]=s->anchor[1]=0;s->edit_head=s->edit_tail=0;
 caret_reset(s);
}
void sangui_shm_agenda_remote_phase(uint64_t h,int32_t phase){
 struct host*s=host(h);if(!s||s->mode!=74||phase<1||phase>4)return;
 if(++s->agenda_remote_generation==0)s->agenda_remote_generation=1;s->agenda_remote_phase=phase;s->agenda_remote_presented=s->agenda_remote_pressed=0;s->editor_head=s->editor_tail=0;s->pending&=~CLICK;
}
int32_t sangui_shm_agenda_remote_presented(uint64_t h,int32_t phase){
 struct host*s=host(h);if(!s||s->mode!=74||phase!=s->agenda_remote_phase||(phase!=2&&phase!=3)||!s->agenda_remote_generation||s->width<300||s->height<220)return 0;s->agenda_remote_width=s->width;s->agenda_remote_height=s->height;s->agenda_remote_scale=s->scale;s->agenda_remote_presented=s->agenda_remote_generation;return 1;
}
int32_t sangui_shm_agenda_remote_ready(uint64_t h,int32_t phase){return agenda_remote_ready(host(h),phase);}
void sangui_shm_agenda_edit_field(uint64_t h,int32_t field){
 struct host*s=host(h);if(!s||s->mode!=74||!s->editor_entry_active||field<0||field>1)return;
 if(s->edit_field!=field){paste_cancel(s);s->edit_field=field;s->input_shift=0;caret_reset(s);}
}
void sangui_shm_agenda_edit_tab(uint64_t h,int32_t allowed){
 struct host*s=host(h);if(s&&s->mode==74)s->agenda_tab_allowed=s->editor_entry_active&&allowed!=0;
}
int32_t sangui_shm_agenda_edit_current(uint64_t h){struct host*s=host(h);return s&&s->mode==74&&s->editor_entry_active?s->edit_field:0;}
void sangui_shm_agenda_edit_choice(uint64_t h,int32_t active){
 struct host*s=host(h);if(!s||s->mode!=74||!s->editor_entry_active)return;
 paste_cancel(s);s->agenda_repeat_open=active!=0;s->input_w=0;s->input_n=0;caret_reset(s);
}
void sangui_shm_agenda_edit_entry(uint64_t h,int32_t field,int32_t x,int32_t y,int32_t w,int32_t height,int32_t hint){
 struct host*s=host(h);if(!s||s->mode!=74||!s->cr||!s->editor_entry_active||field<0||field>1||w<20||height<20)return;
 bool active=s->edit_field==field;ui_fill(s->cr,x,y,w,height,6,cfg_color(C_CARD));
 if(active)ui_outline(s->cr,x+.5,y+.5,w-1,height-1,6,1,cfg_color(C_ACCENT));
 draw_input(s,field,0,x+8,y,w-16,height,13,false,hint==2?"YYYY-MM-DD":hint==3?"Date or local date/time range":field?"HH:MM or HH:MM - HH:MM":"Title",active);
}

void sangui_shm_agenda_scroll_frames(uint64_t h,int32_t active){struct host*s=host(h);if(s&&s->mode==74)s->agenda_scroll_frames=active!=0;}
