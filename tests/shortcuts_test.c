#include "../native/shortcuts.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void){
 ShortcutSnapshot*s=calloc(1,sizeof *s);assert(s);
 const char*input="[{"
 "\"modmask\":64,\"key\":\"Return\",\"keycode\":-1,\"description\":\"Open terminal\",\"dispatcher\":\"exec\",\"arg\":\"SECRET=do-not-show\",\"submap\":\"reset\",\"release\":true},"
 "{\"modmask\":5,\"key\":\"\",\"keycode\":42,\"dispatcher\":\"workspace\",\"arg\":\"3\",\"submap\":\"resize\",\"repeat\":true},"
 "{\"modmask\":0,\"key\":\"Q\",\"dispatcher\":\"__lua\",\"arg\":\"999-secret\",\"locked\":true},"
 "{\"modmask\":0,\"key\":\"\",\"keycode\":-1,\"catch_all\":true,\"dispatcher\":\"submap\",\"description\":\"Bad\\ncontrol\\u202eX\"},"
 "{\"modmask\":0,\"key\":\"X\",\"dispatcher\":\"workspace\",\"arg\":\"4; injected\"},"
 "{\"modmask\":\"bad\",\"key\":\"Q\",\"dispatcher\":\"exec\"},null]";
 assert(shortcuts_parse(input,strlen(input),s)==0);
 assert(s->count==5&&s->omitted==2);
 assert(s->records[0].mask==64&&!strcmp(s->records[0].key,"Return")&&!strcmp(s->records[0].description,"Open terminal"));
 assert(!strcmp(s->records[0].dispatcher,"exec")&&!*s->records[0].safe_arg&&(s->records[0].flags&SHORTCUT_RELEASE));
 assert(s->records[1].keycode==42&&!strcmp(s->records[1].safe_arg,"3")&&!strcmp(s->records[1].submap,"resize")&&(s->records[1].flags&SHORTCUT_REPEAT));
 assert(!*s->records[2].safe_arg&&(s->records[2].flags&SHORTCUT_LOCKED));
 assert(s->records[3].flags&SHORTCUT_CATCH_ALL);
 assert(!strchr(s->records[3].description,'\n')&&!strstr(s->records[3].description,"\xe2\x80\xae"));
 assert(!*s->records[4].safe_arg);
 assert(shortcuts_parse("[broken",7,s)<0&&s->count==0);
 assert(shortcuts_parse("[] trailing",11,s)<0&&s->count==0);
 assert(shortcuts_parse("{}",2,s)<0&&s->count==0);
 assert(shortcuts_parse("[]",2,s)==0&&s->count==0);
 assert(shortcuts_parse("[]",SHORTCUT_MAX_REPLY+1,s)<0);
 const char*row="{\"modmask\":0,\"key\":\"Q\",\"dispatcher\":\"exec\",\"arg\":\"private\",\"repeat\":false}";
 size_t stride=strlen(row)+1,total=(SHORTCUT_MAX_COUNT+5)*stride+2;
 char*large=malloc(total+1);assert(large);size_t pos=0;large[pos++]='[';
 for(int i=0;i<SHORTCUT_MAX_COUNT+5;i++){
   if(i)large[pos++]=',';
   memcpy(large+pos,row,stride-1);pos+=stride-1;
 }
 large[pos++]=']';large[pos]=0;
 assert(shortcuts_parse(large,pos,s)==0&&s->count==SHORTCUT_MAX_COUNT&&s->truncated);
 assert(!*s->records[SHORTCUT_MAX_COUNT-1].safe_arg);free(large);
 free(s);puts("PASS: bounded read-only shortcut metadata parser, malformed JSON, command redaction, flags and safe arguments");
}
