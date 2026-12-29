#include "../native/media_widget.h"
#include <assert.h>
#include <string.h>
int main(void) {
    GVariantBuilder d,m,a;
    g_variant_builder_init(&d,G_VARIANT_TYPE("a{sv}"));
    g_variant_builder_init(&m,G_VARIANT_TYPE("a{sv}"));
    g_variant_builder_init(&a,G_VARIANT_TYPE("as"));
    g_variant_builder_add(&a,"s","Artist");
    g_variant_builder_add(&m,"{sv}","xesam:artist",g_variant_builder_end(&a));
    g_variant_builder_add(&m,"{sv}","xesam:title",g_variant_new_string("Local\nTrack"));
    g_variant_builder_add(&m,"{sv}","mpris:artUrl",g_variant_new_string("https://example.invalid/art"));
    g_variant_builder_add(&d,"{sv}","Metadata",g_variant_builder_end(&m));
    g_variant_builder_add(&d,"{sv}","PlaybackStatus",g_variant_new_string("Playing"));
    g_variant_builder_add(&d,"{sv}","CanControl",g_variant_new_boolean(TRUE));
    g_variant_builder_add(&d,"{sv}","CanPause",g_variant_new_boolean(TRUE));
    g_variant_builder_add(&d,"{sv}","CanGoNext",g_variant_new_boolean(FALSE));
    GVariant *props=g_variant_ref_sink(g_variant_builder_end(&d));
    struct MediaSnapshot s;media_snapshot(props,&s);
    assert(!strcmp(s.title,"Local Track")&&!strcmp(s.artist,"Artist"));
    assert(s.status==2&&s.can_toggle&&!s.can_next&&!s.can_previous&&!s.art_uri[0]);
    g_variant_unref(props);
    media_snapshot(NULL,&s);assert(!s.status&&!s.title[0]&&!s.can_toggle);
    return 0;
}
