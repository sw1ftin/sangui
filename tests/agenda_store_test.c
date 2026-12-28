#define _GNU_SOURCE
#include "../native/agenda_store.h"
#include <assert.h>
#include <glib/gstdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <fcntl.h>
#include <unistd.h>
int main(void){
 char tmp[]="/tmp/sangui-agenda-XXXXXX";assert(mkdtemp(tmp));assert(!setenv("XDG_STATE_HOME",tmp,1));
 uint8_t out[65536];const char*a="agenda-v1\t1\n",*b="agenda-v1\t2\n1\t2\t2026\t12\t28\t-1\t0\tTask\n";
 assert(agenda_store_read(out,sizeof out)==0);
 assert(agenda_store_save(NULL,0,(const uint8_t*)a,strlen(a))==0);
 assert(agenda_store_read(out,sizeof out)==(int)strlen(a)&&!memcmp(out,a,strlen(a)));
 char*path=g_build_filename(tmp,"sangui","agenda.tsv",NULL);struct stat st;assert(!lstat(path,&st)&&S_ISREG(st.st_mode)&&!(st.st_mode&077));
 assert(agenda_store_save(NULL,0,(const uint8_t*)b,strlen(b))==-1); /* stale missing snapshot */
 assert(agenda_store_save((const uint8_t*)a,strlen(a),(const uint8_t*)b,strlen(b))==0);
 assert(agenda_store_read(out,sizeof out)==(int)strlen(b)&&!memcmp(out,b,strlen(b)));
 char*lock_path=g_build_filename(tmp,"sangui","agenda.lock",NULL);int lock=open(lock_path,O_RDWR|O_CREAT|O_CLOEXEC,0600);assert(lock>=0&&!flock(lock,LOCK_EX|LOCK_NB));
 assert(agenda_store_save((const uint8_t*)b,strlen(b),(const uint8_t*)a,strlen(a))==-1); /* competing writer owns advisory lock */
 assert(agenda_store_read(out,sizeof out)==(int)strlen(b)&&!memcmp(out,b,strlen(b)));
 assert(!flock(lock,LOCK_UN)&&!close(lock));
 assert(agenda_store_save((const uint8_t*)a,strlen(a),(const uint8_t*)a,strlen(a))==-1); /* stale contents */
 assert(agenda_store_read(out,sizeof out)==(int)strlen(b)&&!memcmp(out,b,strlen(b)));
 assert(agenda_store_save((const uint8_t*)b,strlen(b),(const uint8_t*)"bad\0text",8)==-1);
 uint8_t bad[]={0xff,0x0a};assert(agenda_store_save((const uint8_t*)b,strlen(b),bad,sizeof bad)==-1);
 assert(agenda_store_read(out,4)==-1);
 assert(!chmod(path,0644));assert(agenda_store_read(out,sizeof out)==-1);
 assert(agenda_store_save((const uint8_t*)b,strlen(b),(const uint8_t*)a,strlen(a))==-1);assert(!chmod(path,0600));
 assert(!unlink(path));char*unrelated=g_build_filename(tmp,"preserved",NULL);assert(g_file_set_contents(unrelated,"original",-1,NULL));assert(!symlink(unrelated,path));
 assert(agenda_store_read(out,sizeof out)==-1);assert(agenda_store_save(NULL,0,(const uint8_t*)a,strlen(a))==-1);
 char*content=NULL;assert(g_file_get_contents(unrelated,&content,NULL,NULL)&&!strcmp(content,"original"));g_free(content);
 assert(!unlink(path));assert(!unlink(unrelated));assert(!unlink(lock_path));g_free(lock_path);g_free(unrelated);g_free(path);char*dir=g_build_filename(tmp,"sangui",NULL);assert(!rmdir(dir));g_free(dir);assert(!rmdir(tmp));
 g_print("PASS: agenda local private atomic storage, stale snapshot, malformed UTF-8, permissions and symlink rejection\n");
}
