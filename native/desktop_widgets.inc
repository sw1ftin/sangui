/* Included by host.c beside layer-shell transport; all placement policy stays in Blood. */
uint64_t sangui_shm_desktop_revision(void){return cfg_desktop_revision();}
int32_t sangui_shm_desktop_flags(void){
 int32_t flags=0;for(int i=0;i<6;i++)if(cfg_desktop_flag(i))flags|=1<<i;
 return flags|(cfg_desktop_edit()?64:0)|(cfg_desktop_explicit_output()?128:0);
}
int32_t sangui_shm_desktop_preferred(uint8_t*out,uint64_t cap){
 char*p=cfg_desktop_output();size_t n=strlen(p);if(n>=cap)n=0;
 if(n)memcpy(out,p,n);g_free(p);return (int32_t)n;
}
int32_t sangui_shm_desktop_geometry(uint64_t probe,int32_t i,int32_t*out,uint64_t cap){
 struct host*s=host(probe);if(s!=panel_probe_host||i<0||i>=OUTPUT_COUNT||!s->outputs[i].wl||cap<2)return 0;
 struct output*o=&s->outputs[i];int w=o->logical_w>0?o->logical_w:((o->transform&1)?o->mode_h:o->mode_w)/MAX(1,o->scale);
 int h=logical_height(o);if(w<=0||h<=0||w>16384||h>16384)return 0;out[0]=w;out[1]=h;return 1;
}
static char*desktop_output_text(const uint8_t*name,uint64_t n){if(!name||!n||n>=128||memchr(name,0,n))return NULL;return g_strndup((const char*)name,n);}
int32_t sangui_shm_desktop_load_position(const uint8_t*name,uint64_t n,int32_t kind,int32_t*out,uint64_t cap){
 if(cap<2)return 0;char*output=desktop_output_text(name,n);int x=0,y=0;
 int ok=output&&cfg_desktop_position(output,kind,&x,&y)==0;g_free(output);if(ok){out[0]=x;out[1]=y;}return ok;
}
int32_t sangui_shm_desktop_save_position(const uint8_t*name,uint64_t n,int32_t kind,int32_t x,int32_t y){
 char*output=desktop_output_text(name,n);int ok=output&&cfg_desktop_set_position(output,kind,x,y)==0;g_free(output);return ok;
}
static uint64_t desktop_surface_open(uint32_t output,int32_t x,int32_t y,int32_t w,int32_t h){
 if(!output||x<0||x>16384||y<0||y>16384||w<=0||w>300||h<=0||h>176)return 0;
 int slot=0;while(slot<DESKTOP_SURFACES&&desktop_surfaces[slot])slot++;if(slot==DESKTOP_SURFACES)return 0;
 uint64_t result=open_layer_for(h,DESKTOP_SURFACE_MODE,NULL,x,w,output,NULL,false,y);
 if(result)desktop_surfaces[slot]=host(result);return result;
}
uint64_t sangui_shm_desktop_open(uint64_t probe,int32_t i,int32_t x,int32_t y,int32_t w,int32_t h){
 struct host*s=host(probe);if(s!=panel_probe_host||i<0||i>=OUTPUT_COUNT||!s->outputs[i].wl)return 0;
 return desktop_surface_open(s->outputs[i].name,x,y,w,h);
}
/* Isolated socketpair fixture supplies the server's known registry global. */
uint64_t sangui_shm_desktop_open_fixture(int32_t x,int32_t y,int32_t w,int32_t h){
 return desktop_surface_open(5,x,y,w,h);
}
int32_t sangui_shm_desktop_move(uint64_t handle,int32_t x,int32_t y){
 struct host*s=host(handle);if(!s||s->mode!=DESKTOP_SURFACE_MODE||!s->layer||x<0||y<0||x>16384||y>16384)return 0;
 if(s->desktop_x==x&&s->desktop_y==y)return 1;
 zwlr_layer_surface_v1_set_margin(s->layer,y,0,0,x);wl_surface_commit(s->surface);
 if(wl_display_flush(s->display)<0&&errno!=EAGAIN){s->pending|=CLOSED;return 0;}
 s->desktop_x=x;s->desktop_y=y;return 1;
}
/* Fixture must observe the compositor processing the final margin before exit.
 * Runtime desktop moves remain asynchronous/nonblocking. */
