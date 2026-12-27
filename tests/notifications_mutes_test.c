#define _POSIX_C_SOURCE 200809L
#include "notifications_bus.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <glib/gstdio.h>
static void key_for(const char *app,const char *id,char out[65]){
    GVariantBuilder b;g_variant_builder_init(&b,G_VARIANT_TYPE_VARDICT);
    if(id)g_variant_builder_add(&b,"{sv}","desktop-entry",g_variant_new_string(id));
    const char *actions[]={NULL};
    GVariant *v=g_variant_ref_sink(g_variant_new("(susss^as@a{sv}i)",app,0u,"/never/read","private","private",actions,g_variant_builder_end(&b),5000));
    NoticeWire w;assert(notice_wire_decode(v,":1.100",&w));g_variant_unref(v);
    assert(strlen(w.app_key)==64);memcpy(out,w.app_key,65);
}
int main(void){
    // Use a disposable config dir, never a real person's mute preferences.
    char temp[]="/tmp/sangui-mutes-test-XXXXXX";assert(mkdtemp(temp));assert(g_setenv("XDG_CONFIG_HOME",temp,TRUE));
    char a[65],b[65],c[65];key_for("One","org.test.Foo",a);key_for("Renamed","ORG.TEST.FOO",b);assert(!strcmp(a,b));
    key_for("One","../../secret",b);key_for("one",NULL,c);assert(!strcmp(b,c));assert(strcmp(a,b));
    uint8_t data[8320];assert(sangui_shm_notice_mutes_read(data,sizeof data)==0);
    uint8_t rule[65];memcpy(rule,a,64);rule[64]='\n';
    assert(sangui_shm_notice_mutes_write(rule,sizeof rule)==0);
    assert(sangui_shm_notice_mutes_read(data,sizeof data)==65&&!memcmp(data,rule,65));
    rule[0]='/';assert(sangui_shm_notice_mutes_write(rule,sizeof rule)==-1);
    assert(sangui_shm_notice_mutes_read(data,sizeof data)==65);
    assert(sangui_shm_notice_mutes_write(NULL,0)==0);
    assert(sangui_shm_notice_mutes_read(data,sizeof data)==0);
    char *file=g_build_filename(temp,"sangui","notification-mutes",NULL);
    char *dir=g_path_get_dirname(file);assert(!g_unlink(file));assert(!g_rmdir(dir));assert(!g_rmdir(temp));g_free(file);g_free(dir);
    puts("notification app identities and persistent mute records: ok");
}
