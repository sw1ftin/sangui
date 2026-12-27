#define _POSIX_C_SOURCE 200809L
#include "file_chooser.h"
#include "file_picker.h"
#include <errno.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define PORTAL "org.freedesktop.portal.Desktop"
#define PORTAL_PATH "/org/freedesktop/portal/desktop"
#define CHOOSER_IFACE "org.freedesktop.portal.FileChooser"
#define REQUEST_IFACE "org.freedesktop.portal.Request"
#define REQUEST_PREFIX PORTAL_PATH "/request/"
#define PATH_LIMIT 4095
#define URI_LIMIT 16384

static const char *image_ext[]={"png","jpg","jpeg","webp",NULL};
static const char *video_ext[]={"mp4","mov","m4v","mkv","webm","avi","ogv",NULL};
static const char *png_ext[]={"png",NULL};
static const char *avatar_ext[]={"png","jpg","jpeg",NULL};
static const char *plugin_ext[]={"ini","json","toml",NULL};
static const char *icon_ext[]={"png","svg","jpg","jpeg","webp",NULL};
static const char *const *extensions(int kind){
    switch(kind){case FILE_CHOOSE_IMAGE:return image_ext;case FILE_CHOOSE_VIDEO:return video_ext;
      case FILE_CHOOSE_PNG:case FILE_CHOOSE_SAVE_PNG:return png_ext;case FILE_CHOOSE_AVATAR:return avatar_ext;
      case FILE_CHOOSE_PLUGIN:return plugin_ext;case FILE_CHOOSE_ICON:return icon_ext;default:return NULL;}
}
static bool valid_kind(int kind){return kind>=FILE_CHOOSE_IMAGE&&kind<=FILE_CHOOSE_ICON;}
static bool bounded_text(const char *text,size_t max){
    if(!text||strnlen(text,max+1)>max||!g_utf8_validate(text,-1,NULL))return false;
    for(const char*p=text;*p;p=g_utf8_next_char(p))if(g_unichar_iscntrl(g_utf8_get_char(p)))return false;
    return true;
}
static bool lexical_path(const char *path){return bounded_text(path,PATH_LIMIT)&&g_path_is_absolute(path);}
static bool extension_ok(int kind,const char *path){
    const char *const *exts=extensions(kind);if(!exts)return true;
    const char *basename=strrchr(path,'/');basename=basename?basename+1:path;
    const char *dot=strrchr(basename,'.');if(!dot||dot==basename)return false;
    for(int i=0;exts[i];i++)if(!g_ascii_strcasecmp(exts[i],dot+1))return true;
    return false;
}
bool file_chooser_path_valid(int kind,const char *path){
    if(!valid_kind(kind)||!lexical_path(path)||!extension_ok(kind,path))return false;
    struct stat st;
    if(kind==FILE_CHOOSE_SAVE_PNG){
        /* Selection never overwrites/creates. The consumer must confirm and
         * securely open the final destination before writing. */
        int exists=lstat(path,&st);
        if(!exists&&!S_ISREG(st.st_mode))return false;
        if(exists&&errno!=ENOENT)return false;
        char *dir=g_path_get_dirname(path);bool ok=!stat(dir,&st)&&S_ISDIR(st.st_mode)&&!access(dir,W_OK|X_OK);g_free(dir);return ok;
    }
    if(stat(path,&st))return false;
    if(kind==FILE_CHOOSE_DIRECTORY)return S_ISDIR(st.st_mode)&&!access(path,R_OK|X_OK);
    return S_ISREG(st.st_mode)&&!access(path,R_OK);
}
char *file_chooser_uri_path(int kind,const char *uri){
    if(!bounded_text(uri,URI_LIMIT)||!g_str_has_prefix(uri,"file://")||strchr(uri,'?')||strchr(uri,'#'))return NULL;
    /* GLib checks percent encoding, rejects NUL and decodes the path without
     * opening a URI. Remote file hosts, query strings and fragments are not local. */
    char *host=NULL,*path=g_filename_from_uri(uri,&host,NULL);
    bool local=path&&(!host||!*host||!g_ascii_strcasecmp(host,"localhost"));g_free(host);
    if(!local||!file_chooser_path_valid(kind,path)){g_free(path);return NULL;}
    return path;
}
GVariant *file_chooser_options(int kind,const char *token,const char *current){
    if(!valid_kind(kind)||!bounded_text(token,128)||!*token||strspn(token,"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_")!=strlen(token))return NULL;
    GVariantBuilder opts;g_variant_builder_init(&opts,G_VARIANT_TYPE("a{sv}"));
    g_variant_builder_add(&opts,"{sv}","handle_token",g_variant_new_string(token));
    g_variant_builder_add(&opts,"{sv}","modal",g_variant_new_boolean(TRUE));
    if(kind!=FILE_CHOOSE_SAVE_PNG){
        g_variant_builder_add(&opts,"{sv}","multiple",g_variant_new_boolean(FALSE));
        g_variant_builder_add(&opts,"{sv}","directory",g_variant_new_boolean(kind==FILE_CHOOSE_DIRECTORY));
    }
    const char *const *exts=extensions(kind);
    if(exts){
        GVariantBuilder filters,patterns;g_variant_builder_init(&filters,G_VARIANT_TYPE("a(sa(us))"));g_variant_builder_init(&patterns,G_VARIANT_TYPE("a(us)"));
        for(int i=0;exts[i];i++){
            char *pattern=g_strdup_printf("*.%s",exts[i]),*upper=g_ascii_strup(pattern,-1);
            g_variant_builder_add(&patterns,"(us)",0,pattern);g_variant_builder_add(&patterns,"(us)",0,upper);g_free(pattern);g_free(upper);
        }
        const char *label=kind==FILE_CHOOSE_VIDEO?"Videos":kind==FILE_CHOOSE_PLUGIN?"Plugin manifests":kind==FILE_CHOOSE_PNG||kind==FILE_CHOOSE_SAVE_PNG?"PNG images":"Images";
        g_variant_builder_add(&filters,"(s@a(us))",label,g_variant_builder_end(&patterns));
        g_variant_builder_add(&opts,"{sv}","filters",g_variant_builder_end(&filters));
    }
    if(lexical_path(current)){
        struct stat st;bool current_dir=!stat(current,&st)&&S_ISDIR(st.st_mode);
        char *folder=current_dir?g_strdup(current):g_path_get_dirname(current);
        if(!stat(folder,&st)&&S_ISDIR(st.st_mode))g_variant_builder_add(&opts,"{sv}","current_folder",g_variant_new_bytestring(folder));
        if(kind==FILE_CHOOSE_SAVE_PNG&&!current_dir){char *base=g_path_get_basename(current);if(bounded_text(base,255)&&extension_ok(kind,base))g_variant_builder_add(&opts,"{sv}","current_name",g_variant_new_string(base));g_free(base);}
        g_free(folder);
    }
    return g_variant_ref_sink(g_variant_builder_end(&opts));
}

