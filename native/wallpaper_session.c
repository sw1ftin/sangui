#include "wallpaper_session.h"
#include <stdbool.h>
#include <string.h>
struct wallpaper_session {
 unsigned refs;
 bool closed;
 uint64_t generation,revision,active_generation;
 int status;
 char *root;
 GCancellable *active;
 struct wallpaper_catalog *catalog;
 struct wallpaper_thumb_cache *thumbs;
};
static void unref(struct wallpaper_session*s){if(--s->refs)return;g_free(s->root);wallpaper_catalog_free(s->catalog);g_free(s);}
static void start(struct wallpaper_session*s);
static void completed(GObject*source,GAsyncResult*r,gpointer data){
 (void)source;struct wallpaper_session*s=data;
 /* No call into the Blood classifier for canceled/stale results. */
 struct wallpaper_catalog*c=NULL;
 if(!s->closed&&s->active_generation==s->generation)c=wallpaper_catalog_scan_finish(r);
 g_clear_object(&s->active);
 if(!s->closed){
   if(s->active_generation==s->generation){s->catalog=c;s->status=c?1:-1;s->revision++;}
   else start(s);
 }
 unref(s);
}
static void start(struct wallpaper_session*s){
 s->active=g_cancellable_new();s->active_generation=s->generation;s->refs++;
 wallpaper_catalog_scan_async(s->root,s->active,completed,s);
}
struct wallpaper_session*wallpaper_session_new(void){
 struct wallpaper_session*s=g_new0(struct wallpaper_session,1);s->refs=1;s->generation=1;s->thumbs=wallpaper_thumb_cache_new(1);return s;
}
void wallpaper_session_free(struct wallpaper_session*s){
 if(!s||s->closed)return;
 s->closed=true;if(s->active)g_cancellable_cancel(s->active);wallpaper_thumb_cache_free(s->thumbs);s->thumbs=NULL;unref(s);
}
int wallpaper_session_scan(struct wallpaper_session*s,const char*root){
 if(!s||s->closed||!root||root[0]!='/'||strlen(root)>4095||!g_utf8_validate(root,-1,NULL))return -1;
 char*path=g_strdup(root);g_free(s->root);s->root=path;s->generation++;s->revision++;s->status=2;
 wallpaper_catalog_free(s->catalog);s->catalog=NULL;wallpaper_thumb_generation(s->thumbs,s->generation);
 if(s->active)g_cancellable_cancel(s->active);else start(s);return 0;
}
int wallpaper_session_busy(const struct wallpaper_session*s){return s&&!s->closed&&(s->active||wallpaper_thumb_active(s->thumbs));}
int wallpaper_session_status(const struct wallpaper_session*s){return s?s->status:0;}
uint64_t wallpaper_session_revision(const struct wallpaper_session*s){return s?s->revision+wallpaper_thumb_revision(s->thumbs):0;}
const char*wallpaper_session_root(const struct wallpaper_session*s){return s&&s->root?s->root:"";}
const struct wallpaper_catalog*wallpaper_session_catalog(const struct wallpaper_session*s){return s?s->catalog:NULL;}
struct wallpaper_thumb_cache*wallpaper_session_thumbs(const struct wallpaper_session*s){return s?s->thumbs:NULL;}
uint64_t wallpaper_session_generation(const struct wallpaper_session*s){return s?s->generation:0;}
