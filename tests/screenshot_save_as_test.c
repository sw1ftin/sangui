/* Compile from repo root:
 * sh tests/build_blood_test_abi.sh /tmp/sangui-chooser-policy.a "$PWD/src/chooser/chooser_policy.blood" "$PWD/src/chooser/chooser_paint.blood"
 * cc -O2 -ffunction-sections -Wl,--gc-sections tests/screenshot_save_as_test.c \
 *    native/screenshot.c native/file_chooser.c native/file_picker.c native/ui.c native/typeface.c /tmp/sangui-chooser-policy.a \
 *    $(pkg-config --cflags --libs cairo gio-2.0 freetype2 fontconfig) -lm -pthread -ldl -o /tmp/save-as-test
 * /tmp/save-as-test
 * Uses only a temporary synthetic PNG and native picker.
 */
#define _GNU_SOURCE
#include "../native/screenshot.h"
#include "../native/file_chooser.h"
#include <assert.h>
#include <glib/gstdio.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>
static void pixel_check(const char*p,int w,int h){
    cairo_surface_t*s=cairo_image_surface_create_from_png(p);
    assert(cairo_surface_status(s)==CAIRO_STATUS_SUCCESS);
    assert(cairo_image_surface_get_width(s)==w&&cairo_image_surface_get_height(s)==h);
    cairo_surface_flush(s);uint32_t*row=(uint32_t*)cairo_image_surface_get_data(s);
    assert((row[0]&0xffffff)==0x204060);assert((row[5]&0xffffff)==0);
    cairo_surface_destroy(s);
}
int main(void){
    char dir[]="/tmp/sangui-save-as-XXXXXX";assert(mkdtemp(dir));
    char *cancel=g_build_filename(dir,"cancel.png",NULL);
    FileChooser *c=file_chooser_begin_native(FILE_CHOOSE_SAVE_PNG,cancel,"Save screenshot as","");
    assert(c&&file_chooser_state(c)==FILE_CHOOSE_PENDING);
    file_chooser_cancel(c);
    assert(file_chooser_state(c)==FILE_CHOOSE_CANCELLED&&!file_chooser_path(c));
    file_chooser_native_input(c,FILE_PICK_OPEN,NULL);
    assert(file_chooser_state(c)==FILE_CHOOSE_CANCELLED&&!g_file_test(cancel,G_FILE_TEST_EXISTS));
    file_chooser_free(c);g_free(cancel);
    char*stale=g_build_filename(dir,"stale.png",NULL);
    c=file_chooser_begin_native(FILE_CHOOSE_SAVE_PNG,stale,"Save screenshot as","");
    assert(c&&file_chooser_native_input(c,FILE_PICK_OPEN,NULL));
    assert(file_chooser_state(c)==FILE_CHOOSE_SELECTED);
    file_chooser_free(c); /* editor closed before consuming the result */
    assert(!g_file_test(stale,G_FILE_TEST_EXISTS));g_free(stale);
    for(int scale=1;scale<=2;scale++){
        char*name=g_strdup_printf("shot-%d.png",scale);char*path=g_build_filename(dir,name,NULL);g_free(name);
        c=file_chooser_begin_native(FILE_CHOOSE_SAVE_PNG,path,"Save screenshot as","");
        assert(c&&file_chooser_native_input(c,FILE_PICK_OPEN,NULL));
        assert(file_chooser_state(c)==FILE_CHOOSE_SELECTED&&!strcmp(file_chooser_path(c),path));
        /* The picker only chooses a path. No file exists until the consumer saves. */
        assert(!g_file_test(path,G_FILE_TEST_EXISTS));
        cairo_surface_t*s=cairo_image_surface_create(CAIRO_FORMAT_RGB24,1920*scale,1080*scale);
        cairo_t*cr=cairo_create(s);cairo_set_source_rgb(cr,32/255.,64/255.,96/255.);cairo_paint(cr);
        cairo_set_source_rgb(cr,0,0,0);cairo_rectangle(cr,4,0,8,8);cairo_fill(cr);cairo_destroy(cr);
        assert(screenshot_save_as(s,file_chooser_path(c))==0);
        pixel_check(path,1920*scale,1080*scale);
        /* Second save cannot replace any original pixels. */
        cr=cairo_create(s);cairo_set_source_rgb(cr,1,1,1);cairo_paint(cr);cairo_destroy(cr);
        assert(screenshot_save_as(s,path)==3);pixel_check(path,1920*scale,1080*scale);
        char*link=g_build_filename(dir,"link.png",NULL);assert(symlink(path,link)==0);
        assert(screenshot_save_as(s,link)==3);pixel_check(path,1920*scale,1080*scale);
        assert(screenshot_save_as(s,"relative.png")==2);
        char*bad=g_build_filename(dir,"bad.jpg",NULL);
        assert(screenshot_save_as(s,bad)==2&&!g_file_test(bad,G_FILE_TEST_EXISTS));g_free(bad);
        cairo_surface_destroy(s);file_chooser_free(c);
        assert(unlink(link)==0&&unlink(path)==0);g_free(link);g_free(path);
    }
    assert(rmdir(dir)==0);
    puts("PASS: native Save As selects without writing; cancel/stale ignored; 1x/2x PNG exact, no overwrite or symlink follow");
}
