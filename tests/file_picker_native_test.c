#define _POSIX_C_SOURCE 200809L
#include "file_chooser.h"
#include "file_picker.h"
#include <assert.h>
#include <cairo/cairo.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>

static const uint32_t dark[]={0x17181c,0x22242a,0x353841,0xe9e9ef,0x9ca0ab,0xe36159,0x18191d,0x30333b};
static const uint32_t light[]={0xece9e5,0xf7f5f2,0xcecaca,0x201e1d,0x656060,0xc44844,0xffffff,0xdfd7d2};
static void preview(FileChooser*c,const char *path,int scale,const uint32_t colors[8]){
 cairo_surface_t *image=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,520*scale,430*scale);assert(cairo_surface_status(image)==CAIRO_STATUS_SUCCESS);
 cairo_t *cr=cairo_create(image);cairo_scale(cr,scale,scale);file_chooser_native_draw(c,cr,0,0,520,430,colors);assert(cairo_status(cr)==CAIRO_STATUS_SUCCESS);cairo_destroy(cr);
 if(path)assert(cairo_surface_write_to_png(image,path)==CAIRO_STATUS_SUCCESS);
 cairo_surface_destroy(image);
}
static void touch(const char*path){assert(g_file_set_contents(path,"synthetic",-1,NULL));}
int main(int argc,char **argv){
 char dir[]="/tmp/sangui-native-picker-XXXXXX";assert(mkdtemp(dir));char album[512],image[512],secret[512],other[512],save[512];
 snprintf(album,sizeof album,"%s/Albums",dir);assert(!mkdir(album,0700));
 snprintf(image,sizeof image,"%s/portrait.png",dir);touch(image);snprintf(secret,sizeof secret,"%s/.private.png",dir);touch(secret);snprintf(other,sizeof other,"%s/notes.txt",dir);touch(other);snprintf(save,sizeof save,"%s/new.png",dir);
 NativePicker *probe=picker_new(FILE_CHOOSE_PNG,dir,"Choose image");assert(picker_count(probe)==2);assert(picker_input(probe,FILE_PICK_HIDDEN,NULL));assert(picker_count(probe)==3);picker_free(probe);
 FileChooser*c=file_chooser_begin_native(FILE_CHOOSE_PNG,dir,"Choose profile image","");assert(c&&file_chooser_is_native(c)&&!file_chooser_pending());
 preview(c,argc>1?argv[1]:NULL,1,dark);assert(file_chooser_native_hit(c,100,60)==2&&file_chooser_native_hit(c,25,100)==1);
 assert(file_chooser_native_input(c,FILE_PICK_DOWN,NULL));assert(file_chooser_native_input(c,FILE_PICK_ENTER,NULL));assert(!strcmp(file_chooser_native_text(c),album));assert(file_chooser_native_input(c,FILE_PICK_BACK,NULL));
 assert(file_chooser_native_click(c,100,60));assert(file_chooser_native_text_focus(c));assert(file_chooser_native_input(c,FILE_PICK_SELECT_ALL,NULL));assert(!file_chooser_native_input(c,FILE_PICK_TEXT,"\n"));assert(file_chooser_native_input(c,FILE_PICK_TEXT,image));assert(file_chooser_native_input(c,FILE_PICK_ENTER,NULL));assert(file_chooser_state(c)==FILE_CHOOSE_SELECTED&&!strcmp(file_chooser_path(c),image));file_chooser_free(c);
 c=file_chooser_begin_native(FILE_CHOOSE_DIRECTORY,dir,"Choose project directory","");preview(c,NULL,1,dark);assert(file_chooser_native_input(c,FILE_PICK_DOWN,NULL));assert(file_chooser_native_input(c,FILE_PICK_OPEN,NULL));assert(!strcmp(file_chooser_path(c),album));file_chooser_free(c);
 c=file_chooser_begin_native(FILE_CHOOSE_SAVE_PNG,save,"Save screenshot as","");preview(c,argc>2?argv[2]:NULL,2,light);assert(file_chooser_native_input(c,FILE_PICK_OPEN,NULL));assert(!strcmp(file_chooser_path(c),save));assert(access(save,F_OK));file_chooser_free(c);
 c=file_chooser_begin_native(FILE_CHOOSE_IMAGE,dir,"Cancel","");assert(file_chooser_native_input(c,FILE_PICK_ESCAPE,NULL));assert(file_chooser_state(c)==FILE_CHOOSE_CANCELLED&&!file_chooser_path(c));file_chooser_free(c);
 char many[512];snprintf(many,sizeof many,"%s/Many",dir);assert(!mkdir(many,0700));for(int i=0;i<530;i++){char p[640];snprintf(p,sizeof p,"%s/%03d.png",many,i);touch(p);}probe=picker_new(FILE_CHOOSE_PNG,many,"Cap");assert(picker_count(probe)==512&&picker_truncated(probe));picker_free(probe);
 for(int i=0;i<530;i++){char p[640];snprintf(p,sizeof p,"%s/%03d.png",many,i);unlink(p);}assert(!rmdir(many));
 unlink(other);unlink(secret);unlink(image);assert(!rmdir(album));assert(!rmdir(dir));
 puts("native picker: directory navigation, filters, hidden toggle, path input, directory/file/save, cancellation, bounded enumeration, native 1x/2x preview passed");
}
