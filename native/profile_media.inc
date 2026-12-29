/* Explicit local import. The decoder receives only a sealed media descriptor;
   the live shell and locker render a small, validated PNG atlas, never a video. */
#define PROFILE_MEDIA_MAX (8u*1024u*1024u)
static const char*profile_media_format(const unsigned char*p,size_t n){
 if(n>=6&&(!memcmp(p,"GIF87a",6)||!memcmp(p,"GIF89a",6)))return "gif";
 if(n>=12&&!memcmp(p+4,"ftyp",4))return "mov";
 if(n>=4&&!memcmp(p,"\x1a\x45\xdf\xa3",4))return "matroska";
 return NULL;
}
static bool profile_media_write(int fd,const void*data,size_t len){
 const unsigned char*p=data;while(len){ssize_t n=write(fd,p,len);if(n<0&&errno==EINTR)continue;if(n<=0)return false;p+=n;len-=(size_t)n;}return true;
}
static int profile_media_input(const char*path,const char**format){
 if(!path||!g_path_is_absolute(path)||strlen(path)>255)return -1;
 int fd=open(path,O_RDONLY|O_CLOEXEC|O_NOFOLLOW|O_NONBLOCK);if(fd<0)return -1;struct stat st;
 if(fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_size<=0||st.st_size>PROFILE_MEDIA_MAX){close(fd);return -1;}
 size_t len=(size_t)st.st_size,at=0;unsigned char*bytes=g_try_malloc(len);if(!bytes){close(fd);return -1;}
 while(at<len){ssize_t n=read(fd,bytes+at,len-at);if(n<0&&errno==EINTR)continue;if(n<=0)break;at+=(size_t)n;}unsigned char extra;ssize_t last;do{last=read(fd,&extra,1);}while(last<0&&errno==EINTR);close(fd);
 *format=at==len&&last==0?profile_media_format(bytes,len):NULL;int mem=-1;
 if(*format){mem=memfd_create("sangui-avatar-input",MFD_CLOEXEC|MFD_ALLOW_SEALING);if(mem>=0&&(!profile_media_write(mem,bytes,len)||lseek(mem,0,SEEK_SET)<0||fcntl(mem,F_ADD_SEALS,F_SEAL_WRITE|F_SEAL_GROW|F_SEAL_SHRINK|F_SEAL_SEAL)<0)){close(mem);mem=-1;}}
 g_free(bytes);return mem;
}
struct profile_media_wait {GMainLoop*loop;bool ok;};
static void profile_media_done(GObject*object,GAsyncResult*result,gpointer data){struct profile_media_wait*w=data;w->ok=g_subprocess_wait_check_finish(G_SUBPROCESS(object),result,NULL);g_main_loop_quit(w->loop);}
static gboolean profile_media_timeout(gpointer data){g_subprocess_force_exit(G_SUBPROCESS(data));return G_SOURCE_REMOVE;}
static bool profile_media_convert(int input,const char*format,int output){
 char*ffmpeg=g_find_program_in_path("ffmpeg");if(!ffmpeg){close(input);return false;}
 int copy=fcntl(output,F_DUPFD_CLOEXEC,4);if(copy<0){close(input);g_free(ffmpeg);return false;}
 GSubprocessLauncher*l=g_subprocess_launcher_new(G_SUBPROCESS_FLAGS_STDERR_SILENCE);
 g_subprocess_launcher_take_fd(l,input,3);g_subprocess_launcher_take_stdout_fd(l,copy);
 const char*args[]={ffmpeg,"-hide_banner","-v","error","-nostdin","-max_alloc","16777216","-max_pixels","4194304","-threads","1","-filter_threads","1","-protocol_whitelist","fd,pipe","-f",format,"-fd","3","-i","fd:","-map","0:v:0","-an","-sn","-dn","-vf","fps=12,scale=96:96:force_original_aspect_ratio=increase,crop=96:96,setsar=1,tpad=stop_mode=clone:stop_duration=2,trim=duration=2,tile=6x4","-frames:v","1","-c:v","png","-fs","2097152","-f","image2pipe","pipe:1",NULL};
 GSubprocess*p=g_subprocess_launcher_spawnv(l,args,NULL);g_object_unref(l);g_free(ffmpeg);if(!p)return false;
 GMainContext*ctx=g_main_context_new();g_main_context_push_thread_default(ctx);struct profile_media_wait w={.loop=g_main_loop_new(ctx,FALSE)};
 GSource*deadline=g_timeout_source_new(3500);g_source_set_callback(deadline,profile_media_timeout,p,NULL);g_source_attach(deadline,ctx);g_subprocess_wait_check_async(p,NULL,profile_media_done,&w);g_main_loop_run(w.loop);
 g_source_destroy(deadline);g_source_unref(deadline);g_main_loop_unref(w.loop);g_main_context_pop_thread_default(ctx);g_main_context_unref(ctx);g_object_unref(p);return w.ok;
}
static char*profile_media_create(const char*path){
 const char*format=NULL;int in=profile_media_input(path,&format);if(in<0)return NULL;
 char*dir=g_build_filename(g_get_user_config_dir(),"sangui","avatars",NULL);char*name=g_build_filename(dir,"avatar-motion-XXXXXX.png",NULL);
 if(g_mkdir_with_parents(dir,0700)<0){close(in);g_free(dir);g_free(name);return NULL;}
 g_free(dir);int out=mkstemps(name,4);if(out<0){close(in);g_free(name);return NULL;}
 if(fcntl(out,F_SETFD,FD_CLOEXEC)<0){close(in);close(out);unlink(name);g_free(name);return NULL;}
 bool converted=profile_media_convert(in,format,out);struct stat st;bool valid=converted&&!fstat(out,&st)&&S_ISREG(st.st_mode)&&st.st_size>0&&st.st_size<=2097152;close(out);
 if(!valid){unlink(name);g_free(name);return NULL;}return name;
}
struct profile_media_job {gint refs,done;char*source,*atlas;};
static gint profile_media_workers;
static void profile_media_drop(struct profile_media_job*j){if(!j||!g_atomic_int_dec_and_test(&j->refs))return;if(j->atlas)unlink(j->atlas);g_free(j->atlas);g_free(j->source);g_free(j);}
static gpointer profile_media_worker(gpointer data){struct profile_media_job*j=data;j->atlas=profile_media_create(j->source);g_atomic_int_set(&j->done,1);profile_media_drop(j);g_atomic_int_set(&profile_media_workers,0);return NULL;}
static struct profile_media_job*profile_media_start(const char*path){
 if(!path||!*path||strlen(path)>255||!g_path_is_absolute(path)||!g_utf8_validate(path,-1,NULL))return NULL;
 if(!g_atomic_int_compare_and_exchange(&profile_media_workers,0,1))return NULL;
 struct profile_media_job*j=g_new0(struct profile_media_job,1);j->refs=2;j->source=g_strdup(path);GThread*t=g_thread_try_new("avatar-import",profile_media_worker,j,NULL);
 if(!t){profile_media_drop(j);profile_media_drop(j);g_atomic_int_set(&profile_media_workers,0);return NULL;}g_thread_unref(t);return j;
}
static bool profile_media_ready(struct profile_media_job*j){return j&&g_atomic_int_get(&j->done);}
static int profile_media_commit(struct profile_media_job*j){
 if(!profile_media_ready(j)||!j->atlas)return -1;int rc=cfg_set_profile_animation(j->atlas,j->source);if(!rc)g_clear_pointer(&j->atlas,g_free);return rc;
}
