#define _POSIX_C_SOURCE 200809L
#include "semantic_icons.h"
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define ROLE_LIMIT 52
#define CACHE_LIMIT 96
#define MAX_PIXELS 96
#define PNG_LIMIT (256U * 1024U)
#define PNG_DIMENSION_LIMIT 512U
#define COUNT(a) (sizeof(a)/sizeof((a)[0]))

typedef struct {size_t offset,length;} MaskSpan;
typedef struct {const char *id;int role;MaskSpan span[6];} BuiltinIcon;
#include "semantic_icon_masks.inc"
_Static_assert(COUNT(roles)==ROLE_LIMIT,"role count");
typedef struct {int key,physical;uint64_t used;cairo_surface_t *mask;} CachedMask;
struct SemanticIcons {CachedMask cache[CACHE_LIMIT];cairo_surface_t *local[ROLE_LIMIT];uint64_t tick;};

static int role_index(const char *role){
    if(!role||strnlen(role,64)==64)return -1;
    for(size_t i=0;i<COUNT(roles);i++)if(!strcmp(role,roles[i]))return (int)i;
    return -1;
}
static int key_for(int role,const char *asset){
    if(asset&&strnlen(asset,64)<64){
        if(!strncmp(asset,"local:",6)&&!strcmp(asset+6,roles[role]))return (int)COUNT(builtin_icons)+role;
        for(size_t i=0;i<COUNT(builtin_icons);i++)if(builtin_icons[i].role==role&&!strcmp(builtin_icons[i].id,asset))return (int)i;
    }
    return defaults[role];
}
static int key_role(int key){return key<(int)COUNT(builtin_icons)?builtin_icons[key].role:key-(int)COUNT(builtin_icons);}
static int physical_size(int size,int scale){return size>=1&&size<=MAX_PIXELS&&scale>=1&&scale<=4&&size<=MAX_PIXELS/scale?size*scale:0;}
static bool surface_ok(cairo_surface_t *s){return s&&cairo_surface_status(s)==CAIRO_STATUS_SUCCESS;}
static void free_surface(cairo_surface_t *s){if(s)cairo_surface_destroy(s);}
static cairo_surface_t *resample(cairo_surface_t *in,int side){
    cairo_surface_t *out=cairo_image_surface_create(CAIRO_FORMAT_A8,side,side);
    if(!surface_ok(out)){free_surface(out);return NULL;}
    int w=cairo_image_surface_get_width(in),h=cairo_image_surface_get_height(in);
    double ratio=(double)side/(w>h?w:h);
    cairo_t *cr=cairo_create(out);
    cairo_translate(cr,(side-w*ratio)/2.,(side-h*ratio)/2.);
    cairo_scale(cr,ratio,ratio);
    cairo_set_source_surface(cr,in,0,0);
    cairo_pattern_set_filter(cairo_get_source(cr),CAIRO_FILTER_BEST);
    cairo_paint(cr);
    bool ok=cairo_status(cr)==CAIRO_STATUS_SUCCESS;cairo_destroy(cr);
    if(!ok){free_surface(out);return NULL;}
    return out;
}
static cairo_surface_t *builtin_mask(int key,int physical){
    size_t i=0;while(i+1<COUNT(physical_sizes)&&physical_sizes[i]<physical)i++;
    int side=physical_sizes[i];MaskSpan r=builtin_icons[key].span[i];
    if(r.offset>sizeof mask_data||r.length>sizeof mask_data-r.offset||r.length%2)return NULL;
    cairo_surface_t *s=cairo_image_surface_create(CAIRO_FORMAT_A8,side,side);
    if(!surface_ok(s)){free_surface(s);return NULL;}
    cairo_surface_flush(s);unsigned char *dst=cairo_image_surface_get_data(s);int stride=cairo_image_surface_get_stride(s);
    int at=0;for(size_t off=r.offset;off<r.offset+r.length;off+=2){
        int count=mask_data[off];unsigned char alpha=mask_data[off+1];
        if(count==0||count>side*side-at){free_surface(s);return NULL;}
        while(count--){dst[(at/side)*stride+at%side]=alpha;at++;}
    }
    if(at!=side*side){free_surface(s);return NULL;}
    cairo_surface_mark_dirty(s);
    if(side==physical)return s;
    cairo_surface_t *result=resample(s,physical);free_surface(s);return result;
}
static cairo_surface_t *prepare_mask(SemanticIcons *icons,int role,int key,int physical){
    cairo_surface_t *mask=NULL;
    if(key<(int)COUNT(builtin_icons))mask=builtin_mask(key,physical);
    else if(icons->local[role])mask=resample(icons->local[role],physical);
    if(!mask&&key!=defaults[role])mask=builtin_mask(defaults[role],physical);
    return mask;
}
static CachedMask *find_mask(SemanticIcons *icons,int key,int physical){
    for(int i=0;i<CACHE_LIMIT;i++)if(icons->cache[i].mask&&icons->cache[i].key==key&&icons->cache[i].physical==physical)return &icons->cache[i];
    return NULL;
}
static void invalidate_role(SemanticIcons *icons,int role){
    for(int i=0;i<CACHE_LIMIT;i++)if(icons->cache[i].mask&&key_role(icons->cache[i].key)==role){free_surface(icons->cache[i].mask);icons->cache[i].mask=NULL;}
}
SemanticIcons *semantic_icons_new(void){return calloc(1,sizeof(SemanticIcons));}
void semantic_icons_clear(SemanticIcons *icons){if(!icons)return;for(int i=0;i<CACHE_LIMIT;i++){free_surface(icons->cache[i].mask);icons->cache[i].mask=NULL;}icons->tick=0;}
void semantic_icons_free(SemanticIcons *icons){if(!icons)return;semantic_icons_clear(icons);for(int i=0;i<ROLE_LIMIT;i++)free_surface(icons->local[i]);free(icons);}
int semantic_icons_count(void){return ROLE_LIMIT;}
int semantic_icons_role_index(const char *role){return role_index(role);}
const char *semantic_icons_default_asset(const char *pack,const char *role){
    int r=role_index(role);if(r<0)return NULL;
    if(pack&&(!strcmp(pack,"tile")||!strcmp(pack,"gear"))){char id[64];snprintf(id,sizeof id,"%s:%s",pack,role);
        for(size_t i=0;i<COUNT(builtin_icons);i++)if(builtin_icons[i].role==r&&!strcmp(builtin_icons[i].id,id))return builtin_icons[i].id;
    }
    return builtin_icons[defaults[r]].id;
}
int semantic_icons_asset_valid(const char *role,const char *asset){
    int r=role_index(role);if(r<0||!asset||strnlen(asset,64)==64)return 0;
    if(!strncmp(asset,"local:",6)&&!strcmp(asset+6,role))return 1;
    for(size_t i=0;i<COUNT(builtin_icons);i++)if(builtin_icons[i].role==r&&!strcmp(builtin_icons[i].id,asset))return 1;
    return 0;
}
int semantic_icons_choice_count(const char *role){int r=role_index(role),n=0;if(r>=0)for(size_t i=0;i<COUNT(builtin_icons);i++)n+=builtin_icons[i].role==r;return n;}
const char *semantic_icons_choice(const char *role,int index){
    int r=role_index(role);if(r<0||index<0)return NULL;
    const char*first=semantic_icons_default_asset("rail",role);if(index==0)return first;
    const char*tile=semantic_icons_default_asset("tile",role),*gear=semantic_icons_default_asset("gear",role);
    if(index==1&&strcmp(tile,first))return tile;
    if(index==2&&strcmp(gear,first)&&strcmp(gear,tile))return gear;
    return NULL;
}
const char *semantic_icons_role(int index){return index>=0&&index<ROLE_LIMIT?roles[index]:NULL;}
int semantic_icons_has_local(const SemanticIcons *icons,const char *role){int r=role_index(role);return icons&&r>=0&&icons->local[r]!=NULL;}
int semantic_icons_cached(const SemanticIcons *icons){int n=0;if(icons)for(int i=0;i<CACHE_LIMIT;i++)n+=icons->cache[i].mask!=NULL;return n;}
int semantic_icons_prepare(SemanticIcons *icons,const char *role,const char *asset,int size,int scale){
    int r=role_index(role),physical=physical_size(size,scale);if(!icons||r<0||!physical)return 0;
    int key=key_for(r,asset);CachedMask *entry=find_mask(icons,key,physical);
    if(entry){entry->used=++icons->tick;return 1;}
    cairo_surface_t *mask=prepare_mask(icons,r,key,physical);if(!mask)return 0;
    int replace=0;for(int i=0;i<CACHE_LIMIT;i++){
        if(!icons->cache[i].mask){replace=i;break;}
        if(icons->cache[i].used<icons->cache[replace].used)replace=i;
    }
    free_surface(icons->cache[replace].mask);
    icons->cache[replace]=(CachedMask){key,physical,++icons->tick,mask};return 1;
}
int semantic_icons_draw(SemanticIcons *icons,cairo_t *cr,const char *role,const char *asset,double x,double y,int size,int scale,uint32_t rgb){
    int r=role_index(role),physical=physical_size(size,scale);if(!icons||!cr||r<0||!physical)return 0;
    CachedMask *m=find_mask(icons,key_for(r,asset),physical);if(!m)return 0;
    m->used=++icons->tick;
    cairo_save(cr);cairo_translate(cr,x,y);cairo_scale(cr,1./scale,1./scale);
    cairo_set_source_rgb(cr,((rgb>>16)&255)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.);
    cairo_mask_surface(cr,m->mask,0,0);cairo_restore(cr);return cairo_status(cr)==CAIRO_STATUS_SUCCESS;
}

