#define _GNU_SOURCE
#include "../native/games_export.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
static void put(const char *p,const char *s){FILE*f=fopen(p,"w");assert(f);assert(fputs(s,f)>=0);assert(!fclose(f));}
static void read_exact(const char *p,const char *expected){char b[1024]={0};FILE*f=fopen(p,"r");assert(f);assert(fread(b,1,sizeof b-1,f)==strlen(expected));assert(!fclose(f));assert(!strcmp(b,expected));}
int main(void){
 char base[]="/tmp/sangui-games-XXXXXX";assert(mkdtemp(base));char root[512],dir[512],p[512],outside[512];
 snprintf(root,sizeof root,"%s/sangui",base);snprintf(dir,sizeof dir,"%s/sangui/generated",base);snprintf(p,sizeof p,"%s/sangui/generated/games.lua",base);snprintf(outside,sizeof outside,"%s/outside",base);
 assert(games_export_status(root)==GAMES_ABSENT&&access(root,F_OK));
 assert(games_export_write(root,GAMES_ABSENT,1)==0);
 const char *on="-- Sangui games v1\nhl.window_rule({match={content=\"game\",fullscreen=true,focus=true},confine_pointer=true})\n";
 read_exact(p,on);assert(games_export_status(root)==GAMES_ENABLED);
 assert(games_export_write(root,GAMES_ABSENT,0)<0);read_exact(p,on);
 assert(!games_export_write(root,GAMES_ENABLED,0));read_exact(p,"-- Sangui games v1\n");assert(games_export_status(root)==GAMES_DISABLED);
 assert(games_export_write(root,GAMES_ENABLED,1)<0);assert(!games_export_write(root,GAMES_DISABLED,1));read_exact(p,on);
 put(p,"-- Sangui games v1\n-- custom code\n");assert(games_export_status(root)==GAMES_UNMANAGED&&games_export_write(root,GAMES_ENABLED,0)<0);read_exact(p,"-- Sangui games v1\n-- custom code\n");
 assert(!unlink(p));put(outside,"outside\n");assert(!symlink(outside,p));assert(games_export_status(root)==GAMES_UNMANAGED&&games_export_write(root,GAMES_ABSENT,1)<0);read_exact(outside,"outside\n");
 assert(!unlink(p));assert(!link(outside,p));assert(games_export_status(root)==GAMES_UNMANAGED&&games_export_write(root,GAMES_ABSENT,1)<0);assert(!unlink(p));
 assert(!games_export_write(root,GAMES_ABSENT,1));assert(!chmod(p,0666));assert(games_export_status(root)==GAMES_UNMANAGED&&games_export_write(root,GAMES_ENABLED,0)<0);
 assert(!unlink(p));assert(!rmdir(dir));assert(!symlink(base,dir));assert(games_export_status(root)==GAMES_UNMANAGED&&games_export_write(root,GAMES_ABSENT,1)<0);
 assert(!unlink(dir));assert(!rmdir(root));assert(!unlink(outside));assert(!rmdir(base));return 0;
}
