#include "../native/settings_groups.h"
#include "../native/config.h"
#include <assert.h>
#include <glib/gstdio.h>
#include <string.h>
#include <unistd.h>
int main(void){
    assert(settings_group_count()==8);assert(SG_DISPLAY_GROUP==6&&SG_DEVICES_GROUP==7&&SG_NIGHT==28);assert(settings_group_for_page(SG_NIGHT)==SG_DEVICES_GROUP&&settings_group_for_page(SG_PHYSICAL_DISPLAYS)==SG_DISPLAY_GROUP);assert(settings_search_page(104)==SG_INPUT&&settings_search_page(105)==SG_PHYSICAL_DISPLAYS&&settings_search_page(106)==SG_AUTOSTART&&settings_search_page(107)==SG_DEFAULT_APPS&&settings_search_page(108)==SG_NIGHT);
    assert(settings_group_for_page(10)==0);
    assert(settings_group_for_page(0)==2);
    assert(settings_group_for_page(17)==1);
    assert(settings_group_for_page(5)==5);
    assert(settings_group_for_page(9)==4);
    for(int i=0;i<settings_group_count();i++)assert(settings_group_first_page(i)>=0);
    char *dir=g_dir_make_tmp("sangui-profile-XXXXXX",NULL);assert(dir);g_setenv("XDG_CONFIG_HOME",dir,TRUE);
    cfg_load();char*name=cfg_profile_name();assert(name&&!*name);g_free(name);
    char*avatar=cfg_profile_avatar();assert(avatar&&!*avatar);g_free(avatar);assert(!cfg_profile_greeting());
    assert(cfg_set_profile_name("Яша")==0);assert(cfg_set_profile_greeting(1)==0);
    assert(cfg_set_profile_name("line\nbreak")==-1);
    assert(cfg_set_profile_avatar("https://example.com/avatar.png")==-1);
    assert(cfg_set_profile_avatar("relative.png")==-1);
    char *file=g_build_filename(dir,"avatar.svg",NULL);
    assert(g_file_set_contents(file,"<svg/>",-1,NULL));assert(cfg_set_profile_avatar(file)==-1);g_remove(file);g_free(file);
    char *png=g_build_filename(dir,"avatar.png",NULL);gsize len=0;
    guchar *data=g_base64_decode("iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAQAAAC1HAwCAAAAC0lEQVR42mP8/x8AAwMCAO+jRKoAAAAASUVORK5CYII=",&len);
    assert(g_file_set_contents(png,(const char*)data,len,NULL));g_free(data);assert(cfg_set_profile_avatar(png)==0);
    cfg_close();cfg_load();name=cfg_profile_name();assert(!strcmp(name,"Яша"));g_free(name);
    avatar=cfg_profile_avatar();assert(!strcmp(avatar,png));g_free(avatar);assert(cfg_profile_greeting());
    g_remove(png);avatar=cfg_profile_avatar();assert(!*avatar);g_free(avatar);g_free(png);
    assert(cfg_set_profile_name("")==0&&cfg_set_profile_avatar("")==0&&cfg_set_profile_greeting(0)==0);
    cfg_close();char*file2=g_build_filename(dir,"sangui","config.ini",NULL);g_remove(file2);g_free(file2);
    char*sub=g_build_filename(dir,"sangui",NULL);g_rmdir(sub);g_free(sub);g_rmdir(dir);g_free(dir);
    return 0;
}
