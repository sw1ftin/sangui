#define _POSIX_C_SOURCE 200809L
#include "file_chooser.h"
#include <assert.h>
#include <gio/gio.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

int main(void){
 char tmp[]="/tmp/sangui-picker-XXXXXX";assert(mkdtemp(tmp));
 char file[512],save[512],link[512];snprintf(file,sizeof file,"%s/a space.png",tmp);snprintf(save,sizeof save,"%s/new.png",tmp);snprintf(link,sizeof link,"%s/link.png",tmp);
 assert(g_file_set_contents(file,"fake PNG bytes",-1,NULL));assert(!symlink(file,link));
 char *uri=g_filename_to_uri(file,NULL,NULL),*p=file_chooser_uri_path(FILE_CHOOSE_PNG,uri);assert(p&&!strcmp(p,file));g_free(p);
 assert(!file_chooser_uri_path(FILE_CHOOSE_VIDEO,uri));assert(!file_chooser_uri_path(FILE_CHOOSE_DIRECTORY,uri));g_free(uri);
 uri=g_filename_to_uri(tmp,NULL,NULL);p=file_chooser_uri_path(FILE_CHOOSE_DIRECTORY,uri);assert(p&&!strcmp(p,tmp));g_free(p);g_free(uri);
 uri=g_filename_to_uri(save,NULL,NULL);p=file_chooser_uri_path(FILE_CHOOSE_SAVE_PNG,uri);assert(p&&!strcmp(p,save));assert(access(save,F_OK));g_free(p);g_free(uri);
 uri=g_filename_to_uri(link,NULL,NULL);assert(!file_chooser_uri_path(FILE_CHOOSE_SAVE_PNG,uri));g_free(uri);
 assert(!file_chooser_uri_path(FILE_CHOOSE_ANY,"https://example.com/image.png"));assert(!file_chooser_uri_path(FILE_CHOOSE_ANY,"file://remote.example/etc/passwd"));
 assert(!file_chooser_uri_path(FILE_CHOOSE_ANY,"file:///tmp/x%00.png"));assert(!file_chooser_uri_path(FILE_CHOOSE_ANY,"file:///tmp/x%0a.png"));
 GVariant *options=file_chooser_options(FILE_CHOOSE_VIDEO,"token123",file);assert(options);gboolean val=TRUE;assert(g_variant_lookup(options,"multiple","b",&val)&&!val);assert(g_variant_lookup(options,"directory","b",&val)&&!val);GVariant *filters=g_variant_lookup_value(options,"filters",G_VARIANT_TYPE("a(sa(us))"));assert(filters&&g_variant_n_children(filters)==1);g_variant_unref(filters);g_variant_unref(options);
 options=file_chooser_options(FILE_CHOOSE_DIRECTORY,"token123",tmp);assert(g_variant_lookup(options,"directory","b",&val)&&val);g_variant_unref(options);
 options=file_chooser_options(FILE_CHOOSE_SAVE_PNG,"token123",save);const char*name=NULL;assert(g_variant_lookup(options,"current_name","&s",&name)&&!strcmp(name,"new.png"));g_variant_unref(options);
 unlink(file);unlink(link);rmdir(tmp);puts("file chooser: valid local URI, path filters, directory and SaveFile, no mutation passed");
}
