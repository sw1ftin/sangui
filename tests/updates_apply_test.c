#include "../native/updates.c"
#include <assert.h>

int main(int argc,char **argv){
 if(argc==1){assert(!run_verified_helper(NULL));puts("PASS: unknown executable cannot invoke helper");return 0;}
 assert(argc==4);
 /* The real Check path classifies package ownership before enabling a local
    archive update. On Arch the initial synchronous result is conservative. */
 int initial=updates_kind();assert(initial==(access("/usr/bin/pacman",X_OK)==0?0:2));
 int verified=checked_kind();assert(verified==2);g_atomic_int_set(&cached_kind,verified);
 assert(updates_kind()==2&&run_verified_helper(NULL));
 struct staged_release bad={0};g_strlcpy(bad.path,argv[1],sizeof bad.path);g_strlcpy(bad.tag,"v0.0.2",sizeof bad.tag);
 g_strlcpy(bad.sha,"0000000000000000000000000000000000000000000000000000000000000000",sizeof bad.sha);
 g_strlcpy(bad.commit,argv[3],sizeof bad.commit);
 assert(!run_verified_helper(&bad)&&run_verified_helper(NULL));
 g_strlcpy(staged,argv[1],sizeof staged);g_strlcpy(staged_tag,"v0.0.2",sizeof staged_tag);
 g_strlcpy(staged_sha,argv[2],sizeof staged_sha);g_strlcpy(staged_commit,argv[3],sizeof staged_commit);
 status=UPDATE_STAGED;apply_ready=0;assert(!updates_apply());apply_ready=1;
 assert(sangui_shm_update_request(3,NULL,0)==1);
 for(int i=0;i<500&&updates_busy();i++)g_usleep(20000);
 assert(updates_status()==UPDATE_APPLIED);
 assert(!updates_apply());updates_check();assert(updates_status()==UPDATE_APPLIED);
 assert(!sangui_shm_update_request(4,NULL,0)&&!sangui_shm_update_restart_pending()); /* inert non-ELF fixture is never executed */
 puts("PASS: exact official local receipt, wrong digest refusal, explicit apply of inert fixture and no reapply/restart");
}
