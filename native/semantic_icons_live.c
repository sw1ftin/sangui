#define _POSIX_C_SOURCE 200809L
#include "semantic_icons_live.h"
#include <errno.h>
#include <fcntl.h>
#include <glib.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#define ROLE_LIMIT SEMANTIC_ROLE_LIMIT
#define CONFIG_LIMIT 8192
#define BASE_SIZE 24
static char *root_dir;
static char pack[8]="rail",overrides[ROLE_LIMIT][64];
static SemanticIcons *contexts[4],*previews[4];
static const char *resolved[4][ROLE_LIMIT];
static int active_scale=1;
static bool valid_pack(const char *p){return p&&(!strcmp(p,"rail")||!strcmp(p,"tile")||!strcmp(p,"gear"));}
static void invalidate(void){for(int i=0;i<4;i++){semantic_icons_free(contexts[i]);contexts[i]=NULL;memset(resolved[i],0,sizeof resolved[i]);}}
void semantic_live_close(void){invalidate();for(int i=0;i<4;i++){semantic_icons_free(previews[i]);previews[i]=NULL;}g_clear_pointer(&root_dir,g_free);memset(overrides,0,sizeof overrides);strcpy(pack,"rail");active_scale=1;}
static int root_fd(bool create){
    if(!root_dir)return -1;
    if(create&&g_mkdir_with_parents(root_dir,0700)<0)return -1;
    int fd=open(root_dir,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);if(fd<0)return -1;
    struct stat st;if(fstat(fd,&st)||st.st_uid!=getuid()||!S_ISDIR(st.st_mode)||(st.st_mode&0022)){close(fd);return -1;}
    return fd;
}
static int store_fd(bool create){
    int root=root_fd(create);if(root<0)return -1;
    if(create&&mkdirat(root,"semantic-icon-assets",0700)<0&&errno!=EEXIST){close(root);return -1;}
    int fd=openat(root,"semantic-icon-assets",O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);close(root);if(fd<0)return -1;
    struct stat st;if(fstat(fd,&st)||st.st_uid!=getuid()||!S_ISDIR(st.st_mode)||(st.st_mode&0077)){close(fd);return -1;}return fd;
}
static char *read_config(void){
    int root=root_fd(false);if(root<0)return NULL;int fd=openat(root,"semantic-icons.tsv",O_RDONLY|O_NONBLOCK|O_NOFOLLOW|O_CLOEXEC);close(root);if(fd<0)return NULL;
    struct stat st;if(fstat(fd,&st)||st.st_uid!=getuid()||!S_ISREG(st.st_mode)||st.st_size<=0||st.st_size>CONFIG_LIMIT){close(fd);return NULL;}
    size_t n=(size_t)st.st_size,off=0;char *data=g_malloc(n+1);while(off<n){ssize_t got=read(fd,data+off,n-off);if(got<0&&errno==EINTR)continue;if(got<=0){g_free(data);close(fd);return NULL;}off+=(size_t)got;}
    char extra;ssize_t got;do{got=read(fd,&extra,1);}while(got<0&&errno==EINTR);close(fd);
    if(got!=0||memchr(data,0,n)||!g_utf8_validate(data,n,NULL)){g_free(data);return NULL;}data[n]=0;return data;
}
void semantic_live_load(const char *root){
    semantic_live_close();root_dir=root?g_strdup(root):g_build_filename(g_get_user_config_dir(),"sangui",NULL);
    char *data=read_config();if(!data)return;
    gchar **lines=g_strsplit(data,"\n",-1);g_free(data);gchar **h=g_strsplit(lines[0],"\t",-1);
    bool header=g_strv_length(h)==3&&!strcmp(h[0],"SANGUI-ICONS")&&!strcmp(h[1],"1");
    if(header&&valid_pack(h[2]))g_strlcpy(pack,h[2],sizeof pack);
    g_strfreev(h);
    if(header)for(int i=1;lines[i];i++){
        char **row=g_strsplit(lines[i],"\t",-1);if(g_strv_length(row)==2&&semantic_icons_asset_valid(row[0],row[1])){
            int r=semantic_icons_role_index(row[0]);g_strlcpy(overrides[r],row[1],sizeof overrides[r]);}
        g_strfreev(row);
    }
    g_strfreev(lines);
}
static bool persist(void){
    int root=root_fd(true);if(root<0)return false;
    GString *data=g_string_new(NULL);g_string_append_printf(data,"SANGUI-ICONS\t1\t%s\n",pack);
    for(int r=0;r<ROLE_LIMIT;r++)if(overrides[r][0])g_string_append_printf(data,"%s\t%s\n",semantic_icons_role(r),overrides[r]);
    char tmp[64];int fd=-1;for(int i=0;i<32;i++){
        snprintf(tmp,sizeof tmp,".semantic-icons.%ld.%d.tmp",(long)getpid(),i);fd=openat(root,tmp,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0600);
        if(fd>=0||errno!=EEXIST)break;
    }
    bool ok=fd>=0;size_t off=0;
    if(ok){while(off<data->len){ssize_t got=write(fd,data->str+off,data->len-off);if(got<0&&errno==EINTR)continue;if(got<=0){ok=false;break;}off+=(size_t)got;}
        if(ok&&fsync(fd))ok=false;
        if(close(fd))ok=false;
        if(ok&&renameat(root,tmp,root,"semantic-icons.tsv"))ok=false;
        if(!ok)unlinkat(root,tmp,0);
    }
    close(root);g_string_free(data,TRUE);if(ok)invalidate();return ok;
}
const char *semantic_live_pack(void){return pack;}
const char *semantic_live_override(const char *role){int r=semantic_icons_role_index(role);return r<0?"":overrides[r];}
const char *semantic_live_resolved(const char *role){int r=semantic_icons_role_index(role);if(r<0)return "";const char *asset=resolved[active_scale-1][r];return asset?asset:semantic_icons_default_asset(pack,role);}
int semantic_live_set_pack(const char *value){if(!valid_pack(value))return 0;if(!strcmp(pack,value))return 1;char old[8];strcpy(old,pack);g_strlcpy(pack,value,sizeof pack);if(persist())return 1;strcpy(pack,old);return 0;}
static int set_role(const char *role,const char *asset,bool local_allowed){
    int r=semantic_icons_role_index(role);if(r<0||!asset||(*asset&&!semantic_icons_asset_valid(role,asset))||(!local_allowed&&g_str_has_prefix(asset,"local:")))return 0;
    if(!strcmp(overrides[r],asset))return 1;
    char old[64];strcpy(old,overrides[r]);g_strlcpy(overrides[r],asset,sizeof overrides[r]);if(persist())return 1;strcpy(overrides[r],old);return 0;
}
int semantic_live_set_role(const char *role,const char *asset){return set_role(role,asset,false);}
int semantic_live_reset(const char *role){return set_role(role,"",false);}
int semantic_live_reset_all(void){char old[sizeof overrides];memcpy(old,overrides,sizeof overrides);memset(overrides,0,sizeof overrides);if(persist())return 1;memcpy(overrides,old,sizeof overrides);return 0;}
int semantic_live_import(const char *role,const char *path){
    int r=semantic_icons_role_index(role);if(r<0)return 0;int fd=store_fd(true);if(fd<0)return 0;
    SemanticIcons *temp=semantic_icons_new();int ok=temp&&semantic_icons_import(temp,role,path,fd);semantic_icons_free(temp);close(fd);if(!ok)return 0;
    char local[64];snprintf(local,sizeof local,"local:%s",role);bool same=!strcmp(overrides[r],local);ok=set_role(role,local,true);if(ok&&same)invalidate();return ok;
}
void semantic_live_prepare(int scale){
    if(scale<1||scale>4)scale=1;
    active_scale=scale;int index=scale-1;if(contexts[index])return;
    SemanticIcons *ctx=semantic_icons_new();if(!ctx)return;int store=-1;
    for(int r=0;r<ROLE_LIMIT;r++){
        const char *role=semantic_icons_role(r),*asset=overrides[r][0]?overrides[r]:semantic_icons_default_asset(pack,role);
        if(g_str_has_prefix(asset,"local:")){
            if(store<0)store=store_fd(false);
            if(store<0||!semantic_icons_load_local(ctx,role,store))asset=semantic_icons_default_asset(pack,role);
        }
        resolved[index][r]=asset;if(!g_str_has_prefix(role,"weather-"))semantic_icons_prepare(ctx,role,asset,BASE_SIZE,scale);
    }
    if(store>=0)close(store);
    contexts[index]=ctx;
}
void semantic_live_prepare_preview(int scale){
    semantic_live_prepare(scale);int index=active_scale-1;if(previews[index])return;
    SemanticIcons *ctx=semantic_icons_new();if(!ctx)return;
    for(int r=0;r<ROLE_LIMIT;r++){const char *role=semantic_icons_role(r);int n=semantic_icons_choice_count(role);for(int i=0;i<n;i++){const char*asset=semantic_icons_choice(role,i);if(asset)semantic_icons_prepare(ctx,role,asset,BASE_SIZE,active_scale);}}
    previews[index]=ctx;
}
static int draw(SemanticIcons*ctx,cairo_t*cr,const char*role,const char*asset,double x,double y,int size,uint32_t color){
    if(!ctx||!cr||size<=0||size>96||!asset)return 0;
    cairo_save(cr);cairo_translate(cr,x,y);cairo_scale(cr,size/(double)BASE_SIZE,size/(double)BASE_SIZE);int ok=semantic_icons_draw(ctx,cr,role,asset,0,0,BASE_SIZE,active_scale,color);cairo_restore(cr);return ok;
}
int semantic_live_draw(cairo_t*cr,const char *role,double x,double y,int size,uint32_t color){int r=semantic_icons_role_index(role);if(r<0)return 0;SemanticIcons*ctx=contexts[active_scale-1];const char*asset=resolved[active_scale-1][r];if(g_str_has_prefix(role,"weather-")&&(!ctx||!asset||!semantic_icons_prepare(ctx,role,asset,BASE_SIZE,active_scale)))return 0;return draw(ctx,cr,role,asset,x,y,size,color);}
int semantic_live_preview(cairo_t*cr,const char*role,const char*asset,double x,double y,int size,uint32_t color){return draw(previews[active_scale-1],cr,role,asset,x,y,size,color);}