/* The portal is asynchronous. All callbacks execute on the caller's default
 * main context; refs keep canceled owners safe until outstanding replies finish. */
struct FileChooser {
    unsigned refs;int kind,state;
    char *current,*title,*parent,*token,*expected,*actual,*path;
    GDBusConnection *bus;GCancellable *connect_cancellable;
    guint response_signal,owner_signal;
    NativePicker *picker;
};
static unsigned waiting,callbacks;
static uint64_t revision;
static FileChooser *chooser_ref(FileChooser *c){c->refs++;return c;}
static void chooser_unref(gpointer data){
    FileChooser *c=data;if(--c->refs)return;
    g_clear_object(&c->bus);g_clear_object(&c->connect_cancellable);
    picker_free(c->picker);g_free(c->current);g_free(c->title);g_free(c->parent);g_free(c->token);g_free(c->expected);g_free(c->actual);g_free(c->path);g_free(c);
}
static void unsubscribe(FileChooser *c){
    if(c->response_signal){g_dbus_connection_signal_unsubscribe(c->bus,c->response_signal);c->response_signal=0;}
    if(c->owner_signal){g_dbus_connection_signal_unsubscribe(c->bus,c->owner_signal);c->owner_signal=0;}
}
static void finish(FileChooser *c,int state){
    if(c->state!=FILE_CHOOSE_PENDING)return;
    c->state=state;if(!c->picker)waiting--;revision++;unsubscribe(c);
}
static void close_request(FileChooser *c,const char *path){
    if(c->bus&&path)g_dbus_connection_call(c->bus,PORTAL,path,REQUEST_IFACE,"Close",NULL,NULL,G_DBUS_CALL_FLAGS_NO_AUTO_START,1000,NULL,NULL,NULL);
}
static bool request_path_ok(const char *path){return path&&strnlen(path,1025)<=1024&&g_variant_is_object_path(path)&&g_str_has_prefix(path,REQUEST_PREFIX);}
static void portal_response(GDBusConnection *bus,const char *sender,const char *path,const char *iface,const char *signal,GVariant *parameters,gpointer data){
    (void)bus;(void)sender;(void)iface;(void)signal;
    FileChooser *c=data;
    if(c->state!=FILE_CHOOSE_PENDING||((!c->expected||strcmp(path,c->expected))&&(!c->actual||strcmp(path,c->actual))))return;
    if(!g_variant_is_of_type(parameters,G_VARIANT_TYPE("(ua{sv})"))){finish(c,FILE_CHOOSE_ERROR);return;}
    guint32 response;GVariant *results=NULL;g_variant_get(parameters,"(u@a{sv})",&response,&results);
    int state=FILE_CHOOSE_ERROR;
    if(response==1)state=FILE_CHOOSE_CANCELLED;
    else if(response==0){
        GVariant *uris=g_variant_lookup_value(results,"uris",G_VARIANT_TYPE("as"));
        if(uris&&g_variant_n_children(uris)==1){const char *uri=NULL;g_variant_get_child(uris,0,"&s",&uri);c->path=file_chooser_uri_path(c->kind,uri);if(c->path)state=FILE_CHOOSE_SELECTED;}
        if(uris)g_variant_unref(uris);
    }
    g_variant_unref(results);finish(c,state);
}
static void owner_changed(GDBusConnection *bus,const char *sender,const char *path,const char *iface,const char *signal,GVariant *parameters,gpointer data){
    (void)bus;(void)sender;(void)path;(void)iface;(void)signal;FileChooser *c=data;
    const char *name=NULL,*old=NULL,*new_owner=NULL;g_variant_get(parameters,"(&s&s&s)",&name,&old,&new_owner);
    if(!strcmp(name,PORTAL)&&*old&&!*new_owner)finish(c,FILE_CHOOSE_UNAVAILABLE);
}
static int method_error(GError *err){
    if(!err)return FILE_CHOOSE_ERROR;
    if(g_error_matches(err,G_DBUS_ERROR,G_DBUS_ERROR_SERVICE_UNKNOWN)||g_error_matches(err,G_DBUS_ERROR,G_DBUS_ERROR_NAME_HAS_NO_OWNER)||
       g_error_matches(err,G_DBUS_ERROR,G_DBUS_ERROR_UNKNOWN_METHOD)||g_error_matches(err,G_DBUS_ERROR,G_DBUS_ERROR_UNKNOWN_INTERFACE)||
       g_error_matches(err,G_DBUS_ERROR,G_DBUS_ERROR_UNKNOWN_OBJECT)||g_error_matches(err,G_IO_ERROR,G_IO_ERROR_NOT_SUPPORTED))return FILE_CHOOSE_UNAVAILABLE;
    return FILE_CHOOSE_ERROR;
}
static void method_ready(GObject *source,GAsyncResult *result,gpointer data){
    FileChooser *c=data;GError *err=NULL;GVariant *reply=g_dbus_connection_call_finish(G_DBUS_CONNECTION(source),result,&err);callbacks--;
    if(reply){
        const char *handle=NULL;g_variant_get(reply,"(&o)",&handle);
        if(request_path_ok(handle)){
            if(c->state==FILE_CHOOSE_PENDING){g_free(c->actual);c->actual=g_strdup(handle);}
            else if(c->state==FILE_CHOOSE_CANCELLED||c->state==FILE_CHOOSE_ERROR||c->state==FILE_CHOOSE_UNAVAILABLE)close_request(c,handle);
        }else finish(c,FILE_CHOOSE_ERROR);
        g_variant_unref(reply);
    }else finish(c,method_error(err));
    g_clear_error(&err);chooser_unref(c);
}
static void bus_ready(GObject *source,GAsyncResult *result,gpointer data){
    (void)source;FileChooser *c=data;GDBusConnection *bus=g_bus_get_finish(result,NULL);callbacks--;
    if(c->state!=FILE_CHOOSE_PENDING){g_clear_object(&bus);chooser_unref(c);return;}
    if(!bus){finish(c,FILE_CHOOSE_UNAVAILABLE);chooser_unref(c);return;}
    c->bus=bus;const char *unique=g_dbus_connection_get_unique_name(bus);
    if(!unique||unique[0]!=':'){finish(c,FILE_CHOOSE_UNAVAILABLE);chooser_unref(c);return;}
    char *sender=g_strdup(unique+1);for(char*p=sender;*p;p++)if(*p=='.')*p='_';
    c->expected=g_strdup_printf(REQUEST_PREFIX "%s/%s",sender,c->token);g_free(sender);
    if(!request_path_ok(c->expected)){finish(c,FILE_CHOOSE_ERROR);chooser_unref(c);return;}
    /* Subscribe before OpenFile/SaveFile. The handle token lets modern portals
     * emit Response before the method reply without losing the selection. */
    c->response_signal=g_dbus_connection_signal_subscribe(bus,PORTAL,REQUEST_IFACE,"Response",NULL,NULL,G_DBUS_SIGNAL_FLAGS_NONE,portal_response,chooser_ref(c),chooser_unref);
    c->owner_signal=g_dbus_connection_signal_subscribe(bus,"org.freedesktop.DBus","org.freedesktop.DBus","NameOwnerChanged","/org/freedesktop/DBus",PORTAL,G_DBUS_SIGNAL_FLAGS_NONE,owner_changed,chooser_ref(c),chooser_unref);
    GVariant *opts=file_chooser_options(c->kind,c->token,c->current);if(!opts){finish(c,FILE_CHOOSE_ERROR);chooser_unref(c);return;}
    callbacks++;g_dbus_connection_call(bus,PORTAL,PORTAL_PATH,CHOOSER_IFACE,c->kind==FILE_CHOOSE_SAVE_PNG?"SaveFile":"OpenFile",
      g_variant_new("(ss@a{sv})",c->parent,c->title,opts),G_VARIANT_TYPE("(o)"),G_DBUS_CALL_FLAGS_NONE,15000,NULL,method_ready,chooser_ref(c));
    chooser_unref(c);
}
FileChooser *file_chooser_begin(int kind,const char *current,const char *title,const char *parent){
    if(!valid_kind(kind)||!bounded_text(title,128)||!*title||!bounded_text(parent,512)||
      (*parent&&!g_str_has_prefix(parent,"wayland:")&&!g_str_has_prefix(parent,"x11:")))return NULL;
    FileChooser *c=g_new0(FileChooser,1);c->refs=1;c->kind=kind;c->state=FILE_CHOOSE_PENDING;
    c->current=g_strdup(lexical_path(current)?current:"");c->title=g_strdup(title);c->parent=g_strdup(parent);
    char *uuid=g_uuid_string_random();for(char*p=uuid;*p;p++)if(*p=='-')*p='_';c->token=g_strdup_printf("sangui_%s",uuid);g_free(uuid);
    c->connect_cancellable=g_cancellable_new();waiting++;callbacks++;revision++;
    g_bus_get(G_BUS_TYPE_SESSION,c->connect_cancellable,bus_ready,chooser_ref(c));return c;
}
int file_chooser_state(const FileChooser *c){return c?c->state:FILE_CHOOSE_IDLE;}
const char *file_chooser_path(const FileChooser *c){return c&&c->state==FILE_CHOOSE_SELECTED?c->path:NULL;}
void file_chooser_cancel(FileChooser *c){
    if(!c||c->state!=FILE_CHOOSE_PENDING)return;
    if(c->picker){finish(c,FILE_CHOOSE_CANCELLED);return;}
    g_cancellable_cancel(c->connect_cancellable);close_request(c,c->actual?c->actual:c->expected);finish(c,FILE_CHOOSE_CANCELLED);
}
void file_chooser_free(FileChooser *c){if(c){file_chooser_cancel(c);chooser_unref(c);}}
int file_chooser_pending(void){return waiting||callbacks;}
int file_chooser_dispatch(void){
    uint64_t before=revision;
    for(int i=0;i<16&&g_main_context_pending(NULL);i++)g_main_context_iteration(NULL,FALSE);
    return before!=revision;
}

