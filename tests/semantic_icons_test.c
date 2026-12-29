#define _POSIX_C_SOURCE 200809L
#include "semantic_icons.h"
#include <assert.h>
#include <stdbool.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static uint32_t render(SemanticIcons *icons,const char *role,const char *asset,int size,int scale,uint32_t color){
    int px=size*scale;assert(semantic_icons_prepare(icons,role,asset,size,scale));
    cairo_surface_t *image=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,px,px);
    cairo_t *cr=cairo_create(image);cairo_scale(cr,scale,scale);
    assert(semantic_icons_draw(icons,cr,role,asset,0,0,size,scale,color));cairo_surface_flush(image);
    unsigned opaque=0;uint32_t hash=2166136261U;
    unsigned char *data=cairo_image_surface_get_data(image);int stride=cairo_image_surface_get_stride(image);
    for(int y=0;y<px;y++)for(int x=0;x<px;x++){
        uint32_t v;memcpy(&v,data+y*stride+x*4,4);unsigned alpha=v>>24;
        if(alpha)opaque++;
        if(alpha==255)assert((v&0xffffff)==color);
        hash=(hash^v)*16777619U;
    }
    assert(opaque>0&&opaque<(unsigned)(px*px));
    cairo_destroy(cr);cairo_surface_destroy(image);return hash;
}
static void make_png(const char *file,int size,int rect){
    cairo_surface_t *image=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,size,size);
    cairo_t *cr=cairo_create(image);cairo_set_source_rgba(cr,0,0,0,1);cairo_rectangle(cr,4,4,rect,rect);cairo_fill(cr);
    assert(cairo_surface_write_to_png(image,file)==CAIRO_STATUS_SUCCESS);cairo_destroy(cr);cairo_surface_destroy(image);
}
int main(void) {
    SemanticIcons *icons=semantic_icons_new();assert(icons);
    uint32_t rail=render(icons,"settings","rail:settings",16,1,0xeeeeee);
    assert(rail==render(icons,"settings","gear:lock",16,1,0xeeeeee)); // one rail fallback
    assert(rail==render(icons,"settings","local:settings",16,1,0xeeeeee));
    assert(rail!=render(icons,"settings","gear:settings",16,1,0xeeeeee));
    assert(!semantic_icons_prepare(icons,"unknown","rail:settings",16,1));
    assert(!semantic_icons_prepare(icons,"settings","rail:settings",1000,1));
    assert(semantic_icons_count()==64);
    assert(!strcmp(semantic_icons_role(52),"place-home")&&!strcmp(semantic_icons_role(54),"place-documents"));
    assert(!strcmp(semantic_icons_role(55),"weather-clear")&&!strcmp(semantic_icons_role(63),"weather-unknown"));
    char dir[]="/tmp/semantic-icons-XXXXXX";assert(mkdtemp(dir));
    int store=open(dir,O_DIRECTORY|O_RDONLY);assert(store>=0);
    char file[512];snprintf(file,sizeof file,"%s/source.png",dir);make_png(file,32,24);
    assert(!semantic_icons_has_local(icons,"settings"));
    assert(semantic_icons_import(icons,"settings",file,store));assert(semantic_icons_has_local(icons,"settings"));
    uint32_t local=render(icons,"settings","local:settings",16,1,0xeeeeee);assert(local!=rail);
    assert(semantic_icons_prepare(icons,"settings","local:settings",48,2));
    make_png(file,32,12);assert(semantic_icons_import(icons,"lock",file,store));
    assert(render(icons,"lock","local:lock",16,1,0xeeeeee)!=local);
    assert(render(icons,"settings","local:settings",16,1,0xeeeeee)==local);
    struct stat mode;assert(!fstatat(store,"settings.png",&mode,AT_SYMLINK_NOFOLLOW)&&!(mode.st_mode&0077));
    char bad[512];snprintf(bad,sizeof bad,"%s/bad.svg",dir);
    FILE *f=fopen(bad,"w");assert(f);fputs("<!DOCTYPE svg [<!ENTITY leak SYSTEM 'file:///etc/secret'>]><svg>&leak;</svg>",f);fclose(f);
    assert(!semantic_icons_import(icons,"settings",bad,store));
    f=fopen(bad,"w");assert(f);fputs("<svg xmlns='http://www.w3.org/2000/svg'><image href='https://invalid.example/x'/><script>alert(1)</script></svg>",f);fclose(f);
    assert(!semantic_icons_import(icons,"settings",bad,store));
    unlink(bad);assert(!symlink(file,bad));assert(!semantic_icons_import(icons,"settings",bad,store));
    unlink(bad);assert(!symlink(dir,bad));char sub[640];snprintf(sub,sizeof sub,"%s/source.png",bad);assert(!semantic_icons_import(icons,"settings",sub,store));
    unlink(bad);assert(!mkfifo(bad,0600));assert(!semantic_icons_import(icons,"settings",bad,store));unlink(bad);
    make_png(bad,513,10);assert(!semantic_icons_import(icons,"settings",bad,store));
    f=fopen(bad,"wb");assert(f);assert(!ftruncate(fileno(f),256*1024+1));fclose(f);assert(!semantic_icons_import(icons,"settings",bad,store));
    assert(!semantic_icons_import(icons,"fake",file,store));
    assert(render(icons,"settings","local:settings",16,1,0xeeeeee)==local);
    semantic_icons_free(icons);icons=semantic_icons_new();assert(semantic_icons_load_local(icons,"settings",store));
    assert(render(icons,"settings","local:settings",16,1,0xeeeeee)==local);
    assert(!unlinkat(store,"settings.png",0));assert(!symlinkat(file,store,"settings.png"));
    assert(!semantic_icons_load_local(icons,"settings",store));assert(!semantic_icons_has_local(icons,"settings"));assert(render(icons,"settings","local:settings",16,1,0xeeeeee)==rail);
    const int sizes[]={16,24,32,48};const uint32_t colors[]={0x202020,0xf0f0f0};
    const char *variants[]={"close","folder","lock","notifications","pin","power","search","settings","place-home","place-downloads","place-documents"};
    int rendered=0;
    for(int r=0;r<semantic_icons_count();r++){
        const char *role=semantic_icons_role(r);bool variant=false;
        for(unsigned v=0;v<sizeof variants/sizeof variants[0];v++)variant|=!strcmp(role,variants[v]);
        const char *packs[]={!strcmp(role,"settings")?"rail":"common","tile","gear"};
        for(int p=0;p<(variant?3:1);p++){
            char id[100];snprintf(id,sizeof id,"%s:%s",packs[p],role);
            for(unsigned s=0;s<sizeof sizes/sizeof sizes[0];s++)for(int scale=1;scale<=2;scale++)for(unsigned t=0;t<sizeof colors/sizeof colors[0];t++)render(icons,role,id,sizes[s],scale,colors[t]);
            rendered++;
        }
    }
    assert(rendered==86);assert(semantic_icons_cached(icons)<=96);
    semantic_icons_clear(icons);assert(semantic_icons_cached(icons)==0);
    cairo_surface_t *image=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,16,16);cairo_t *cr=cairo_create(image);
    assert(!semantic_icons_draw(icons,cr,"settings","rail:settings",0,0,16,1,0xffffff));assert(semantic_icons_cached(icons)==0);
    cairo_destroy(cr);cairo_surface_destroy(image);semantic_icons_free(icons);
    unlink(file);unlink(bad);unlinkat(store,"settings.png",0);unlinkat(store,"lock.png",0);close(store);assert(!rmdir(dir));
    puts("semantic icons: 86 assets, 16/24/32/48 at 1x/2x, light/dark, bounded cache, independent PNG slots and security rejection passed");
}
