#define _GNU_SOURCE
#include "../native/start_home_store.h"
#include <assert.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
int main(void){
 char tmp[]="/tmp/sangui-start-store-XXXXXX";assert(mkdtemp(tmp));
 assert(!setenv("XDG_CONFIG_HOME",tmp,1));assert(!setenv("XDG_STATE_HOME",tmp,1));
 char*config=start_home_read(0);assert(config&&!*config);g_free(config);
 const char*c="sections=apps,places\nhistory=off\n";assert(!start_home_write(0,c,strlen(c)));
 config=start_home_read(0);assert(!strcmp(c,config));g_free(config);
 const char*h="Fixture.desktop\t1\n";assert(!start_home_write(1,h,strlen(h)));
 char *path=g_build_filename(tmp,"sangui","start-history.tsv",NULL);struct stat st;assert(!stat(path,&st)&&!(st.st_mode&077));
 assert(!start_home_clear());assert(access(path,F_OK)<0);assert(!symlink("/etc/hosts",path));
 char*history=start_home_read(1);assert(history&&!*history);g_free(history);assert(!start_home_clear());
 g_free(path);return 0;
}
