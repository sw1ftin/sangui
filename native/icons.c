#define _POSIX_C_SOURCE 200809L
#include "icons.h"
#include <sys/stat.h>
#include <stdbool.h>
#include <math.h>
#include "config.h"
#include <gio/gdesktopappinfo.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <glib/gstdio.h>
#include <string.h>
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
static GHashTable*cache,*paths;
static cairo_surface_t*background_cache;static char*background_key;static struct stat background_stamp;
static char*search_dir(const char*dir,const char*name){
 const char*ext[]={".png",".svg",".xpm"};
 for(int i=0;i<3;i++){char*p=g_strdup_printf("%s/%s%s",dir,name,ext[i]);if(g_file_test(p,G_FILE_TEST_IS_REGULAR))return p;g_free(p);}return NULL;
}
static bool index_read(GKeyFile*k,const char*index){struct stat st;return !stat(index,&st)&&S_ISREG(st.st_mode)&&st.st_size>0&&st.st_size<=1024*1024&&g_key_file_load_from_file(k,index,G_KEY_FILE_NONE,NULL);}
static char*theme_search(const char*root,const char*theme,const char*name,int depth){
 if(depth>4||!theme||!*theme||strchr(theme,'/'))return NULL;
 char*dir=g_build_filename(root,theme,NULL),*index=g_build_filename(dir,"index.theme",NULL);GKeyFile*k=g_key_file_new();char*result=NULL;
 const char*preferred[]={"scalable/apps","48x48/apps","64x64/apps","128x128/apps","256x256/apps","32x32/apps"};
 for(int i=0;i<6&&!result;i++){char*p=g_build_filename(dir,preferred[i],NULL);result=search_dir(p,name);g_free(p);}
 if(!result&&index_read(k,index)){
    char*dirs=g_key_file_get_string(k,"Icon Theme","Directories",NULL);if(dirs){
      char**items=g_strsplit(dirs,",",-1);
      // Prefer normal application contexts; do not allow directory traversal from manifest.
      for(int pass=0;pass<2&&!result;pass++)for(int i=0;items[i]&&i<512&&!result;i++){
        if(strstr(items[i],"..")||items[i][0]=='/'||(!pass&&!strstr(items[i],"apps")))continue;
        char*p=g_build_filename(dir,items[i],NULL);result=search_dir(p,name);g_free(p);
      }
      g_strfreev(items);g_free(dirs);
    }
 }
 if(!result){const char*sub[]={"48x48/apps","scalable/apps","32x32/apps","64x64/apps","256x256/apps","128x128/apps","24x24/apps","16x16/apps","symbolic/apps","apps"};
 for(int i=0;i<10&&!result;i++){char*p=g_build_filename(dir,sub[i],NULL);result=search_dir(p,name);g_free(p);}}
 g_key_file_unref(k);g_free(index);g_free(dir);return result;
}
static char*theme_all_roots(const char*theme,const char*name,int depth,GHashTable*seen){
 if(depth>4||!theme||!*theme||strchr(theme,'/')||strstr(theme,"..")||g_hash_table_contains(seen,theme)||g_hash_table_size(seen)>=64)return NULL;
 g_hash_table_add(seen,g_strdup(theme));const char*const*sys=g_get_system_data_dirs();GPtrArray*roots=g_ptr_array_new_with_free_func(g_free);
 g_ptr_array_add(roots,g_build_filename(g_get_user_data_dir(),"icons",NULL));g_ptr_array_add(roots,g_build_filename(g_get_home_dir(),".icons",NULL));
 for(int i=0;sys[i];i++)g_ptr_array_add(roots,g_build_filename(sys[i],"icons",NULL));
 char*result=NULL;for(guint i=0;i<roots->len&&!result;i++)result=theme_search(g_ptr_array_index(roots,i),theme,name,depth);
 for(guint i=0;i<roots->len&&!result;i++){GKeyFile*k=g_key_file_new();char*index=g_build_filename(g_ptr_array_index(roots,i),theme,"index.theme",NULL);if(index_read(k,index)){
    char*inh=g_key_file_get_string(k,"Icon Theme","Inherits",NULL);if(inh){char**items=g_strsplit(inh,",",-1);for(int j=0;items[j]&&j<32&&!result;j++)result=theme_all_roots(g_strstrip(items[j]),name,depth+1,seen);g_strfreev(items);g_free(inh);}
 }g_free(index);g_key_file_unref(k);}
 g_ptr_array_unref(roots);return result;
}
static char*resolve_uncached(const char*name){
 if(!name||!*name||strchr(name,'/')||strstr(name,".."))return NULL;
 const char*themes[]={cfg_icon_theme(),"hicolor","Adwaita","breeze"};const char*const*sys=g_get_system_data_dirs();char*result=NULL;GHashTable*seen=g_hash_table_new_full(g_str_hash,g_str_equal,g_free,NULL);
 for(int t=0;t<4&&!result;t++)result=theme_all_roots(themes[t],name,0,seen);
 for(int i=0;sys[i]&&!result;i++){char*d=g_build_filename(sys[i],"pixmaps",NULL);result=search_dir(d,name);g_free(d);}g_hash_table_unref(seen);return result;
}
static char*resolve(const char*name){
 if(!name||!*name)return NULL;
 if(!paths)paths=g_hash_table_new_full(g_str_hash,g_str_equal,g_free,g_free);
 char*key=g_strdup_printf("%s:%s",cfg_icon_theme(),name);const char*old=g_hash_table_lookup(paths,key);
 if(old){g_free(key);return *old?g_strdup(old):NULL;}
 if(g_hash_table_size(paths)>=192)g_hash_table_remove_all(paths);
 char*p=resolve_uncached(name);g_hash_table_insert(paths,key,g_strdup(p?p:""));return p;
}
/* A native PNG decoder is already available through Cairo. Some desktop
 * loader packages require a sandbox or shared MIME database unavailable in
 * headless sessions; retain real PNG icons without a new runtime dependency. */
