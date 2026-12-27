#define _POSIX_C_SOURCE 200809L
#include "semantic_icons_live.h"
#include <assert.h>
#include <glib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
static uint32_t render(const char *role,int scale){
 semantic_live_prepare(scale);cairo_surface_t *image=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,24*scale,24*scale);cairo_t*cr=cairo_create(image);cairo_scale(cr,scale,scale);
 assert(semantic_live_draw(cr,role,0,0,24,0xe36159));cairo_surface_flush(image);unsigned char *p=cairo_image_surface_get_data(image);int n=cairo_image_surface_get_stride(image)*24*scale;uint32_t hash=2166136261U;for(int i=0;i<n;i++)hash=(hash^p[i])*16777619U;cairo_destroy(cr);cairo_surface_destroy(image);return hash;
}
int main(void){
 char tmp[]="/tmp/sangui-live-icons-XXXXXX";assert(mkdtemp(tmp));semantic_live_load(tmp);assert(!strcmp(semantic_live_pack(),"rail"));uint32_t rail=render("settings",1);
 assert(semantic_live_set_pack("tile"));uint32_t tile=render("settings",1);assert(tile!=rail);
 assert(semantic_live_set_role("settings","gear:settings"));uint32_t gear=render("settings",1);assert(gear!=rail&&gear!=tile);
 assert(semantic_live_set_pack("rail"));assert(render("settings",1)==gear);
 assert(!semantic_live_set_role("lock","gear:settings"));assert(!semantic_live_set_role("lock","/tmp/file.svg"));
 assert(semantic_live_reset("settings"));assert(render("settings",1)==rail);
 char png[512];snprintf(png,sizeof png,"%s/source.png",tmp);cairo_surface_t*im=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,32,32);cairo_t*cr=cairo_create(im);cairo_rectangle(cr,4,4,20,20);cairo_fill(cr);assert(cairo_surface_write_to_png(im,png)==CAIRO_STATUS_SUCCESS);cairo_destroy(cr);cairo_surface_destroy(im);
 assert(semantic_live_import("settings",png));assert(!strcmp(semantic_live_override("settings"),"local:settings"));uint32_t local=render("settings",1);assert(local!=rail);
 assert(semantic_live_set_pack("tile"));assert(render("settings",1)==local);assert(semantic_live_set_role("search","gear:search"));
 semantic_live_close();semantic_live_load(tmp);assert(!strcmp(semantic_live_pack(),"tile"));assert(render("settings",1)==local);assert(!strcmp(semantic_live_override("search"),"gear:search"));assert(render("settings",2)!=0);
 char slot[512];snprintf(slot,sizeof slot,"%s/semantic-icon-assets/settings.png",tmp);unlink(slot);semantic_live_close();semantic_live_load(tmp);assert(render("settings",1)==tile);assert(!strcmp(semantic_live_override("settings"),"local:settings"));
 assert(semantic_live_reset_all());assert(render("settings",1)==tile);assert(!*semantic_live_override("search"));semantic_live_close();
 unlink(png);snprintf(slot,sizeof slot,"%s/semantic-icons.tsv",tmp);unlink(slot);snprintf(slot,sizeof slot,"%s/semantic-icon-assets",tmp);rmdir(slot);rmdir(tmp);puts("semantic live icons: actual configured masks, per-role override/reset/import, preset preservation and persisted reload passed");
}
