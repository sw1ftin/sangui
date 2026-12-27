#define _GNU_SOURCE
#include "screenshot.h"
#include <gio/gio.h>
#include <glib/gstdio.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/stat.h>
#include <cairo/cairo.h>
static bool valid_geometry(const char*g){
 if(!g||strlen(g)>80)return false;
 const char*p=g;char*end=NULL;long vals[4];const char sep[]={',',' ','x',0};
 for(int i=0;i<4;i++){errno=0;vals[i]=strtol(p,&end,10);if(end==p||errno||*end!=sep[i]||vals[i]<-1000000||vals[i]>1000000)return false;p=end+1;}
 return vals[2]>0&&vals[3]>0;
}
static char*new_path(const char*directory){
 const char*pictures=g_get_user_special_dir(G_USER_DIRECTORY_PICTURES);char*base=pictures?g_strdup(pictures):g_build_filename(g_get_home_dir(),"Pictures",NULL);
 char*dir=directory&&g_path_is_absolute(directory)?g_strdup(directory):g_build_filename(base,"Screenshots",NULL);g_free(base);
 if(g_mkdir_with_parents(dir,0700)<0){fprintf(stderr,"sangui: cannot create screenshot directory: %s\n",strerror(errno));g_free(dir);return NULL;}
 GDateTime*t=g_date_time_new_now_local();char*date=g_date_time_format(t,"%Y%m%d-%H%M%S");g_date_time_unref(t);
 char*path=g_strdup_printf("%s/Sangui-%s-XXXXXX.png",dir,date);g_free(date);g_free(dir);
 int fd=mkstemps(path,4);if(fd<0){fprintf(stderr,"sangui: cannot reserve screenshot filename: %s\n",strerror(errno));g_free(path);return NULL;}
 close(fd);return path;
}
static bool binary_available(const char*name){char*p=g_find_program_in_path(name);bool ok=p!=NULL;g_free(p);return ok;}
struct grim_wait {GMainLoop*loop;GError*err;bool ok;};
static void grim_done(GObject*object,GAsyncResult*result,gpointer data){
 struct grim_wait*w=data;w->ok=g_subprocess_wait_check_finish(G_SUBPROCESS(object),result,&w->err);g_main_loop_quit(w->loop);
}
static gboolean grim_timeout(gpointer data){g_subprocess_force_exit(G_SUBPROCESS(data));return G_SOURCE_REMOVE;}
static int run_grim(const char*geometry,const char*path,bool cursor){
 const char*argv[8]={"grim","-t","png"};int n=3;
 if(cursor)argv[n++]="-c";if(geometry){argv[n++]="-g";argv[n++]=geometry;}argv[n++]=path;argv[n]=NULL;
 GError*err=NULL;GSubprocess*p=g_subprocess_newv(argv,G_SUBPROCESS_FLAGS_NONE,&err);
 if(!p){if(err){fprintf(stderr,"sangui: grim: %s\n",err->message);g_error_free(err);}return -1;}
 GMainContext*ctx=g_main_context_new();g_main_context_push_thread_default(ctx);
 struct grim_wait w={.loop=g_main_loop_new(ctx,FALSE)};
 GSource*deadline=g_timeout_source_new(3000);g_source_set_callback(deadline,grim_timeout,p,NULL);g_source_attach(deadline,ctx);
 g_subprocess_wait_check_async(p,NULL,grim_done,&w);g_main_loop_run(w.loop);
 g_source_destroy(deadline);g_source_unref(deadline);g_main_loop_unref(w.loop);g_main_context_pop_thread_default(ctx);g_main_context_unref(ctx);g_object_unref(p);
 if(w.err){fprintf(stderr,"sangui: grim: %s\n",w.err->message);g_error_free(w.err);}return w.ok?0:-1;
}
static int copy_png(const char*path){
 int fd=open(path,O_RDONLY|O_CLOEXEC);if(fd<0)return -1;
 GSubprocessLauncher*l=g_subprocess_launcher_new(G_SUBPROCESS_FLAGS_NONE);
 g_subprocess_launcher_take_stdin_fd(l,fd);const char*argv[]={"wl-copy","--type","image/png",NULL};
 GError*err=NULL;GSubprocess*p=g_subprocess_launcher_spawnv(l,argv,&err);g_object_unref(l);
 bool ok=p&&g_subprocess_wait_check(p,NULL,&err);if(p)g_object_unref(p);
 if(err){fprintf(stderr,"sangui: wl-copy: %s\n",err->message);g_error_free(err);}return ok?0:-1;
}
static int capture(int mode,bool copy,char**destination,bool temporary,bool cursor,const char*directory){
 if(mode!=1&&mode!=2){fprintf(stderr,"sangui: choose region or screen\n");return 2;}
 if(!binary_available("grim")||(mode==1&&!binary_available("slurp"))){fprintf(stderr,"sangui: screenshot needs grim%s (install optional packages)\n",mode==1?" and slurp":"");return 2;}
 if(copy&&!binary_available("wl-copy")){fprintf(stderr,"sangui: --copy needs wl-clipboard\n");return 2;}
 char*geometry=NULL;
 if(mode==1){
   char*argv[]={"slurp","-f","%x,%y %wx%h",NULL};
   char*stderr_text=NULL;GError*err=NULL;int status=0;
   bool ok=g_spawn_sync(NULL,argv,NULL,G_SPAWN_SEARCH_PATH,NULL,NULL,&geometry,&stderr_text,&status,&err);
   if(!ok){fprintf(stderr,"sangui: slurp: %s\n",err?err->message:"could not start");g_clear_error(&err);g_free(geometry);g_free(stderr_text);return 2;}
   if(!g_spawn_check_wait_status(status,NULL)){
     bool cancel=!stderr_text||!*g_strstrip(stderr_text)||strstr(stderr_text,"cancel")||strstr(stderr_text,"Cancel");
     if(!cancel)fprintf(stderr,"sangui: slurp: %s\n",stderr_text);
     g_free(geometry);g_free(stderr_text);return cancel?0:2;
   }
   g_free(stderr_text);if(geometry)g_strstrip(geometry);
   if(!geometry||!*geometry){g_free(geometry);return 0;}
   if(!valid_geometry(geometry)){fprintf(stderr,"sangui: slurp returned invalid geometry\n");g_free(geometry);return 2;}
 }
 char*path=temporary?g_build_filename(g_get_tmp_dir(),"sangui-capture-XXXXXX.png",NULL):new_path(directory);
 if(temporary){int fd=mkstemps(path,4);if(fd<0){g_free(path);path=NULL;}else close(fd);}
 if(!path){g_free(geometry);return 2;}
 int result=run_grim(geometry,path,cursor);g_free(geometry);
 struct stat st;if(result!=0||stat(path,&st)<0||st.st_size<=0){g_remove(path);g_free(path);return 2;}
 if(destination){*destination=path;return 0;}
 printf("%s\n",path);fflush(stdout);
 if(copy&&copy_png(path)!=0){fprintf(stderr,"sangui: screenshot saved; clipboard copy failed\n");g_free(path);return 2;}
 g_free(path);return 0;
}
int screenshot_run(int mode,bool copy,bool cursor,const char*directory){return capture(mode,copy,NULL,false,cursor,directory);}
int screenshot_capture(int mode,char**path,bool cursor){*path=NULL;return capture(mode,false,path,true,cursor,NULL);}
int screenshot_export(cairo_surface_t*image,bool copy,const char*directory){
 char*path=copy?g_build_filename(g_get_tmp_dir(),"sangui-copy-XXXXXX.png",NULL):new_path(directory);
 if(!path)return 2;
 if(copy){int fd=mkstemps(path,4);if(fd<0){g_free(path);return 2;}close(fd);}
 if(cairo_surface_write_to_png(image,path)!=CAIRO_STATUS_SUCCESS){g_remove(path);g_free(path);return 2;}
 int rc=0;
 if(copy){rc=copy_png(path)!=0?2:0;g_remove(path);}
 else {printf("%s\n",path);fflush(stdout);}
 g_free(path);return rc;
}
/* Save As only: write through the exact fd we created, not by reopening
 * the chooser path. Never overwrite an existing regular file or symlink. */