/* No path scanning: open precisely the selected absolute path component by
 * component, with O_NOFOLLOW on every file or directory. */
static int open_selected(const char *path){
    if(!path||path[0]!='/'||strnlen(path,4096)>=4096)return -1;
    char copy[4096];strcpy(copy,path+1);char *component=copy;
    int dir=open("/",O_RDONLY|O_DIRECTORY|O_CLOEXEC);if(dir<0)return -1;
    for(;;){
        char *slash=strchr(component,'/');if(slash)*slash=0;
        if(!*component||!strcmp(component,".")||!strcmp(component,"..")||strlen(component)>255){close(dir);return -1;}
        int fd=openat(dir,component,O_RDONLY|O_CLOEXEC|O_NOFOLLOW|(slash?O_DIRECTORY:O_NONBLOCK));close(dir);
        if(fd<0||!slash)return fd;
        dir=fd;component=slash+1;
    }
}
static unsigned char *read_png_file(int fd,size_t *len){
    struct stat st;if(fd<0||fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_size<45||st.st_size>PNG_LIMIT)return NULL;
    size_t n=(size_t)st.st_size;unsigned char *bytes=malloc(n);if(!bytes)return NULL;
    size_t off=0;while(off<n){ssize_t got=read(fd,bytes+off,n-off);if(got<0&&errno==EINTR)continue;if(got<=0){free(bytes);return NULL;}off+=(size_t)got;}
    unsigned char extra;ssize_t got;do{got=read(fd,&extra,1);}while(got<0&&errno==EINTR);
    if(got!=0){free(bytes);return NULL;}
    *len=n;return bytes;
}
static uint32_t be32(const unsigned char *p){return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3];}
static bool png_layout(const unsigned char *b,size_t n){
    static const unsigned char signature[]={137,80,78,71,13,10,26,10};
    if(n<45||memcmp(b,signature,sizeof signature))return false;
    bool header=false,idat=false;unsigned chunks=0;size_t p=8;
    while(n-p>=12&&++chunks<=512){
        uint32_t len=be32(b+p);const unsigned char *t=b+p+4,*d=b+p+8;
        if((size_t)len>n-p-12)return false;
        if(!header){
            if(memcmp(t,"IHDR",4)||len!=13)return false;
            uint32_t w=be32(d),h=be32(d+4);
            if(!w||!h||w>PNG_DIMENSION_LIMIT||h>PNG_DIMENSION_LIMIT||d[10]||d[11]||d[12]>1)return false;
            header=true;
        }else if(!memcmp(t,"IDAT",4)){idat=true;}
        else if(!memcmp(t,"IEND",4)){return idat&&len==0&&p+12==n;}
        else if(idat){return false;}
        else if(!memcmp(t,"PLTE",4)){if(len<3||len>768||len%3)return false;}
        else if(!memcmp(t,"tRNS",4)){if(len>256)return false;}
        else if(!memcmp(t,"sRGB",4)){if(len!=1)return false;}
        else if(!memcmp(t,"gAMA",4)){if(len!=4)return false;}
        else if(!memcmp(t,"cHRM",4)){if(len!=32)return false;}
        else if(!memcmp(t,"pHYs",4)){if(len!=9)return false;}
        else if(!memcmp(t,"bKGD",4)){if(len>6)return false;}
        else if(!memcmp(t,"sBIT",4)){if(len>4)return false;}
        else return false; /* no text, ICC, other compressed ancillary data, APNG */
        p+=(size_t)len+12;
    }
    return false;
}
typedef struct {const unsigned char *data;size_t n,off;} PngReader;
static cairo_status_t png_read(void *data,unsigned char *dst,unsigned len){
    PngReader *r=data;if(len>r->n-r->off)return CAIRO_STATUS_READ_ERROR;
    memcpy(dst,r->data+r->off,len);r->off+=len;return CAIRO_STATUS_SUCCESS;
}
static cairo_surface_t *decode_png(const unsigned char *bytes,size_t n){
    if(!png_layout(bytes,n))return NULL;
    PngReader reader={bytes,n,0};cairo_surface_t *src=cairo_image_surface_create_from_png_stream(png_read,&reader);
    if(!surface_ok(src)){free_surface(src);return NULL;}
    /* Transparency is the entire icon; fully opaque/full-empty inputs are not masks. */
    if(cairo_image_surface_get_format(src)!=CAIRO_FORMAT_ARGB32){free_surface(src);return NULL;}
    cairo_surface_flush(src);unsigned char *data=cairo_image_surface_get_data(src);int w=cairo_image_surface_get_width(src),h=cairo_image_surface_get_height(src),stride=cairo_image_surface_get_stride(src);
    bool visible=false,transparent=false;
    for(int y=0;y<h;y++)for(int x=0;x<w;x++){uint32_t v;memcpy(&v,data+y*stride+x*4,4);visible|=(v>>24)!=0;transparent|=(v>>24)!=255;}
    cairo_surface_t *mask=visible&&transparent?resample(src,MAX_PIXELS):NULL;
    free_surface(src);return mask;
}
static bool secure_store(int fd){struct stat st;return fd>=0&&!fstat(fd,&st)&&S_ISDIR(st.st_mode)&&st.st_uid==getuid()&&!(st.st_mode&0077);}
static void slot_name(int role,char out[64]){snprintf(out,64,"%s.png",roles[role]);}
static bool persist_slot(int dir,int role,const unsigned char *data,size_t size){
    char name[64],tmp[96];slot_name(role,name);
    int fd=-1;for(int attempt=0;attempt<32;attempt++){
        snprintf(tmp,sizeof tmp,".%s.%ld.%d.tmp",name,(long)getpid(),attempt);
        fd=openat(dir,tmp,O_WRONLY|O_CREAT|O_EXCL|O_CLOEXEC|O_NOFOLLOW,0600);
        if(fd>=0)break;
        if(errno!=EEXIST)return false;
    }
    if(fd<0)return false;
    size_t off=0;bool ok=true;
    while(off<size){ssize_t n=write(fd,data+off,size-off);if(n<0&&errno==EINTR)continue;if(n<=0){ok=false;break;}off+=(size_t)n;}
    if(ok&&fsync(fd))ok=false;
    if(close(fd))ok=false;
    if(ok&&renameat(dir,tmp,dir,name))ok=false;
    if(!ok)unlinkat(dir,tmp,0);
    return ok;
}
static void set_local(SemanticIcons *icons,int role,cairo_surface_t *mask){free_surface(icons->local[role]);icons->local[role]=mask;invalidate_role(icons,role);}
int semantic_icons_import(SemanticIcons *icons,const char *role,const char *path,int store){
    int r=role_index(role);if(!icons||r<0||!secure_store(store))return 0;
    int fd=open_selected(path);if(fd<0)return 0;
    size_t n=0;unsigned char *data=read_png_file(fd,&n);close(fd);if(!data)return 0;
    cairo_surface_t *mask=decode_png(data,n);
    if(!mask||!persist_slot(store,r,data,n)){free_surface(mask);free(data);return 0;}
    free(data);set_local(icons,r,mask);return 1;
}
int semantic_icons_load_local(SemanticIcons *icons,const char *role,int store){
    int r=role_index(role);if(!icons||r<0||!secure_store(store))return 0;
    char name[64];slot_name(r,name);int fd=openat(store,name,O_RDONLY|O_NONBLOCK|O_NOFOLLOW|O_CLOEXEC);if(fd<0){set_local(icons,r,NULL);return 0;}
    size_t n=0;unsigned char *data=read_png_file(fd,&n);close(fd);
    cairo_surface_t *mask=data?decode_png(data,n):NULL;free(data);set_local(icons,r,mask);return mask!=NULL;
}
