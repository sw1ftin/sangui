#define _GNU_SOURCE
#include "../native/input_export.h"
#include <assert.h>
#include <fcntl.h>
#include <glib.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static char *read_text(const char*path){char *p=NULL;assert(g_file_get_contents(path,&p,NULL,NULL));return p;}
int main(void){
 char *base=g_dir_make_tmp("sangui-input-export-XXXXXX",NULL);assert(base);
 char *root=g_build_filename(base,"sangui",NULL),*path=g_build_filename(root,"generated","input.lua",NULL),*outside=g_build_filename(base,"outside.lua",NULL);
 assert(input_export_write(root,8,1)<0&&access(root,F_OK)!=0);
 assert(input_export_write(root,0,-25)==0);
 char *p=read_text(path);assert(strstr(p,"hl.config({[\"input.sensitivity\"]=-0.25})")&&!strstr(p,"/eval"));g_free(p);
 assert(input_export_write(root,1,1)==0&&input_export_write(root,3,0)==0&&input_export_write(root,0,50)==0);
 p=read_text(path);assert(strstr(p,"input.sensitivity\"]=0.50")&&strstr(p,"input.accel_profile\"]=\"adaptive\"")&&strstr(p,"input.touchpad.tap_to_click\"]=false")&&!strstr(p,"-0.25"));g_free(p);
 struct stat st;assert(stat(path,&st)==0&&(st.st_mode&0777)==0600&&st.st_nlink==1);
 assert(g_file_set_contents(path,"-- Sangui input v1\n-- hand-edited\n",-1,NULL));assert(input_export_write(root,0,10)<0);p=read_text(path);assert(strstr(p,"hand-edited"));g_free(p);
 assert(unlink(path)==0);assert(g_file_set_contents(outside,"not owned by export",-1,NULL));assert(symlink(outside,path)==0);assert(input_export_write(root,0,10)<0);p=read_text(outside);assert(!strcmp(p,"not owned by export"));g_free(p);
 assert(unlink(path)==0);assert(link(outside,path)==0);assert(input_export_write(root,0,10)<0);assert(unlink(path)==0);
 assert(input_export_write(root,6,9)<0&&access(path,F_OK)!=0);
 assert(input_export_write(root,10,2000)==0);p=read_text(path);assert(strstr(p,"input.repeat_delay\"]=2000"));g_free(p);
 assert(unlink(path)==0);assert(unlink(outside)==0);char *generated=g_build_filename(root,"generated",NULL);assert(rmdir(generated)==0&&rmdir(root)==0&&rmdir(base)==0);g_free(generated);g_free(path);g_free(root);g_free(outside);g_free(base);
 puts("PASS: input export fixed canonical Lua, per-option replacement/preservation, reject invalid/modified/symlink/hardlink destinations (temporary root only)");
}
