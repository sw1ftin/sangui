#include "../native/google_calendar_config.h"
#include <assert.h>
#include <string.h>
static int saves,fail;
static int save(void *context){assert(context);saves++;return fail?-1:0;}
int main(void){
 GKeyFile*k=g_key_file_new();GoogleCalendarConfig c={0},read={0};
 assert(!google_calendar_config_read(k,&read)&&!read.enabled&&!read.connected&&!read.connection[0]);
 c.enabled=TRUE;c.scopes=3;strcpy(c.connection,"00112233445566778899aabbccddeeff");
 assert(!google_calendar_config_apply(k,&c,save,k)&&saves==1);assert(!google_calendar_config_read(k,&read)&&read.enabled&&!read.connected&&read.scopes==3);
 c.connected=TRUE;strcpy(c.calendar,"fixture-calendar");strcpy(c.tasks,"fixture-task-list");
 assert(!google_calendar_config_apply(k,&c,save,k)&&saves==2);assert(!google_calendar_config_read(k,&read)&&read.connected&&!strcmp(read.calendar,c.calendar));
 fail=1;c.enabled=FALSE;assert(google_calendar_config_apply(k,&c,save,k)==-1);assert(!google_calendar_config_read(k,&read)&&read.enabled);
 c.scopes=4;assert(google_calendar_config_apply(k,&c,save,k)==-1&&saves==3);c.scopes=3;strcpy(c.connection,"bad");assert(google_calendar_config_apply(k,&c,save,k)==-1&&saves==3);
 g_key_file_set_integer(k,"google-calendar","scopes",8);assert(google_calendar_config_read(k,&read)==-1&&!read.enabled&&!read.connected);
 g_key_file_unref(k);g_print("PASS: explicit opt-in provider metadata, bounded explicit read/write scopes and rollback without secrets\n");
}
