#define _POSIX_C_SOURCE 200809L
#include "file_picker.h"
#include "ui.h"
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#define ROW_LIMIT 512
#define SCAN_LIMIT 4096
#define PATH_LIMIT 4095
#define ROW_H 29

typedef struct {char *name;bool dir;} PickerRow;
struct NativePicker {
    int kind,selected,offset,focus,caret;bool hidden,all,truncated;
    char *dir,*title,*path_text,*filename,*result;
    char notice[128];GPtrArray *rows;
    int x,y,w,h,body_top,visible,body_bottom,path_x,path_w,hidden_x,footer;
};
static bool text_ok(const char *text,size_t limit){
    if(!text||strnlen(text,limit+1)>limit||!g_utf8_validate(text,-1,NULL))return false;
    for(const char*p=text;*p;p=g_utf8_next_char(p))if(g_unichar_iscntrl(g_utf8_get_char(p)))return false;
    return true;
}
static void free_row(gpointer ptr){PickerRow *r=ptr;g_free(r->name);g_free(r);}
static int row_cmp(gconstpointer a,gconstpointer b){
    const PickerRow *ra=*(PickerRow *const*)a,*rb=*(PickerRow *const*)b;
    if(ra->dir!=rb->dir)return ra->dir?-1:1;
    int cmp=g_ascii_strcasecmp(ra->name,rb->name);return cmp?cmp:strcmp(ra->name,rb->name);
}
static bool save_mode(const NativePicker *p){return p->kind==FILE_CHOOSE_SAVE_PNG;}
static void set_notice(NativePicker *p,const char*message){g_strlcpy(p->notice,message,sizeof p->notice);}
static void focus(NativePicker *p,int which){p->focus=which;p->all=false;p->caret=(int)strlen(which==3?p->filename:p->path_text);}
static bool reload(NativePicker *p,const char *directory){
    if(!file_chooser_path_valid(FILE_CHOOSE_DIRECTORY,directory)){set_notice(p,"Choose an accessible local directory.");return false;}
    DIR *d=opendir(directory);if(!d){set_notice(p,"Cannot read this directory.");return false;}
    GPtrArray *rows=g_ptr_array_new_with_free_func(free_row);unsigned scanned=0;bool truncated=false;
    struct dirent *entry;
    while((entry=readdir(d))){
        if(++scanned>SCAN_LIMIT||rows->len>=ROW_LIMIT){truncated=true;break;}
        const char *name=entry->d_name;
        if(!strcmp(name,".")||!strcmp(name,"..")||(!p->hidden&&name[0]=='.')||!text_ok(name,255))continue;
        char *path=g_build_filename(directory,name,NULL);struct stat st;
        bool accessible=strlen(path)<=PATH_LIMIT&&!stat(path,&st);bool is_dir=accessible&&S_ISDIR(st.st_mode);
        int kind=save_mode(p)?FILE_CHOOSE_PNG:p->kind;
        bool included=accessible&&(is_dir||(kind!=FILE_CHOOSE_DIRECTORY&&S_ISREG(st.st_mode)&&file_chooser_path_valid(kind,path)));g_free(path);
        if(!included)continue;
        PickerRow *row=g_new0(PickerRow,1);row->name=g_strdup(name);row->dir=is_dir;g_ptr_array_add(rows,row);
    }
    closedir(d);g_ptr_array_sort(rows,row_cmp);
    char *copy=g_strdup(directory);g_ptr_array_unref(p->rows);p->rows=rows;g_free(p->dir);p->dir=copy;
    g_free(p->path_text);p->path_text=g_strdup(copy);p->selected=-1;p->offset=0;p->truncated=truncated;
    set_notice(p,truncated?"Directory list limited. Enter a full path.":"");focus(p,1);return true;
}
static PickerRow *selected(const NativePicker *p){return p->selected>=0&&(unsigned)p->selected<p->rows->len?g_ptr_array_index(p->rows,p->selected):NULL;}
static void reveal(NativePicker *p){
    int visible=MAX(1,p->visible);if(p->selected>=0){if(p->selected<p->offset)p->offset=p->selected;if(p->selected>=p->offset+visible)p->offset=p->selected-visible+1;}
    p->offset=CLAMP(p->offset,0,MAX(0,(int)p->rows->len-visible));
}
static void choose_row(NativePicker *p,int row){
    p->selected=CLAMP(row,-1,(int)p->rows->len-1);PickerRow *r=selected(p);
    if(save_mode(p)&&r&&!r->dir){g_free(p->filename);p->filename=g_strdup(r->name);}
    focus(p,1);reveal(p);
}
static int select_path(NativePicker *p,const char *path){
    if(!file_chooser_path_valid(p->kind,path)){set_notice(p,"Select a valid local path.");return 1;}
    g_free(p->result);p->result=g_strdup(path);return 2;
}
static int enter_row(NativePicker *p){
    PickerRow *r=selected(p);if(!r)return 0;
    char *path=g_build_filename(p->dir,r->name,NULL);int result=1;
    if(r->dir)reload(p,path);else if(save_mode(p)){g_free(p->filename);p->filename=g_strdup(r->name);focus(p,3);}else result=select_path(p,path);
    g_free(path);return result;
}
static int open_selection(NativePicker *p){
    if(p->focus==0&&strcmp(p->path_text,p->dir)){
        if(p->kind!=FILE_CHOOSE_DIRECTORY&&file_chooser_path_valid(FILE_CHOOSE_DIRECTORY,p->path_text)){reload(p,p->path_text);return 1;}
        return select_path(p,p->path_text);
    }
    PickerRow *r=selected(p);
    if(save_mode(p)){
        if(!*p->filename||strchr(p->filename,'/')){set_notice(p,"Enter a PNG filename.");return 1;}
        char *path=g_build_filename(p->dir,p->filename,NULL);int result=select_path(p,path);g_free(path);return result;
    }
    if(r){char *path=g_build_filename(p->dir,r->name,NULL);int result;
        if(r->dir&&p->kind!=FILE_CHOOSE_DIRECTORY){reload(p,path);result=1;}else result=select_path(p,path);g_free(path);return result;
    }
    if(p->kind==FILE_CHOOSE_DIRECTORY)return select_path(p,p->dir);
    set_notice(p,"Select a file first.");return 1;
}
static int parent_dir(NativePicker *p){char *parent=g_path_get_dirname(p->dir);reload(p,parent);g_free(parent);return 1;}
static int edit(NativePicker *p,int action,const char *text){
    char **field=p->focus==3?&p->filename:&p->path_text;size_t limit=p->focus==3?255:PATH_LIMIT;
    int len=(int)strlen(*field);p->caret=CLAMP(p->caret,0,len);
    if(action==FILE_PICK_SELECT_ALL){p->all=true;return 1;}
    if(action==FILE_PICK_LEFT){if(p->caret>0)p->caret=(int)(g_utf8_find_prev_char(*field,*field+p->caret)-*field);p->all=false;return 1;}
    if(action==FILE_PICK_RIGHT){if(p->caret<len)p->caret=(int)(g_utf8_next_char(*field+p->caret)-*field);p->all=false;return 1;}
    int start=p->all?0:p->caret,end=p->all?len:p->caret;
    if(action==FILE_PICK_BACKSPACE&&!p->all&&start>0)start=(int)(g_utf8_find_prev_char(*field,*field+start)-*field);
    const char *insert=action==FILE_PICK_TEXT?text:"";
    if(!text_ok(insert,limit)||(p->focus==3&&strchr(insert,'/'))||(size_t)(len-end+start)+strlen(insert)>limit)return 0;
    char *prefix=g_strndup(*field,(size_t)start),*result=g_strconcat(prefix,insert,*field+end,NULL);g_free(prefix);g_free(*field);*field=result;p->all=false;p->caret=start+(int)strlen(insert);return 1;
}
NativePicker *picker_new(int kind,const char *current,const char *title){
    NativePicker *p=g_new0(NativePicker,1);p->kind=kind;p->title=g_strdup(title);p->rows=g_ptr_array_new_with_free_func(free_row);p->dir=g_strdup("/");p->path_text=g_strdup("/");p->filename=g_strdup("Sangui.png");p->selected=-1;
    char *initial=NULL;
    if(*current){if(file_chooser_path_valid(FILE_CHOOSE_DIRECTORY,current))initial=g_strdup(current);else {initial=g_path_get_dirname(current);if(save_mode(p)){char *name=g_path_get_basename(current);if(text_ok(name,255)){g_free(p->filename);p->filename=name;}else g_free(name);}}}
    if(!initial||!file_chooser_path_valid(FILE_CHOOSE_DIRECTORY,initial)){g_free(initial);initial=g_strdup(g_get_home_dir());}
    if(!reload(p,initial))reload(p,"/");
    g_free(initial);return p;
}
void picker_free(NativePicker *p){if(p){g_ptr_array_unref(p->rows);g_free(p->dir);g_free(p->title);g_free(p->path_text);g_free(p->filename);g_free(p->result);g_free(p);}}
const char *picker_result(const NativePicker *p){return p->result;}
const char *picker_text(const NativePicker *p){return p->focus==3?p->filename:p->path_text;}
int picker_count(const NativePicker *p){return (int)p->rows->len;}
int picker_truncated(const NativePicker *p){return p->truncated;}
int picker_text_focus(const NativePicker *p){return p->focus==0||p->focus==3;}
int picker_input(NativePicker *p,int action,const char *text){
    if(action==FILE_PICK_ESCAPE)return 3;
    if(action==FILE_PICK_OPEN)return open_selection(p);
    if(action==FILE_PICK_BACK)return parent_dir(p);
    if(action==FILE_PICK_HOME){reload(p,g_get_home_dir());return 1;}
    if(action==FILE_PICK_HIDDEN){p->hidden=!p->hidden;reload(p,p->dir);return 1;}
    if(action==FILE_PICK_TAB){int next=(p->focus+1)%6;if(next==3&&!save_mode(p))next=4;focus(p,next);return 1;}
    if(action==FILE_PICK_ENTER){
        if(p->focus==0){if(file_chooser_path_valid(FILE_CHOOSE_DIRECTORY,p->path_text)){reload(p,p->path_text);return 1;}return select_path(p,p->path_text);}
        if(p->focus==2)return picker_input(p,FILE_PICK_HIDDEN,NULL);
        if(p->focus==4)return 3;
        if(p->focus==5||p->focus==3)return open_selection(p);
        if(selected(p))return enter_row(p);
        return open_selection(p);
    }
    if(picker_text_focus(p)&&(action==FILE_PICK_TEXT||action==FILE_PICK_BACKSPACE||action==FILE_PICK_LEFT||action==FILE_PICK_RIGHT||action==FILE_PICK_SELECT_ALL))return edit(p,action,text);
    if(action==FILE_PICK_SCROLL_UP||action==FILE_PICK_SCROLL_DOWN){p->offset=CLAMP(p->offset+(action==FILE_PICK_SCROLL_UP?-3:3),0,MAX(0,(int)p->rows->len-MAX(1,p->visible)));return 1;}
    if(action==FILE_PICK_BACKSPACE||action==FILE_PICK_LEFT)return parent_dir(p);
    if(action==FILE_PICK_RIGHT)return enter_row(p);
    if(action==FILE_PICK_UP||action==FILE_PICK_DOWN||action==FILE_PICK_PAGE_UP||action==FILE_PICK_PAGE_DOWN){
        int move=action==FILE_PICK_UP?-1:action==FILE_PICK_DOWN?1:action==FILE_PICK_PAGE_UP?-MAX(1,p->visible):MAX(1,p->visible);
        choose_row(p,CLAMP(p->selected+move,0,MAX(0,(int)p->rows->len-1)));return 1;
    }
    return 0;
}
static bool in(int x,int y,int rx,int ry,int w,int h){return x>=rx&&y>=ry&&x<rx+w&&y<ry+h;}
static int hit_action(const NativePicker *p,int x,int y){
    if(p->w<300||p->h<300)return 0;
    if(in(x,y,p->x+12,p->y+48,34,32))return 1;
    if(in(x,y,p->x+50,p->y+48,34,32))return 2;
    if(in(x,y,p->path_x,p->y+48,p->path_w,32))return 3;
    if(in(x,y,p->hidden_x,p->y+48,72,32))return 4;
    if(save_mode(p)&&in(x,y,p->x+76,p->footer-42,p->w-88,32))return 5;
    if(in(x,y,p->x+p->w-184,p->footer,80,34))return 6;
    if(in(x,y,p->x+p->w-96,p->footer,84,34))return 7;
    if(in(x,y,p->x+12,p->body_top,p->w-24,p->visible*ROW_H)){
        int row=p->offset+(y-p->body_top)/ROW_H;if((unsigned)row<p->rows->len)return 100+row;
    }
    return 0;
}
int picker_target(const NativePicker *p,int x,int y){return hit_action(p,x,y);}
int picker_hit(const NativePicker *p,int x,int y){int hit=hit_action(p,x,y);return hit==3||hit==5?2:!!hit;}
int picker_click(NativePicker *p,int x,int y){
    int hit=hit_action(p,x,y);if(hit==1)return parent_dir(p);if(hit==2)return picker_input(p,FILE_PICK_HOME,NULL);
    if(hit==3){focus(p,0);return 1;}if(hit==4)return picker_input(p,FILE_PICK_HIDDEN,NULL);
    if(hit==5){focus(p,3);return 1;}if(hit==6)return 3;if(hit==7)return open_selection(p);
    if(hit>=100){int row=hit-100;if(row==p->selected)return enter_row(p);choose_row(p,row);return 1;}return 0;
}
static void rgb(cairo_t *cr,uint32_t color){cairo_set_source_rgb(cr,((color>>16)&255)/255.,((color>>8)&255)/255.,(color&255)/255.);}
extern int semantic_live_draw(cairo_t*,const char*,double,double,int,uint32_t) __attribute__((weak));
static void draw_glyph(cairo_t*cr,int kind,int x,int y,uint32_t color){
    const char*roles[]={"chevron-left",NULL,"folder","text","chevron-right"};if(semantic_live_draw&&kind>=0&&kind<5&&roles[kind]&&semantic_live_draw(cr,roles[kind],x,y,22,color))return;
    cairo_save(cr);rgb(cr,color);cairo_set_line_width(cr,1.6);cairo_set_line_join(cr,CAIRO_LINE_JOIN_ROUND);cairo_set_line_cap(cr,CAIRO_LINE_CAP_ROUND);
    if(kind==0){cairo_move_to(cr,x+13,y+4);cairo_line_to(cr,x+6,y+11);cairo_line_to(cr,x+13,y+18);}
    else if(kind==1){cairo_move_to(cr,x+3,y+10);cairo_line_to(cr,x+11,y+3);cairo_line_to(cr,x+19,y+10);cairo_move_to(cr,x+6,y+8);cairo_line_to(cr,x+6,y+19);cairo_line_to(cr,x+16,y+19);cairo_line_to(cr,x+16,y+8);}
    else if(kind==2){cairo_move_to(cr,x+2,y+5);cairo_line_to(cr,x+9,y+5);cairo_line_to(cr,x+11,y+8);cairo_line_to(cr,x+20,y+8);cairo_line_to(cr,x+20,y+18);cairo_line_to(cr,x+2,y+18);cairo_close_path(cr);}
    else if(kind==4){cairo_move_to(cr,x+8,y+5);cairo_line_to(cr,x+15,y+11);cairo_line_to(cr,x+8,y+17);}
    else {cairo_move_to(cr,x+5,y+3);cairo_line_to(cr,x+14,y+3);cairo_line_to(cr,x+19,y+8);cairo_line_to(cr,x+19,y+19);cairo_line_to(cr,x+5,y+19);cairo_close_path(cr);cairo_move_to(cr,x+14,y+3);cairo_line_to(cr,x+14,y+8);cairo_line_to(cr,x+19,y+8);}
    cairo_stroke(cr);cairo_restore(cr);
}
static void button(cairo_t *cr,int x,int y,int w,int h,const char*label,bool primary,bool focused,const uint32_t c[8]){
    ui_fill(cr,x,y,w,h,6,primary?c[5]:c[1]);if(focused)ui_outline(cr,x,y,w,h,6,1.4,c[5]);ui_center(cr,label,x,y,w,h,13,1,primary?c[6]:c[3]);
}
static void field(cairo_t *cr,int x,int y,int w,int h,const char*text,bool focused,const NativePicker*p,const uint32_t c[8]){
    ui_fill(cr,x,y,w,h,6,c[1]);ui_outline(cr,x,y,w,h,6,focused?1.5:1,focused?c[5]:c[2]);
    if(focused&&p->all)ui_fill(cr,x+6,y+5,w-12,h-10,3,c[7]);
    ui_text_fit(cr,text,x+9,y,w-18,h,13,0,c[3]);
    if(focused&&!p->all){char *prefix=g_strndup(text,(size_t)CLAMP(p->caret,0,(int)strlen(text)));double at=MIN((double)(x+w-9),x+9+ui_width(cr,prefix,13,0));g_free(prefix);ui_fill(cr,at,y+8,1,h-16,0,c[5]);}
}
void picker_draw(NativePicker *p,cairo_t *cr,int x,int y,int w,int h,const uint32_t c[8]){
    if(!cr||!c||w<300||h<300){p->w=p->h=0;return;}
    p->x=x;p->y=y;p->w=w;p->h=h;p->path_x=x+88;p->hidden_x=x+w-84;p->path_w=p->hidden_x-p->path_x-4;p->footer=y+h-46;
    p->body_top=y+88;p->body_bottom=p->footer-(save_mode(p)?48:8);p->visible=MAX(1,(p->body_bottom-p->body_top)/ROW_H);p->offset=CLAMP(p->offset,0,MAX(0,(int)p->rows->len-p->visible));
    cairo_save(cr);cairo_rectangle(cr,x,y,w,h);cairo_clip(cr);
    ui_fill(cr,x,y,w,h,10,c[0]);ui_outline(cr,x,y,w,h,10,1,c[2]);ui_text_fit(cr,p->title,x+14,y+5,w-28,34,18,1,c[3]);
    ui_fill(cr,x+12,y+48,34,32,6,c[1]);draw_glyph(cr,0,x+18,y+53,c[3]);ui_fill(cr,x+50,y+48,34,32,6,c[1]);draw_glyph(cr,1,x+56,y+53,c[3]);
    field(cr,p->path_x,y+48,p->path_w,32,p->path_text,p->focus==0,p,c);
    button(cr,p->hidden_x,y+48,72,32,p->hidden?"Hidden: on":"Hidden",false,p->focus==2,c);
    ui_fill(cr,x+12,p->body_top,w-24,p->visible*ROW_H,6,c[1]);
    for(int i=0;i<p->visible&&p->offset+i<(int)p->rows->len;i++){
        int row=p->offset+i,yy=p->body_top+i*ROW_H;PickerRow *r=g_ptr_array_index(p->rows,row);
        if(row==p->selected){ui_fill(cr,x+14,yy+1,w-28,ROW_H-2,5,c[7]);if(p->focus==1)ui_outline(cr,x+14,yy+1,w-28,ROW_H-2,5,1,c[5]);}
        draw_glyph(cr,r->dir?2:3,x+21,yy+4,r->dir?c[5]:c[4]);ui_text_fit(cr,r->name,x+50,yy,w-80,ROW_H,13,0,c[3]);
        if(r->dir)draw_glyph(cr,4,x+w-34,yy+4,c[4]);
    }
    if(!p->rows->len)ui_center(cr,"No matching files",x+12,p->body_top,w-24,p->visible*ROW_H,13,0,c[4]);
    if((int)p->rows->len>p->visible){int track=p->visible*ROW_H,thumb=MAX(12,track*p->visible/(int)p->rows->len);int top=(track-thumb)*p->offset/MAX(1,(int)p->rows->len-p->visible);ui_fill(cr,x+w-16,p->body_top+top,3,thumb,2,c[4]);}
    if(save_mode(p)){ui_text(cr,"Filename",x+12,p->footer-42,32,12,0,c[4]);field(cr,x+76,p->footer-42,w-88,32,p->filename,p->focus==3,p,c);}
    const char*status=p->notice[0]?p->notice:"Tab · arrows · Enter";ui_text_fit(cr,status,x+12,p->footer,MAX(0,w-206),34,11,0,c[4]);
    button(cr,x+w-184,p->footer,80,34,"Cancel",false,p->focus==4,c);button(cr,x+w-96,p->footer,84,34,save_mode(p)?"Save":"Open",true,p->focus==5,c);cairo_restore(cr);
}
