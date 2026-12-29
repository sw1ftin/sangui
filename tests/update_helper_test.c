#define _GNU_SOURCE
#include "../native/update_helper.c"
#include <gio/gio.h>
#include <glib/gstdio.h>
#include <assert.h>
#include <sys/wait.h>
extern char **environ;

int main(int argc,char**argv){
 if(argc==3&&!strcmp(argv[1],"--restart-fixture"))return getpid()==strtol(argv[2],NULL,10)?42:43;
 const char*script="import sys\nraise SystemExit(0 if sys.argv[1:] == ['check', '--tag', 'v0.0.1'] else 2)\n";
 char*dir=g_dir_make_tmp("sangui-inert-helper-XXXXXX",NULL);assert(dir);
 char*path=g_build_filename(dir,"helper.py",NULL);assert(g_file_set_contents(path,script,-1,NULL));assert(!chmod(path,0600));
 char*hash=g_compute_checksum_for_string(G_CHECKSUM_SHA256,script,-1);
 assert(update_helper_fd(path,"")==-1);
 int fd=update_helper_fd(path,hash);assert(fd>=0);
 assert(fcntl(fd,F_GET_SEALS)&F_SEAL_WRITE);
 assert(g_file_set_contents(path,"not the trusted script",-1,NULL));assert(update_helper_fd(path,hash)==-1);
 char*sym=g_build_filename(dir,"symlink.py",NULL);assert(!symlink(path,sym));assert(update_helper_fd(sym,hash)==-1);
 if(!access("/usr/bin/python3",X_OK)){
  GSubprocessLauncher*l=g_subprocess_launcher_new(G_SUBPROCESS_FLAGS_STDOUT_SILENCE|G_SUBPROCESS_FLAGS_STDERR_SILENCE);
  g_subprocess_launcher_take_fd(l,fd,3);
  const char*argv[]={"/usr/bin/python3","-I","/proc/self/fd/3","check","--tag","v0.0.1",NULL};
  GSubprocess*p=g_subprocess_launcher_spawnv(l,argv,NULL);assert(p);assert(g_subprocess_wait_check(p,NULL,NULL));g_object_unref(p);g_object_unref(l);
 }else close(fd);
 const char elf[]="\177ELF-inert-not-executable";assert(g_file_set_contents(path,elf,sizeof elf-1,NULL));assert(!chmod(path,0700));char*eh=g_compute_checksum_for_data(G_CHECKSUM_SHA256,(const guchar*)elf,sizeof elf-1);int ex=update_executable_fd(path,eh);assert(ex>=0);assert(update_executable_verify_fd(ex,eh)==0);int modify=open(path,O_WRONLY|O_CLOEXEC);assert(modify>=0&&pwrite(modify,"X",1,4)==1);close(modify);assert(update_executable_verify_fd(ex,eh)<0);close(ex);assert(update_executable_fd(sym,eh)==-1&&update_executable_fd(path,hash)==-1);assert(!chmod(path,0600)&&update_executable_fd(path,eh)==-1);g_free(eh);
 char*self=NULL;gsize size=0;assert(g_file_get_contents("/proc/self/exe",&self,&size,NULL));assert(g_file_set_contents(path,self,size,NULL)&&!chmod(path,0700));
 eh=g_compute_checksum_for_data(G_CHECKSUM_SHA256,(const guchar*)self,size);g_free(self);ex=update_executable_fd(path,eh);assert(ex>=0);g_free(eh);
 pid_t child=fork();assert(child>=0);if(!child){char pid[32];g_snprintf(pid,sizeof pid,"%ld",(long)getpid());char*args[]={path,"--restart-fixture",pid,NULL};fexecve(ex,args,environ);_exit(127);}
 close(ex);int status=0;assert(waitpid(child,&status,0)==child&&WIFEXITED(status)&&WEXITSTATUS(status)==42);puts("PASS: verified ELF descriptor replaces a synthetic child with the same PID");
 g_remove(sym);g_remove(path);g_rmdir(dir);g_free(sym);g_free(path);g_free(dir);g_free(hash);
 puts("PASS: verified, sealed inert helper remains unchanged even after source replacement; unverified and symlink copies rejected");
}