static cairo_status_t png_fd_write(void*data,const unsigned char*bytes,unsigned int length){
 int fd=*(int*)data;size_t left=length;
 while(left){ssize_t n=write(fd,bytes,left);if(n<0&&errno==EINTR)continue;if(n<=0)return CAIRO_STATUS_WRITE_ERROR;bytes+=n;left-=(size_t)n;}
 return CAIRO_STATUS_SUCCESS;
}
int screenshot_save_as(cairo_surface_t*image,const char*path){
 if(!image||cairo_surface_status(image)!=CAIRO_STATUS_SUCCESS||!path||strnlen(path,4096)>=4096||!g_path_is_absolute(path)||!g_utf8_validate(path,-1,NULL)||path[strlen(path)-1]=='/')return 2;
 for(const char*p=path;*p;p=g_utf8_next_char(p))if(g_unichar_iscntrl(g_utf8_get_char(p)))return 2;
 char*dir=g_path_get_dirname(path),*name=g_path_get_basename(path);const char*ext=strrchr(name,'.');
 if(!ext||ext==name||g_ascii_strcasecmp(ext,".png")){g_free(dir);g_free(name);return 2;}
 int dfd=open(dir,O_RDONLY|O_DIRECTORY|O_CLOEXEC);g_free(dir);
 if(dfd<0){g_free(name);return 2;}
 int fd=openat(dfd,name,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0600);
 if(fd<0){int rc=(errno==EEXIST||errno==ELOOP)?3:2;close(dfd);g_free(name);return rc;}
 struct stat original,current;bool known=fstat(fd,&original)==0;
 bool ok=known&&cairo_surface_write_to_png_stream(image,png_fd_write,&fd)==CAIRO_STATUS_SUCCESS;
 if(ok&&fsync(fd)<0)ok=false;
 if(close(fd)<0)ok=false;
 if(!ok&&known&&fstatat(dfd,name,&current,AT_SYMLINK_NOFOLLOW)==0&&original.st_dev==current.st_dev&&original.st_ino==current.st_ino)unlinkat(dfd,name,0);
 close(dfd);g_free(name);
 if(!ok)return 2;
 printf("%s\n",path);fflush(stdout);return 0;
}
int screenshot_spawn(int mode,bool copy){
 if(mode!=1&&mode!=2)return -1;
 char*argv[]={"/proc/self/exe","screenshot",mode==1?"region":"screen",copy?"--copy":NULL,NULL};
 GError*err=NULL;bool ok=g_spawn_async(NULL,argv,NULL,0,NULL,NULL,NULL,&err);
 if(err){fprintf(stderr,"sangui: %s\n",err->message);g_error_free(err);}return ok?0:-1;
}

int screenshot_spawn_frozen(int mode,bool cursor){
 if(mode<1||mode>4)return -1;
 char*path=NULL;if(screenshot_capture(2,&path,cursor)||!path)return -1;
 int fd=open(path,O_RDONLY|O_CLOEXEC|O_NOFOLLOW);g_remove(path);g_free(path);if(fd<0)return -1;
 GSubprocessLauncher*launcher=g_subprocess_launcher_new(G_SUBPROCESS_FLAGS_NONE);
 g_subprocess_launcher_take_fd(launcher,fd,3);
 const char*modes[]={"region","screen","region-save","region-copy"};
 const char*argv[]={"/proc/self/exe","--frozen-capture",modes[mode-1],NULL};
 GError*err=NULL;GSubprocess*child=g_subprocess_launcher_spawnv(launcher,argv,&err);g_object_unref(launcher);
 if(err){fprintf(stderr,"sangui: frozen capture: %s\n",err->message);g_error_free(err);}
 if(!child)return -1;g_object_unref(child);return 0;
}
