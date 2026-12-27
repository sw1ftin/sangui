#define _GNU_SOURCE
#include "start_home_store.h"
#include <glib/gstdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>
#include <string.h>
#include <stdint.h>
static char *path_for(int history){return g_build_filename(history?g_get_user_state_dir():g_get_user_config_dir(),"sangui",history?"start-history.tsv":"start-home.ini",NULL);}
char *start_home_read(int history){
 char *path=path_for(history);int fd=open(path,O_RDONLY|O_CLOEXEC|O_NOFOLLOW|O_NONBLOCK);g_free(path);if(fd<0)return g_strdup("");
 struct stat st;size_t max=history?65536:4096;
 if(fstat(fd,&st)<0||!S_ISREG(st.st_mode)||st.st_uid!=getuid()||st.st_size<0||(uint64_t)st.st_size>max||(history&&(st.st_mode&077))){close(fd);return g_strdup("");}
 char *text=g_malloc(max+1);size_t pos=0;ssize_t n;
 while(pos<=max&&(n=read(fd,text+pos,max+1-pos))>0)pos+=(size_t)n;
 close(fd);if(pos>max||n<0||memchr(text,0,pos)||!g_utf8_validate(text,pos,NULL)){g_free(text);return g_strdup("");}
 text[pos]=0;return text;
}
int start_home_write(int history,const char *text,gsize length){
 if(!text||length>(history?65536:4096)||memchr(text,0,length)||!g_utf8_validate(text,length,NULL))return -1;
 char *path=path_for(history),*dir=g_path_get_dirname(path);int rc=-1;
 if(g_mkdir_with_parents(dir,0700)==0){
  struct stat st;if(lstat(dir,&st)==0&&S_ISDIR(st.st_mode)&&st.st_uid==getuid()&&(!history||!(st.st_mode&077))&&g_file_set_contents_full(path,text,length,G_FILE_SET_CONTENTS_CONSISTENT|G_FILE_SET_CONTENTS_DURABLE,0600,NULL))rc=0;
 }
 g_free(dir);g_free(path);return rc;
}
int start_home_clear(void){char *path=path_for(1);int rc=g_unlink(path);if(rc<0&&errno==ENOENT)rc=0;g_free(path);return rc;}