int32_t sangui_shm_desktop_fixture_sync(uint64_t handle){
 struct host*s=host(handle);if(!s||s->mode!=DESKTOP_SURFACE_MODE||!s->display)return 0;
 return wl_display_roundtrip(s->display)>=0;
}
void sangui_shm_desktop_input(uint64_t handle,int32_t edit,int32_t controls){
 struct host*s=host(handle);if(!s||s->mode!=DESKTOP_SURFACE_MODE)return;
 bool editing=edit!=0;controls&=28;
 if(s->desktop_edit!=editing){s->pointer_pressed=false;s->editor_head=s->editor_tail=0;}
 if(s->desktop_edit!=editing||s->desktop_controls!=controls){s->desktop_edit=editing;s->desktop_controls=controls;s->input_dirty=true;}
}

int32_t sangui_shm_desktop_kind_enabled(const uint8_t*name,uint64_t n,int32_t kind){
 char*output=desktop_output_text(name,n);int ok=output&&cfg_desktop_kind_enabled(output,kind);g_free(output);return ok;
}
int32_t sangui_shm_desktop_set_kind(const uint8_t*name,uint64_t n,int32_t kind,int32_t value){
 char*output=desktop_output_text(name,n);int ok=output&&cfg_desktop_set_kind_enabled(output,kind,value)==0;g_free(output);return ok;
}
int32_t sangui_shm_desktop_set_output(const uint8_t*name,uint64_t n){
 char*output=desktop_output_text(name,n);int ok=output&&cfg_desktop_set_output(output)==0;g_free(output);return ok;
}
void sangui_shm_desktop_finish_edit(void){cfg_desktop_set_edit(0);}
static uint64_t desktop_editor_open(uint32_t output){
 if(!output||desktop_editor_surface)return 0;
 uint64_t result=open_layer_for(1,DESKTOP_EDITOR_MODE,NULL,0,0,output,NULL,false,0);
 if(result)desktop_editor_surface=host(result);return result;
}
uint64_t sangui_shm_desktop_editor_open(uint64_t probe,int32_t i){
 struct host*s=host(probe);if(s!=panel_probe_host||i<0||i>=OUTPUT_COUNT||!s->outputs[i].wl)return 0;
 return desktop_editor_open(s->outputs[i].name);
}
uint64_t sangui_shm_desktop_editor_fixture(void){return desktop_editor_open(5);}
void sangui_shm_desktop_grid_background(uint64_t handle,int32_t alpha,uint32_t rgb){
 struct host*s=host(handle);cairo_t*cr=s->cr;cairo_save(cr);cairo_set_operator(cr,CAIRO_OPERATOR_SOURCE);
 cairo_set_source_rgba(cr,((rgb>>16)&255)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.,CLAMP(alpha,0,100)/100.);
 cairo_paint(cr);cairo_restore(cr);
}

void sangui_shm_desktop_grid_lines(uint64_t handle,int32_t step,int32_t alpha,uint32_t rgb){
 struct host*s=host(handle);cairo_t*cr=s->cr;if(step<8||step>128)return;
 cairo_save(cr);cairo_set_line_width(cr,1);
 cairo_set_source_rgba(cr,((rgb>>16)&255)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.,CLAMP(alpha,0,100)/100.);
 for(int x=0;x<s->width;x+=step){cairo_move_to(cr,x+.5,0);cairo_line_to(cr,x+.5,s->height);}
 for(int y=0;y<s->height;y+=step){cairo_move_to(cr,0,y+.5);cairo_line_to(cr,s->width,y+.5);}
 cairo_stroke(cr);cairo_restore(cr);
}