static cairo_status_t png_read(void*closure,unsigned char*data,unsigned int length){return fread(data,1,length,closure)==length?CAIRO_STATUS_SUCCESS:CAIRO_STATUS_READ_ERROR;}
static cairo_surface_t*png_fallback(const char*path,int w,int h){
 if(!g_str_has_suffix(path,".png"))return NULL;int fd=g_open(path,O_RDONLY|O_NONBLOCK|O_CLOEXEC,0);if(fd<0)return NULL;FILE*f=fdopen(fd,"rb");if(!f){close(fd);return NULL;}struct stat st;unsigned char hdr[24];cairo_surface_t*input=NULL,*output=NULL;
 if(fstat(fileno(f),&st)||!S_ISREG(st.st_mode)||st.st_size<24||st.st_size>64*1024*1024||fread(hdr,1,sizeof hdr,f)!=sizeof hdr||memcmp(hdr,"\x89PNG\r\n\x1a\n\0\0\0\rIHDR",16))goto done;
 uint32_t iw=((uint32_t)hdr[16]<<24)|((uint32_t)hdr[17]<<16)|((uint32_t)hdr[18]<<8)|hdr[19],ih=((uint32_t)hdr[20]<<24)|((uint32_t)hdr[21]<<16)|((uint32_t)hdr[22]<<8)|hdr[23];
 if(!iw||!ih||iw>4096||ih>4096||(uint64_t)iw*ih>16777216||fseek(f,0,SEEK_SET))goto done;
 input=cairo_image_surface_create_from_png_stream(png_read,f);if(cairo_surface_status(input)!=CAIRO_STATUS_SUCCESS)goto done;
 double scale=MIN((double)w/iw,(double)h/ih);int pw=MAX(1,(int)round(iw*scale)),ph=MAX(1,(int)round(ih*scale));
 output=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,pw,ph);cairo_t*ctx=cairo_create(output);cairo_scale(ctx,(double)pw/iw,(double)ph/ih);cairo_set_source_surface(ctx,input,0,0);cairo_pattern_set_filter(cairo_get_source(ctx),CAIRO_FILTER_BILINEAR);cairo_paint(ctx);cairo_destroy(ctx);
 if(cairo_surface_status(output)!=CAIRO_STATUS_SUCCESS){cairo_surface_destroy(output);output=NULL;}
 done:if(input)cairo_surface_destroy(input);fclose(f);return output;
}
static cairo_surface_t*load_image(const char*path,int w,int h){
 if(!path||!*path||w<=0||h<=0||w>2048||h>2048)return NULL;
 GdkPixbuf*p=gdk_pixbuf_new_from_file_at_scale(path,w,h,TRUE,NULL);if(!p)return png_fallback(path,w,h);
 int pw=gdk_pixbuf_get_width(p),ph=gdk_pixbuf_get_height(p),n=gdk_pixbuf_get_n_channels(p),stride=gdk_pixbuf_get_rowstride(p);const guchar*src=gdk_pixbuf_get_pixels(p);
 cairo_surface_t*s=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,pw,ph);
 if(cairo_surface_status(s)!=CAIRO_STATUS_SUCCESS){g_object_unref(p);cairo_surface_destroy(s);return NULL;}
 uint8_t*d=cairo_image_surface_get_data(s);int ds=cairo_image_surface_get_stride(s);
 for(int y=0;y<ph;y++)for(int x=0;x<pw;x++){const guchar*v=src+y*stride+x*n;unsigned a=n==4?v[3]:255;((uint32_t*)(d+y*ds))[x]=(a<<24)|(((v[0]*a+127)/255)<<16)|(((v[1]*a+127)/255)<<8)|((v[2]*a+127)/255);}
 cairo_surface_mark_dirty(s);g_object_unref(p);return s;
}
static cairo_surface_t*cached(const char*path,int size){
 if(!cache)cache=g_hash_table_new_full(g_str_hash,g_str_equal,g_free,(GDestroyNotify)cairo_surface_destroy);
 char*k=g_strdup_printf("%s:%d",path,size);cairo_surface_t*s=g_hash_table_lookup(cache,k);
 if(s){g_free(k);return s;}if(g_hash_table_size(cache)>=96)g_hash_table_remove_all(cache);
 s=load_image(path,size,size);if(s)g_hash_table_insert(cache,k,s);else g_free(k);return s;
}
int icon_draw(cairo_t*cr,GIcon*icon,int x,int y,int size){
 if(!icon)return 0;char*p=NULL;
 if(G_IS_FILE_ICON(icon))p=g_file_get_path(g_file_icon_get_file(G_FILE_ICON(icon)));
 else if(G_IS_THEMED_ICON(icon)){const char*const*names=g_themed_icon_get_names(G_THEMED_ICON(icon));for(int i=0;names[i]&&!p;i++)p=resolve(names[i]);}
 if(!p)return 0;cairo_matrix_t mat;cairo_get_matrix(cr,&mat);double scale=mat.xx;if(scale<1||scale>4)scale=1;
 int px=(int)(size*scale+0.5);cairo_surface_t*s=cached(p,px);g_free(p);if(!s)return 0;
 int w=cairo_image_surface_get_width(s),h=cairo_image_surface_get_height(s);
 cairo_save(cr);cairo_translate(cr,x+(size-w/scale)/2,y+(size-h/scale)/2);cairo_scale(cr,1/scale,1/scale);cairo_set_source_surface(cr,s,0,0);cairo_paint(cr);cairo_restore(cr);return 1;
}
int icon_class(cairo_t*cr,const char*name,int x,int y,int size){
 if(!name||!*name||strchr(name,'/'))return 0;
 char*id=g_strconcat(name,".desktop",NULL);GDesktopAppInfo*a=g_desktop_app_info_new(id);g_free(id);
 if(!a){char*lower=g_ascii_strdown(name,-1);id=g_strconcat(lower,".desktop",NULL);a=g_desktop_app_info_new(id);g_free(lower);g_free(id);}
 int ok=0;if(a){ok=icon_draw(cr,g_app_info_get_icon(G_APP_INFO(a)),x,y,size);g_object_unref(a);}
 if(!ok){GIcon*i=g_themed_icon_new(name);ok=icon_draw(cr,i,x,y,size);g_object_unref(i);}return ok;
}
void background_clear(void){if(background_cache)cairo_surface_destroy(background_cache);background_cache=NULL;g_clear_pointer(&background_key,g_free);}
static double linear_channel(double v){v/=255.;return v<=.04045?v/12.92:pow((v+.055)/1.055,2.4);}
static double luminance(uint32_t rgb){return .2126*linear_channel(rgb>>16&255)+.7152*linear_channel(rgb>>8&255)+.0722*linear_channel(rgb&255);}
static uint32_t mix_color(uint32_t a,uint32_t b,double amount){
 uint32_t result=0;for(int j=0;j<24;j+=8)result|=(uint32_t)round((a>>j&255)*(1-amount)+(b>>j&255)*amount)<<j;return result;
}
static double contrast(uint32_t a,uint32_t b){double x=luminance(a),y=luminance(b);return (MAX(x,y)+.05)/(MIN(x,y)+.05);}
int image_background(cairo_t*cr,const char*path,int w,int h){
 if(!path||!*path){background_clear();return 0;}
 struct stat st;int sw=0,sh=0;
 if(stat(path,&st)||!S_ISREG(st.st_mode)){background_clear();return 0;}
 char*k=g_strdup_printf("%s:%dx%d",path,w,h);
 if(!background_key||strcmp(background_key,k)||st.st_dev!=background_stamp.st_dev||st.st_ino!=background_stamp.st_ino||st.st_size!=background_stamp.st_size||st.st_mtim.tv_sec!=background_stamp.st_mtim.tv_sec||st.st_mtim.tv_nsec!=background_stamp.st_mtim.tv_nsec){
   background_clear();background_key=k;k=NULL;background_stamp=st;
   if(gdk_pixbuf_get_file_info(path,&sw,&sh)&&sw>0&&sh>0&&sw<=16384&&sh<=16384&&(uint64_t)sw*sh<=16777216){
     double cover=MAX((double)w/sw,(double)h/sh);cover=MIN(cover,MIN(2048.0/sw,2048.0/sh));
     background_cache=load_image(path,CLAMP((int)ceil(sw*cover),1,2048),CLAMP((int)ceil(sh*cover),1,2048));
   }
 }
 g_free(k);if(!background_cache)return 0;cairo_surface_t*s=background_cache;
 int iw=cairo_image_surface_get_width(s),ih=cairo_image_surface_get_height(s);
 double cover=MAX((double)w/iw,(double)h/ih),alpha=.30;
 uint32_t text=cfg_color(C_TEXT),bg=cfg_color(C_BG);
 while(alpha>.001&&(contrast(text,mix_color(bg,0,alpha))<4.5||contrast(text,mix_color(bg,0xffffff,alpha))<4.5))alpha-=.05;
 cairo_save(cr);cairo_translate(cr,(w-iw*cover)/2,(h-ih*cover)/2);cairo_scale(cr,cover,cover);cairo_set_operator(cr,CAIRO_OPERATOR_ATOP);cairo_set_source_surface(cr,s,0,0);cairo_paint_with_alpha(cr,MAX(0,alpha));cairo_restore(cr);return 1;
}
static gboolean matched_file(gpointer key,gpointer value,gpointer data){(void)value;const char*path=data;size_t n=strlen(path);const char*k=key;return !strncmp(k,path,n)&&k[n]==':';}
void icons_invalidate_file(const char*path){if(cache&&path&&*path)g_hash_table_foreach_remove(cache,matched_file,(gpointer)path);}
static cairo_surface_t*profile_avatar_cache;static char*profile_avatar_key;static struct stat profile_avatar_stamp;static bool profile_avatar_motion;
void profile_avatar_clear(void){if(profile_avatar_cache)cairo_surface_destroy(profile_avatar_cache);profile_avatar_cache=NULL;g_clear_pointer(&profile_avatar_key,g_free);}
int profile_avatar_draw_frame(cairo_t*cr,int x,int y,int size,unsigned frame){
 bool motion=cfg_profile_avatar_animation()!=0;
 char*path=cfg_profile_avatar();struct stat st;if(!*path||lstat(path,&st)||!S_ISREG(st.st_mode)){g_free(path);profile_avatar_clear();return 0;}
 if(!profile_avatar_key||profile_avatar_motion!=motion||strcmp(profile_avatar_key,path)||st.st_dev!=profile_avatar_stamp.st_dev||st.st_ino!=profile_avatar_stamp.st_ino||st.st_size!=profile_avatar_stamp.st_size||st.st_mtim.tv_sec!=profile_avatar_stamp.st_mtim.tv_sec||st.st_mtim.tv_nsec!=profile_avatar_stamp.st_mtim.tv_nsec){
   profile_avatar_clear();profile_avatar_key=g_strdup(path);profile_avatar_stamp=st;profile_avatar_motion=motion;
   gsize len=0;unsigned char*bytes=cfg_profile_avatar_bytes(&len);
   if(bytes){
     GdkPixbufLoader*l=gdk_pixbuf_loader_new_with_type(bytes[0]==0x89?"png":"jpeg",NULL);
     if(l){bool ok=gdk_pixbuf_loader_write(l,bytes,len,NULL);ok=gdk_pixbuf_loader_close(l,NULL)&&ok;GdkPixbuf*p=ok?gdk_pixbuf_loader_get_pixbuf(l):NULL;
       if(p){int w=gdk_pixbuf_get_width(p),h=gdk_pixbuf_get_height(p);if(w>0&&h>0&&w<=2048&&h<=2048){
         int crop=MIN(w,h),sx=(w-crop)/2,sy=(h-crop)/2;
         int dw=216,dh=216;GdkPixbuf*scaled=NULL;if(motion&&w==576&&h==384){dw=w;dh=h;scaled=g_object_ref(p);}else if(!motion){GdkPixbuf*sub=gdk_pixbuf_new_subpixbuf(p,sx,sy,crop,crop);scaled=gdk_pixbuf_scale_simple(sub,dw,dh,GDK_INTERP_BILINEAR);g_object_unref(sub);}
         if(scaled){int n=gdk_pixbuf_get_n_channels(scaled),stride=gdk_pixbuf_get_rowstride(scaled);const guchar*src=gdk_pixbuf_get_pixels(scaled);
           cairo_surface_t*a=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,dw,dh);if(cairo_surface_status(a)==CAIRO_STATUS_SUCCESS){uint8_t*d=cairo_image_surface_get_data(a);int ds=cairo_image_surface_get_stride(a);
             for(int yy=0;yy<dh;yy++)for(int xx=0;xx<dw;xx++){const guchar*v=src+yy*stride+xx*n;unsigned alpha=n==4?v[3]:255;((uint32_t*)(d+yy*ds))[xx]=(alpha<<24)|(((v[0]*alpha+127)/255)<<16)|(((v[1]*alpha+127)/255)<<8)|((v[2]*alpha+127)/255);}cairo_surface_mark_dirty(a);profile_avatar_cache=a;
           }else cairo_surface_destroy(a);g_object_unref(scaled);}
       }}g_object_unref(l);}
     g_free(bytes);
   }
 }
 g_free(path);if(!profile_avatar_cache)return 0;
 cairo_save(cr);cairo_arc(cr,x+size/2.,y+size/2.,size/2.,0,6.283185307);cairo_clip(cr);cairo_translate(cr,x,y);double scale=size/(motion?96.:216.);cairo_scale(cr,scale,scale);frame%=24;cairo_set_source_surface(cr,profile_avatar_cache,motion?-(int)(frame%6)*96:0,motion?-(int)(frame/6)*96:0);cairo_paint(cr);cairo_restore(cr);return motion?2:1;
}
int profile_avatar_draw(cairo_t*cr,int x,int y,int size){return profile_avatar_draw_frame(cr,x,y,size,0)!=0;}
void icons_clear(void){if(cache)g_hash_table_destroy(cache);cache=NULL;if(paths)g_hash_table_destroy(paths);paths=NULL;background_clear();profile_avatar_clear();}

GIcon *icon_override(const char*id){
 char*name=cfg_shortcut_field(id,1);if(!name)return NULL;GIcon*icon=NULL;
 if(g_path_is_absolute(name)){GFile*f=g_file_new_for_path(name);icon=g_file_icon_new(f);g_object_unref(f);}
 else if(!strchr(name,'/')&&!strstr(name,".."))icon=g_themed_icon_new(name);
 g_free(name);return icon;
}
