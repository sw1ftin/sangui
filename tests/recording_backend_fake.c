#define _GNU_SOURCE
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static volatile sig_atomic_t stopped;
static void done(int sig){(void)sig;stopped=1;}
int main(int argc,char**argv){
 signal(SIGINT,getenv("RECORDER_FIXTURE_STUCK")?SIG_IGN:done);
 const char*out=NULL;
 for(int i=1;i<argc;i++)if(!strncmp(argv[i],"--file=",7))out=argv[i]+7;
 if(!out)return 2;
 FILE*f=fopen(out,"w");if(!f)return 3;
 for(int i=1;i<argc;i++)fprintf(f,"%s\n",argv[i]);
 if(fflush(f)||fclose(f))return 4;
 if(getenv("RECORDER_FIXTURE_FAIL"))return 7;
 while(!stopped)usleep(10000);
 return 0;
}