FileChooser *file_chooser_begin_native(int kind,const char *current,const char *title,const char *parent){
    (void)parent;
    if(!valid_kind(kind)||!bounded_text(title,128)||!*title)return NULL;
    FileChooser *c=g_new0(FileChooser,1);c->refs=1;c->kind=kind;c->state=FILE_CHOOSE_PENDING;
    c->picker=picker_new(kind,lexical_path(current)?current:"",title);
    if(!c->picker){g_free(c);return NULL;}
    return c;
}
int file_chooser_is_native(const FileChooser *c){return c&&c->picker;}
void file_chooser_native_draw(FileChooser *c,cairo_t *cr,int x,int y,int w,int h,const uint32_t colors[8]){
    if(c&&c->picker&&c->state==FILE_CHOOSE_PENDING)picker_draw(c->picker,cr,x,y,w,h,colors);
}
static int native_result(FileChooser *c,int action){
    if(action==2){const char *path=picker_result(c->picker);if(path&&file_chooser_path_valid(c->kind,path)){c->path=g_strdup(path);finish(c,FILE_CHOOSE_SELECTED);}else finish(c,FILE_CHOOSE_ERROR);}
    if(action==3)finish(c,FILE_CHOOSE_CANCELLED);
    return action!=0;
}
int file_chooser_native_click(FileChooser *c,int x,int y){return c&&c->picker&&c->state==FILE_CHOOSE_PENDING?native_result(c,picker_click(c->picker,x,y)):0;}
int file_chooser_native_hit(const FileChooser *c,int x,int y){return c&&c->picker&&c->state==FILE_CHOOSE_PENDING?picker_hit(c->picker,x,y):0;}
int file_chooser_native_input(FileChooser *c,int action,const char *text){return c&&c->picker&&c->state==FILE_CHOOSE_PENDING?native_result(c,picker_input(c->picker,action,text)):0;}
const char *file_chooser_native_text(const FileChooser *c){return c&&c->picker?picker_text(c->picker):"";}
int file_chooser_native_text_focus(const FileChooser *c){return c&&c->picker&&picker_text_focus(c->picker);}
