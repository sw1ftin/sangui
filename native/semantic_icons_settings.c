#include "semantic_icons_settings.h"
#include "ui.h"
#include <glib.h>
#include <stdio.h>
#include <string.h>
#define PACK_Y 134
#define LIST_Y 222
#define ROW_H 44
static const char *const packs[]={"rail","tile","gear"};
static const char *const pack_labels[]={"Rail","Tile","Gear"};
static int active_pack(void){for(int i=0;i<3;i++)if(!strcmp(semantic_live_pack(),packs[i]))return i;return 0;}
void semantic_settings_reset(SemanticSettingsView *v){*v=(SemanticSettingsView){.pack_focus=active_pack()};}
static bool inside(int x,int y,int rx,int ry,int w,int h){return x>=rx&&y>=ry&&x<rx+w&&y<ry+h;}
static const char *choice_name(const char *asset){
    if(!asset||!*asset)return "Inherited";
    if(g_str_has_prefix(asset,"local:"))return "Local PNG";
    if(g_str_has_prefix(asset,"rail:"))return "Rail";
    if(g_str_has_prefix(asset,"tile:"))return "Tile";
    if(g_str_has_prefix(asset,"gear:"))return "Gear";
    return "Common";
}
static void role_label(const char *role,char out[64]){g_strlcpy(out,role?role:"",64);for(char*p=out;*p;p++)if(*p=='-')*p=' ';if(*out)*out=g_ascii_toupper(*out);}
static void reveal(SemanticSettingsView *v){int visible=MAX(1,v->visible),r=v->row-2;v->scroll=CLAMP(v->scroll,0,MAX(0,semantic_icons_count()-visible));if(r>=0){if(r<v->scroll)v->scroll=r;else if(r>=v->scroll+visible)v->scroll=r-visible+1;}}
static void open_dropdown(SemanticSettingsView *v,int role){
    v->drop_open=true;v->drop_role=role;v->row=role+2;v->column=0;v->drop_selected=0;
    const char *name=semantic_icons_role(role),*asset=semantic_live_override(name);int n=semantic_icons_choice_count(name);
    for(int i=0;i<n;i++)if(!strcmp(asset,semantic_icons_choice(name,i)))v->drop_selected=i+1;
    reveal(v);
}
static int apply_choice(SemanticSettingsView *v,int choice){
    const char *role=semantic_icons_role(v->drop_role);int n=semantic_icons_choice_count(role);
    if(choice<0||choice>n)return SEMANTIC_SETTINGS_NONE;
    v->drop_open=false;int ok=choice==0?semantic_live_reset(role):semantic_live_set_role(role,semantic_icons_choice(role,choice-1));
    return ok?SEMANTIC_SETTINGS_CHANGED:SEMANTIC_SETTINGS_FAILED;
}
static int row_action(SemanticSettingsView *v,int r,int col){
    if(r<0||r>=semantic_icons_count())return SEMANTIC_SETTINGS_NONE;
    v->row=r+2;v->column=col;const char *role=semantic_icons_role(r);
    if(col==0){open_dropdown(v,r);return SEMANTIC_SETTINGS_REDRAW;}
    if(col==1){v->drop_open=false;return SEMANTIC_SETTINGS_IMPORT_BASE+r;}
    return semantic_live_reset(role)?SEMANTIC_SETTINGS_CHANGED:SEMANTIC_SETTINGS_FAILED;
}
int semantic_settings_escape(SemanticSettingsView*v){if(v->drop_open){v->drop_open=false;return SEMANTIC_SETTINGS_REDRAW;}return SEMANTIC_SETTINGS_NONE;}
int semantic_settings_scroll(SemanticSettingsView*v,int delta){if(v->drop_open)return SEMANTIC_SETTINGS_NONE;int old=v->scroll;v->scroll=CLAMP(v->scroll+delta,0,MAX(0,semantic_icons_count()-MAX(1,v->visible)));return old!=v->scroll?SEMANTIC_SETTINGS_REDRAW:SEMANTIC_SETTINGS_NONE;}
int semantic_settings_target(const SemanticSettingsView*v,int x,int y){
    if(v->drop_open){if(inside(x,y,v->drop_x,v->drop_y+5,242,v->drop_h-10))return 300+v->drop_role*4+(y-v->drop_y-5)/36;return 9;}
    if(inside(x,y,20,PACK_Y,418,48))return 1+(x-20)/140;
    if(inside(x,y,454,PACK_Y,126,48))return 4;
    if(y>=LIST_Y&&y<LIST_Y+v->visible*ROW_H&&x>=20&&x<580){int r=v->scroll+(y-LIST_Y)/ROW_H;if(r<semantic_icons_count())return 100+r*4+(x<184?0:x<408?1:x<496?2:3);}
    return 0;
}
int semantic_settings_hit(const SemanticSettingsView*v,int x,int y){int t=semantic_settings_target(v,x,y);return t&&t!=9;}
int semantic_settings_click(SemanticSettingsView*v,int x,int y){
    if(v->drop_open){if(inside(x,y,v->drop_x,v->drop_y+5,242,v->drop_h-10))return apply_choice(v,(y-v->drop_y-5)/36);v->drop_open=false;return SEMANTIC_SETTINGS_REDRAW;}
    if(y>=PACK_Y&&y<PACK_Y+48&&x>=20&&x<438){int i=(x-20)/140;if(i>=3)return 0;v->row=0;v->pack_focus=i;return semantic_live_set_pack(packs[i])?SEMANTIC_SETTINGS_CHANGED:SEMANTIC_SETTINGS_FAILED;}
    if(inside(x,y,454,PACK_Y,126,48)){v->row=1;return semantic_live_reset_all()?SEMANTIC_SETTINGS_CHANGED:SEMANTIC_SETTINGS_FAILED;}
    if(y>=LIST_Y&&y<LIST_Y+v->visible*ROW_H&&x>=20&&x<580){int r=v->scroll+(y-LIST_Y)/ROW_H;if(x<184){v->row=r+2;v->column=0;return SEMANTIC_SETTINGS_REDRAW;}return row_action(v,r,x<408?0:x<496?1:2);}
    return SEMANTIC_SETTINGS_NONE;
}
int semantic_settings_key(SemanticSettingsView*v,int key){
    if(v->drop_open){int n=semantic_icons_choice_count(semantic_icons_role(v->drop_role))+1;
        if(key==2||key==3){v->drop_selected=CLAMP(v->drop_selected+(key==2?-1:1),0,n-1);return SEMANTIC_SETTINGS_REDRAW;}
        if(key==1)return apply_choice(v,v->drop_selected);
        if(key==4||key==5){v->drop_open=false;return SEMANTIC_SETTINGS_REDRAW;}return SEMANTIC_SETTINGS_NONE;
    }
    if(key==2||key==3){v->row=CLAMP(v->row+(key==2?-1:1),0,semantic_icons_count()+1);v->column=0;reveal(v);return SEMANTIC_SETTINGS_REDRAW;}
    if(key==4||key==5){if(v->row==0)v->pack_focus=CLAMP(v->pack_focus+(key==4?-1:1),0,2);else if(v->row>=2)v->column=CLAMP(v->column+(key==4?-1:1),0,2);return SEMANTIC_SETTINGS_REDRAW;}
    if(key==9&&v->row>=2)return row_action(v,v->row-2,2);
    if(key==1){if(v->row==0)return semantic_live_set_pack(packs[CLAMP(v->pack_focus,0,2)])?SEMANTIC_SETTINGS_CHANGED:SEMANTIC_SETTINGS_FAILED;
        if(v->row==1)return semantic_live_reset_all()?SEMANTIC_SETTINGS_CHANGED:SEMANTIC_SETTINGS_FAILED;
        return row_action(v,v->row-2,v->column);}
    return SEMANTIC_SETTINGS_NONE;
}
static void button(cairo_t*cr,int x,int y,int w,int h,const char*label,bool selected,bool hot,bool dim,const uint32_t c[8]){
    ui_fill(cr,x,y,w,h,7,hot?c[7]:c[1]);if(selected)ui_outline(cr,x,y,w,h,7,1.3,c[5]);ui_center(cr,label,x,y,w,h,12,0,dim?c[4]:c[3]);
}
void semantic_settings_draw(SemanticSettingsView*v,cairo_t*cr,int height,int scale,int px,int py,const uint32_t c[8]){
    if(!cr||!c)return;
    (void)scale;v->height=height;v->visible=CLAMP((height-LIST_Y-65)/ROW_H,1,16);v->scroll=CLAMP(v->scroll,0,MAX(0,semantic_icons_count()-v->visible));
    ui_text(cr,"Icon pack",20,108,24,14,1,c[3]);
    for(int i=0;i<3;i++){int x=20+i*140;bool chosen=i==active_pack(),hot=inside(px,py,x,PACK_Y,134,48);
        ui_fill(cr,x,PACK_Y,134,48,8,hot?c[7]:c[1]);if(chosen||(v->row==0&&v->pack_focus==i))ui_outline(cr,x,PACK_Y,134,48,8,1.4,c[5]);
        semantic_live_preview(cr,"settings",semantic_icons_default_asset(packs[i],"settings"),x+10,PACK_Y+12,24,chosen?c[5]:c[3]);ui_text(cr,pack_labels[i],x+42,PACK_Y,48,14,chosen,c[3]);}
    button(cr,454,PACK_Y,126,48,"Reset all roles",v->row==1,inside(px,py,454,PACK_Y,126,48),false,c);
    ui_text(cr,"Individual icons",20,193,24,14,1,c[3]);ui_text_fit(cr,"Presets keep explicit overrides · 52 roles",180,193,400,24,11,0,c[4]);
    for(int i=0;i<v->visible&&v->scroll+i<semantic_icons_count();i++){
        int r=v->scroll+i,y=LIST_Y+i*ROW_H;const char *role=semantic_icons_role(r),*override=semantic_live_override(role),*chosen=semantic_live_resolved(role);char label[64],value[96];role_label(role,label);
        bool focus_row=v->row==r+2,hot=inside(px,py,20,y,560,40);ui_fill(cr,20,y,560,40,7,hot?c[7]:c[1]);
        semantic_live_draw(cr,role,30,y+8,24,c[5]);ui_text_fit(cr,label,64,y,114,40,13,focus_row,c[3]);
        bool missing=*override&&g_str_has_prefix(override,"local:")&&strcmp(override,chosen);
        if(*override)snprintf(value,sizeof value,"%s%s",choice_name(override),missing?" · missing":" · override");else snprintf(value,sizeof value,"Inherited · %s",semantic_live_pack());
        button(cr,184,y+5,218,30,value,focus_row&&v->column==0,inside(px,py,184,y+5,218,30),!*override||missing,c);
        semantic_live_draw(cr,"chevron-down",380,y+14,12,c[4]);
        button(cr,408,y+5,82,30,"PNG…",focus_row&&v->column==1,inside(px,py,408,y+5,82,30),false,c);
        button(cr,496,y+5,76,30,"Reset",focus_row&&v->column==2,inside(px,py,496,y+5,76,30),!*override,c);
    }
    if(semantic_icons_count()>v->visible){int track=v->visible*ROW_H-4,thumb=MAX(12,track*v->visible/semantic_icons_count());int top=(track-thumb)*v->scroll/MAX(1,semantic_icons_count()-v->visible);ui_fill(cr,584,LIST_Y+top,3,thumb,2,c[4]);}
    ui_text_fit(cr,"Use arrows to focus controls · Enter to choose · PNG masks are local only",20,height-54,560,22,11,0,c[4]);
    if(v->drop_open){const char *role=semantic_icons_role(v->drop_role);int n=semantic_icons_choice_count(role)+1,row_y=LIST_Y+(v->drop_role-v->scroll)*ROW_H;
        v->drop_x=184;v->drop_h=n*36+10;v->drop_y=CLAMP(row_y+41,100,MAX(100,height-v->drop_h-28));
        ui_fill(cr,v->drop_x,v->drop_y,242,v->drop_h,9,c[0]);ui_outline(cr,v->drop_x,v->drop_y,242,v->drop_h,9,1.2,c[2]);
        for(int i=0;i<n;i++){int y=v->drop_y+5+i*36;const char *asset=i?semantic_icons_choice(role,i-1):semantic_icons_default_asset(semantic_live_pack(),role);
            if(i==v->drop_selected||inside(px,py,v->drop_x+5,y,232,36))ui_fill(cr,v->drop_x+5,y,232,36,6,c[7]);
            semantic_live_preview(cr,role,asset,v->drop_x+14,y+6,24,c[5]);ui_text(cr,i?choice_name(asset):"Inherited (preset default)",v->drop_x+50,y,36,13,i==v->drop_selected,c[3]);}
    }
}
