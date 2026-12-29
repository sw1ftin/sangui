#define _GNU_SOURCE
#include "plugin_settings.h"
#include "config.h"
#include "ui.h"
#include "list_scroll.h"
#include <math.h>
#include <glib.h>
#include <glib/gstdio.h>
#include <json-c/json.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#define MAX_ROWS 32
#define MAX_WIRE 65536
enum {PS_REFRESH=30000,PS_IMPORT,PS_BACK,PS_CONFIRM,PS_ENABLE,PS_DISABLE,PS_DELETE,PS_PREVIEW,PS_PIN=30010,PS_ACTIONS,PS_ROW=30100,PS_CAP=30200,PS_ITEM=30300};
enum Op {OP_NONE,OP_LIST,OP_INSPECT,OP_IMPORT,OP_ENABLE,OP_DISABLE,OP_DELETE,OP_PREVIEW,OP_PIN,OP_COMMANDS,OP_MENU,OP_COMMAND,OP_PANEL_CLICK};
enum Review {REVIEW_NONE,REVIEW_IMPORT,REVIEW_ENABLE,REVIEW_DELETE,REVIEW_ACTIONS};
static const char *roles[]={"panel.widget","menu.items","commands","quick-run"};
static const char *role_names[]={"Panel widget · render and click","Menu items · bounded plain labels","Commands · local plugin interaction","Quick Run · explicit query only"};
struct Row {char id[33],name[129],mh[65],ah[65];unsigned caps,grants;bool enabled;};
struct PluginSettings {struct Row rows[MAX_ROWS],candidate;int count,selected,painted_offset,painted_height;double scroll,scroll_from,scroll_target;uint64_t scroll_started,revision,drawn_revision,presented_revision;int drawn_height,drawn_offset;bool scroll_active,painted_list,presented;bool available,fixture,changed;enum Review review;unsigned chosen;char path[4096],notice[256],preview[257],priorhash[65];struct {char id[33],label[129];} items[8];int item_count;bool command_items;int px,py,pressed;double hover_progress;bool inside;GPid pid;int fd;enum Op op;gint64 deadline;GByteArray *wire;};
static void plugin_dirty(PluginSettings*s){if(s){s->revision++;s->presented=s->painted_list=false;}}
uint64_t plugin_settings_revision(PluginSettings*s){return s?s->revision:0;}
void plugin_settings_invalidate(PluginSettings*s){if(s)s->presented=s->painted_list=false;}
void plugin_settings_present(PluginSettings*s,int h){if(!s)return;s->presented=s->drawn_revision==s->revision&&s->drawn_height==h&&!s->pid;s->presented_revision=s->revision;s->painted_list=s->presented&&!s->review;s->painted_height=h;s->painted_offset=s->drawn_offset;}
static bool plugin_presented(PluginSettings*s){return s&&s->presented&&s->presented_revision==s->revision&&!s->pid;}
static bool word(const char*s){size_t n=s?strlen(s):0;if(!n||n>32||s[0]<'a'||s[0]>'z')return false;return strspn(s,"abcdefghijklmnopqrstuvwxyz0123456789_-")==n;}
static bool hash(const char*s){return s&&strlen(s)==64&&strspn(s,"0123456789abcdef")==64;}
static bool safe(const char*s,size_t n){if(!s||strlen(s)>n||!g_utf8_validate(s,-1,NULL))return false;for(const char*p=s;*p;p=g_utf8_next_char(p)){gunichar c=g_utf8_get_char(p);if(g_unichar_iscntrl(c)||g_unichar_type(c)==G_UNICODE_FORMAT)return false;}return true;}
static json_object *field(json_object*j,const char*k,enum json_type t){json_object*v=NULL;return j&&json_object_object_get_ex(j,k,&v)&&json_object_is_type(v,t)?v:NULL;}
static const char *strfield(json_object*j,const char*k){json_object*v=field(j,k,json_type_string);if(!v)return NULL;const char*s=json_object_get_string(v);return strlen(s)==(size_t)json_object_get_string_len(v)?s:NULL;}
static bool role_mask(json_object*j,unsigned *out){if(!j||json_object_array_length(j)>4)return false;*out=0;for(size_t i=0;i<json_object_array_length(j);i++){json_object*v=json_object_array_get_idx(j,i);if(!json_object_is_type(v,json_type_string))return false;const char*s=json_object_get_string(v);if(strlen(s)!=(size_t)json_object_get_string_len(v))return false;unsigned b=0;for(int k=0;k<4;k++)if(!strcmp(s,roles[k]))b=1u<<k;if(!b||(*out&b))return false;*out|=b;}return true;}
static bool row(json_object*j,struct Row*r){
 const char*id=strfield(j,"id"),*name=strfield(j,"name"),*mh=strfield(j,"manifest_hash"),*ah=strfield(j,"artifact_hash");
 json_object*on=field(j,"enabled",json_type_boolean);
 if(!j||json_object_object_length(j)!=7||!word(id)||!safe(name,128)||!hash(mh)||!hash(ah)||!on||!role_mask(field(j,"caps",json_type_array),&r->caps)||!role_mask(field(j,"grants",json_type_array),&r->grants)||(r->grants&~r->caps))return false;
 g_strlcpy(r->id,id,sizeof r->id);g_strlcpy(r->name,name,sizeof r->name);g_strlcpy(r->mh,mh,sizeof r->mh);g_strlcpy(r->ah,ah,sizeof r->ah);r->enabled=json_object_get_boolean(on);return !r->enabled||r->grants;
}
static json_object *parse(const uint8_t*p,size_t n){if(!n||n>MAX_WIRE||memchr(p,0,n)||!g_utf8_validate((const char*)p,n,NULL))return NULL;struct json_tokener*t=json_tokener_new_ex(16);if(!t)return NULL;json_tokener_set_flags(t,JSON_TOKENER_STRICT);json_object*j=json_tokener_parse_ex(t,(const char*)p,(int)n);if(json_tokener_get_error(t)!=json_tokener_success||json_tokener_get_parse_end(t)!=n){json_object_put(j);j=NULL;}json_tokener_free(t);return j;}
static char *managed_root(bool create){char*r=g_build_filename(g_get_user_data_dir(),"sangui","managed-plugins",NULL);if(create&&g_mkdir_with_parents(r,0700)){g_free(r);return NULL;}return r;}
static char *helper(void){char self[4096];ssize_t n=readlink("/proc/self/exe",self,sizeof self-1);if(n<=0||n>=(ssize_t)sizeof self-1)return NULL;self[n]=0;char*d=g_path_get_dirname(self),*h=g_build_filename(d,"sangui-plugin-host",NULL);g_free(d);struct stat s;if(lstat(h,&s)||!S_ISREG(s.st_mode)||(s.st_uid!=0&&s.st_uid!=geteuid())||(s.st_mode&(S_IWGRP|S_IWOTH|S_ISUID|S_ISGID))||access(h,X_OK)){g_free(h);return NULL;}return h;}
static void stop(PluginSettings*s,bool kill_child){if(s->fd>=0)close(s->fd);s->fd=-1;if(s->pid){if(kill_child){kill(s->pid,SIGKILL);while(waitpid(s->pid,NULL,0)<0&&errno==EINTR){}}g_spawn_close_pid(s->pid);s->pid=0;}s->op=OP_NONE;g_byte_array_set_size(s->wire,0);}
static bool launch(PluginSettings*s,enum Op op,const char*const args[]){
 if(s->pid||s->fixture)return false;plugin_dirty(s);
 char*h=helper();if(!h){g_strlcpy(s->notice,"Plugin host missing. Build the pinned SDK companion.",sizeof s->notice);return false;}
 char*argv[18]={h,"manager"};int n=2;for(int i=0;args[i]&&n<17;i++)argv[n++]=(char*)args[i];argv[n]=NULL;
 char*env[]={"LANG=C",NULL};GError*err=NULL;int fd=-1;GPid pid=0;
 bool ok=g_spawn_async_with_pipes(NULL,argv,env,G_SPAWN_DO_NOT_REAP_CHILD|G_SPAWN_STDERR_TO_DEV_NULL,NULL,NULL,&pid,NULL,&fd,NULL,&err);
 g_clear_error(&err);g_free(h);if(!ok){g_strlcpy(s->notice,"Cannot start plugin host.",sizeof s->notice);return false;}
 s->pid=pid;s->fd=fd;s->op=op;s->deadline=g_get_monotonic_time()+4000000;
 if(fcntl(fd,F_SETFL,O_NONBLOCK)<0){stop(s,true);return false;}
 g_byte_array_set_size(s->wire,0);g_strlcpy(s->notice,"Working…",sizeof s->notice);return true;
}
static void refresh(PluginSettings*s){if(s->fixture)return;plugin_dirty(s);char*r=managed_root(false);if(!r)return;
 if(!g_file_test(r,G_FILE_TEST_IS_DIR)){s->count=0;s->painted_list=false;s->scroll=s->scroll_from=s->scroll_target=0;s->scroll_active=false;s->available=false;g_strlcpy(s->notice,"Import a trusted local Blood build to begin.",sizeof s->notice);g_free(r);return;}
 const char*a[]={"list-json",r,NULL};launch(s,OP_LIST,a);g_free(r);}
PluginSettings *plugin_settings_new(bool fixture){PluginSettings*s=g_new0(PluginSettings,1);s->fd=-1;s->selected=-1;s->revision=1;s->fixture=fixture;s->wire=g_byte_array_new();if(fixture){s->count=1;g_strlcpy(s->rows[0].id,"hello",33);g_strlcpy(s->rows[0].name,"Hello panel",129);memset(s->rows[0].mh,'a',64);memset(s->rows[0].ah,'b',64);s->rows[0].caps=1;s->selected=0;g_strlcpy(s->notice,"Preview fixture · sandbox unavailable",256);}else refresh(s);return s;}
void plugin_settings_free(PluginSettings*s){if(s){stop(s,true);g_byte_array_unref(s->wire);g_free(s);}}
int plugin_settings_fd(PluginSettings*s){return s?s->fd:-1;}
bool plugin_settings_pending(PluginSettings*s){return s&&s->pid;}
static bool finish(PluginSettings*s,enum Op op,bool ok){
 plugin_dirty(s);
 json_object*j=NULL;const char*error="Denied or unavailable. No plugin was started outside isolation.";
 if(ok&&(op==OP_LIST||op==OP_INSPECT||op==OP_PREVIEW||op==OP_PIN||op==OP_PANEL_CLICK||op==OP_COMMANDS||op==OP_MENU||op==OP_COMMAND)){j=parse(s->wire->data,s->wire->len);ok=j!=NULL;}
 if(ok&&op==OP_LIST){json_object*a=field(j,"rows",json_type_array),*av=field(j,"available",json_type_boolean);struct Row temp[MAX_ROWS]={0};
   ok=a&&av&&json_object_object_length(j)==2&&json_object_array_length(a)<=MAX_ROWS;
   int count=ok?(int)json_object_array_length(a):0;for(int i=0;ok&&i<count;i++){ok=row(json_object_array_get_idx(a,i),&temp[i]);for(int k=0;k<i;k++)if(!strcmp(temp[k].id,temp[i].id))ok=false;}
   if(ok){for(int i=0;i<s->count;i++){bool found=false;for(int k=0;k<count;k++)if(!strcmp(temp[k].id,s->rows[i].id)&&temp[k].enabled&&(temp[k].grants&1u)&&!strcmp(temp[k].mh,s->rows[i].mh)&&!strcmp(temp[k].ah,s->rows[i].ah))found=true;if(!found){cfg_sdk_plugin_revoke(s->rows[i].id);s->changed=true;}}char old[33]={0};if(s->selected>=0&&s->selected<s->count)g_strlcpy(old,s->rows[s->selected].id,33);char anchor[33]={0};int previous=(int)s->scroll/42;if(s->scroll>0&&previous>=0&&previous<s->count)g_strlcpy(anchor,s->rows[previous].id,sizeof anchor);memcpy(s->rows,temp,sizeof temp);s->count=count;s->selected=-1;s->painted_list=false;
     for(int i=0;i<count;i++)if(anchor[0]&&!strcmp(anchor,s->rows[i].id)){double shift=(i-previous)*42.;s->scroll+=shift;s->scroll_from+=shift;s->scroll_target+=shift;break;}s->available=json_object_get_boolean(av);for(int i=0;i<count;i++)if(!strcmp(old,s->rows[i].id))s->selected=i;if(s->selected<0&&count)s->selected=0;}
 }else if(ok&&op==OP_INSPECT){memset(&s->candidate,0,sizeof s->candidate);ok=row(j,&s->candidate)&&!s->candidate.enabled;if(ok)s->review=REVIEW_IMPORT;
 }else if(ok&&(op==OP_PREVIEW||op==OP_PIN||op==OP_PANEL_CLICK||op==OP_COMMAND)){const char*t=strfield(j,"text"),*kind=strfield(j,"kind"),*id=strfield(j,"id");
   ok=kind&&id&&!strcmp(kind,op==OP_COMMAND?"command.result":"panel.widget")&&s->selected>=0&&s->selected<s->count&&!strcmp(id,s->rows[s->selected].id)&&safe(t,256);
   if(ok){g_strlcpy(s->preview,t,sizeof s->preview);if(op==OP_PIN||op==OP_PANEL_CLICK){struct Row*r=&s->rows[s->selected];if(op==OP_PIN?cfg_sdk_plugin_pin(r->id,r->name,t):cfg_sdk_plugin_update(r->id,t))s->changed=true;else ok=false;}}
 }else if(ok&&(op==OP_COMMANDS||op==OP_MENU)){
   const char*kind=strfield(j,"kind"),*id=strfield(j,"id");json_object*a=field(j,"items",json_type_array);
   ok=kind&&id&&!strcmp(kind,op==OP_COMMANDS?"commands":"menu.items")&&s->selected>=0&&s->selected<s->count&&!strcmp(id,s->rows[s->selected].id)&&a&&json_object_array_length(a)<=8;
   s->item_count=ok?(int)json_object_array_length(a):0;
   for(int i=0;ok&&i<s->item_count;i++){json_object*v=json_object_array_get_idx(a,i);const char*it=strfield(v,"id"),*lbl=strfield(v,"label");ok=word(it)&&safe(lbl,128)&&json_object_object_length(v)==2;if(ok){g_strlcpy(s->items[i].id,it,33);g_strlcpy(s->items[i].label,lbl,129);}}
   if(ok){char*d=g_compute_checksum_for_data(G_CHECKSUM_SHA256,s->wire->data,s->wire->len);g_strlcpy(s->priorhash,d,65);g_free(d);s->review=REVIEW_ACTIONS;s->command_items=op==OP_COMMANDS;}

 }
 json_object_put(j);
 if(op==OP_LIST&&!ok){s->count=0;s->selected=-1;s->available=false;s->painted_list=false;s->scroll=s->scroll_from=s->scroll_target=0;s->scroll_active=false;}
 if(!ok){g_strlcpy(s->notice,error,sizeof s->notice);s->review=REVIEW_NONE;if(op==OP_PANEL_CLICK&&s->selected>=0&&s->selected<s->count){cfg_sdk_plugin_revoke(s->rows[s->selected].id);s->changed=true;}}else g_strlcpy(s->notice,op==OP_INSPECT?"Review this exact manifest and artifact before importing.":op==OP_PREVIEW?"Sandboxed widget preview.":"",sizeof s->notice);
 stop(s,false);
 if(ok&&(op==OP_IMPORT||op==OP_ENABLE||op==OP_DISABLE||op==OP_DELETE)){if(op==OP_DISABLE||op==OP_DELETE||op==OP_ENABLE){if(s->selected>=0&&s->selected<s->count)cfg_sdk_plugin_revoke(s->rows[s->selected].id);s->changed=true;}s->review=REVIEW_NONE;s->preview[0]=0;refresh(s);}
 return true;
}
bool plugin_settings_step(PluginSettings*s){
 if(!s||!s->pid)return false;
 uint8_t b[4096];for(int i=0;i<16;i++){ssize_t n=read(s->fd,b,sizeof b);if(n>0){if(s->wire->len+(gsize)n>MAX_WIRE){stop(s,true);g_strlcpy(s->notice,"Plugin host response too large.",256);return true;}g_byte_array_append(s->wire,b,(guint)n);continue;}if(n<0&&(errno==EAGAIN||errno==EINTR))break;if(n<0){stop(s,true);return true;}break;}
 int status;pid_t r=waitpid(s->pid,&status,WNOHANG);if(r==s->pid){
   bool ok=WIFEXITED(status)&&WEXITSTATUS(status)==0;ssize_t n;
   while((n=read(s->fd,b,sizeof b))>0){if(s->wire->len+(gsize)n>MAX_WIRE){ok=false;break;}g_byte_array_append(s->wire,b,(guint)n);}
   return finish(s,s->op,ok);
 }
 if(r<0&&errno!=EINTR){stop(s,false);g_strlcpy(s->notice,"Plugin host failed.",256);return true;}
 if(g_get_monotonic_time()>s->deadline){if(s->op==OP_PANEL_CLICK&&s->selected>=0){cfg_sdk_plugin_revoke(s->rows[s->selected].id);s->changed=true;}stop(s,true);s->available=false;g_strlcpy(s->notice,"Plugin host timed out; no approval applied.",256);return true;}return false;
}
void plugin_settings_selected(PluginSettings*s,const char*manifest){
 if(!s||s->pid||!manifest||strlen(manifest)>4095||!g_path_is_absolute(manifest))return;
 char*base=g_path_get_basename(manifest),*dir=g_path_get_dirname(manifest);if(strcmp(base,"manifest.json")){g_strlcpy(s->notice,"Select manifest.json from your reviewed built plugin.",256);}else{g_strlcpy(s->path,dir,sizeof s->path);const char*a[]={"inspect-json",s->path,NULL};launch(s,OP_INSPECT,a);}g_free(base);g_free(dir);
}
static bool rect(int x,int y,int rx,int ry,int w,int h){return x>=rx&&x<rx+w&&y>=ry&&y<ry+h;}
static int list_viewport(int h){return MAX(0,h-362);}
static int list_content(PluginSettings*s){return s->count*42;}
bool plugin_settings_animating(PluginSettings*s){return s&&s->scroll_active&&!s->review&&!s->pid;}
bool plugin_settings_scroll_tick(PluginSettings*s,int h,uint64_t now,int duration){
 if(!s)return false;double old=s->scroll;int content=list_content(s),viewport=list_viewport(h);
 s->scroll=sangui_shm_list_scroll_clamp(s->scroll,content,viewport);s->scroll_target=sangui_shm_list_scroll_clamp(s->scroll_target,content,viewport);
 if(s->scroll_active){uint64_t age=now>=s->scroll_started?now-s->scroll_started:0;s->scroll=sangui_shm_list_scroll_sample(s->scroll_from,s->scroll_target,age,duration,content,viewport);if(duration<=0||age>=(uint64_t)duration||s->scroll==s->scroll_target)s->scroll_active=false;}
 if(s->scroll!=old)plugin_dirty(s);return s->scroll!=old;
}
bool plugin_settings_scroll_area(PluginSettings*s,int x,int y,int h){return s&&!s->review&&!s->pid&&list_content(s)>list_viewport(h)&&rect(x,y,20,164,560,list_viewport(h));}
bool plugin_settings_scroll(PluginSettings*s,int h,double delta,uint64_t now,int duration,bool direct){
 if(!s||s->review||s->pid||!delta)return false;plugin_settings_scroll_tick(s,h,now,duration);int content=list_content(s),viewport=list_viewport(h);
 double next=sangui_shm_list_scroll_target(s->scroll,s->scroll_target,delta,content,viewport,direct||duration<=0);
 if(direct||duration<=0){bool moved=next!=s->scroll||s->scroll_active;s->scroll=s->scroll_from=s->scroll_target=next;s->scroll_active=false;if(moved)plugin_dirty(s);return moved;}
 if(next==s->scroll_target)return false;s->scroll_from=s->scroll;s->scroll_target=next;s->scroll_started=now;s->scroll_active=next!=s->scroll;plugin_dirty(s);return true;
}
bool plugin_settings_move(PluginSettings*s,int h,int delta){
 if(!s||s->review||s->pid||!s->count)return false;int selected=CLAMP(s->selected+delta,0,s->count-1);
 double next=sangui_shm_list_scroll_reveal(s->scroll,selected*42,(selected+1)*42,list_content(s),list_viewport(h));
 if(selected!=s->selected)s->preview[0]=0;s->selected=selected;s->scroll=s->scroll_from=s->scroll_target=next;s->scroll_active=false;plugin_dirty(s);return true;
}
int plugin_settings_hit(PluginSettings*s,int x,int y,int h){
 if(!plugin_presented(s)||s->painted_height!=h)return -1;
 if(s->review==REVIEW_ACTIONS){if(rect(x,y,20,h-105,170,34))return PS_BACK;if(s->command_items)for(int i=0;i<s->item_count;i++)if(rect(x,y,20,164+i*36,560,32))return PS_ITEM+i;return -1;}
 if(s->review){if(rect(x,y,20,h-105,170,34))return PS_BACK;if((s->review!=REVIEW_ENABLE||(s->chosen&&s->available))&&rect(x,y,392,h-105,188,34))return PS_CONFIRM;
   if(s->review==REVIEW_ENABLE)for(int i=0;i<4;i++)if((s->candidate.caps&(1u<<i))&&rect(x,y,20,280+i*32,560,28))return PS_CAP+i;return -1;}
 if(!s->painted_list||s->painted_height!=h)return -1;
 if(rect(x,y,20,116,124,32))return PS_IMPORT;if(rect(x,y,452,116,128,32))return PS_REFRESH;
 if(y>=164&&y<164+list_viewport(h)&&s->painted_list&&s->painted_height==h&&!s->scroll_active){int row=(y-164+s->painted_offset)/42;if(row>=0&&row<s->count&&rect(x,y,20,164+row*42-s->painted_offset,560,38))return PS_ROW+row;}
 if(s->selected>=0&&s->selected<s->count){int yy=h-146;struct Row*r=&s->rows[s->selected];if((r->grants||s->available)&&rect(x,y,20,yy,130,32))return r->grants?PS_DISABLE:PS_ENABLE;
   if(r->enabled&&s->available&&(r->grants&1u)){if(rect(x,y,154,yy,106,32))return PS_PREVIEW;if(rect(x,y,266,yy,94,32))return PS_PIN;}
   if(r->enabled&&s->available&&(r->grants&6u)&&rect(x,y,366,yy,88,32))return PS_ACTIONS;if(rect(x,y,460,yy,120,32))return PS_DELETE;}
 return -1;
}
int plugin_settings_click(PluginSettings*s,int target){
 if(!plugin_presented(s)||target<0)return 0;plugin_dirty(s);
 if(target>=PS_ROW&&target<PS_ROW+s->count){s->selected=target-PS_ROW;s->preview[0]=0;return 1;}
 if(target==PS_IMPORT)return 2;
 if(target==PS_REFRESH){refresh(s);return 1;}
 if(target==PS_BACK){s->review=REVIEW_NONE;s->chosen=0;return 1;}
 if(target>=PS_CAP&&target<PS_CAP+4&&s->review==REVIEW_ENABLE){unsigned bit=1u<<(target-PS_CAP);if(s->candidate.caps&bit)s->chosen^=bit;return 1;}
 struct Row*r=s->selected>=0&&s->selected<s->count?&s->rows[s->selected]:NULL;
 if(target==PS_ENABLE&&r){if(!s->available){g_strlcpy(s->notice,"Sandbox unavailable. Activation is blocked.",256);return 1;}s->candidate=*r;s->chosen=0;s->review=REVIEW_ENABLE;return 1;}
 if(target==PS_DELETE&&r){s->candidate=*r;s->review=REVIEW_DELETE;return 1;}
 char*root=NULL;
 if(target==PS_CONFIRM&&s->review==REVIEW_IMPORT){root=managed_root(true);if(root){const char*a[]={"import-reviewed",root,s->path,"--trusted-local-build",s->candidate.mh,s->candidate.ah,NULL};launch(s,OP_IMPORT,a);}}
 else if(target==PS_CONFIRM&&s->review==REVIEW_ENABLE&&s->chosen&&s->available){plugin_panel_cancel();cfg_sdk_plugin_revoke(s->candidate.id);s->changed=true;root=managed_root(false);const char*a[12]={"enable-reviewed",root,s->candidate.id,"--approve",s->candidate.mh,s->candidate.ah};int k=6;for(int i=0;i<4;i++)if(s->chosen&(1u<<i))a[k++]=roles[i];a[k]=NULL;launch(s,OP_ENABLE,a);}
 else if(target==PS_CONFIRM&&s->review==REVIEW_DELETE){plugin_panel_cancel();cfg_sdk_plugin_revoke(s->candidate.id);s->changed=true;root=managed_root(false);const char*a[]={"delete",root,s->candidate.id,"--confirm",NULL};launch(s,OP_DELETE,a);}
 else if(target==PS_DISABLE&&r){plugin_panel_cancel();cfg_sdk_plugin_revoke(r->id);s->changed=true;root=managed_root(false);const char*a[]={"disable",root,r->id,NULL};launch(s,OP_DISABLE,a);}
 else if((target==PS_PREVIEW||target==PS_PIN)&&r&&r->enabled&&(r->grants&1u)&&s->available){root=managed_root(false);const char*a[]={"preview-widget",root,r->id,NULL};launch(s,target==PS_PIN?OP_PIN:OP_PREVIEW,a);}
 else if(target==PS_ACTIONS&&r&&r->enabled&&s->available&&(r->grants&6u)){root=managed_root(false);bool cmd=r->grants&4u;const char*a[]={cmd?"preview-commands":"preview-menu",root,r->id,NULL};launch(s,cmd?OP_COMMANDS:OP_MENU,a);}
 else if(target>=PS_ITEM&&target<PS_ITEM+s->item_count&&s->review==REVIEW_ACTIONS&&s->command_items&&r&&r->enabled&&s->available){root=managed_root(false);const char*a[13]={"command-reviewed",root,r->id,s->items[target-PS_ITEM].id,s->priorhash,r->mh,r->ah};int k=7;for(int i=0;i<4;i++)if(r->grants&(1u<<i))a[k++]=roles[i];a[k]=NULL;launch(s,OP_COMMAND,a);s->review=REVIEW_NONE;}
 else return 0;
 g_free(root);return 1;
}
void plugin_settings_pointer(PluginSettings*s,int x,int y,bool inside,int pressed,double progress){if(s){s->px=x;s->py=y;s->inside=inside;s->pressed=pressed;s->hover_progress=CLAMP(progress,0.,1.);}}
static uint32_t button_mix(uint32_t a,uint32_t b,double t){uint32_t c=0;for(int j=0;j<24;j+=8)c|=((uint32_t)((a>>j&255)*(1-t)+(b>>j&255)*t))<<j;return c;}
static void button(PluginSettings*s,cairo_t*c,const char*t,int x,int y,int w,int h,bool enabled,bool primary){uint32_t bg=enabled&&primary?cfg_color(C_ACCENT):cfg_color(C_CARD);
 if(enabled&&s->inside&&rect(s->px,s->py,x,y,w,h)){bool down=s->pressed>=0;bg=button_mix(bg,primary?cfg_color(down?C_BG:C_TEXT):cfg_color(down?C_SELECTED:C_HOVER),primary?(down?.16:.10):s->hover_progress);}
 ui_fill(c,x,y,w,h,7,bg);ui_center(c,t,x,y,w,h,12,1,enabled?(primary?cfg_color(C_ON_ACCENT):cfg_color(C_TEXT)):cfg_color(C_MUTED));}
void plugin_settings_draw(PluginSettings*s,cairo_t*c,int h){
 s->drawn_revision=s->revision;s->drawn_height=h;
 uint32_t fg=cfg_color(C_TEXT),muted=cfg_color(C_MUTED),card=cfg_color(C_CARD);
 if(s->review==REVIEW_ACTIONS){ui_text_fit(c,s->command_items?"Plugin commands · click to invoke":"Plugin menu · plain labels",20,116,560,32,18,1,fg);
   for(int i=0;i<s->item_count;i++){int y=164+i*36;ui_fill(c,20,y,560,32,6,card);ui_text_fit(c,s->items[i].label,34,y,532,32,13,0,fg);}
   button(s,c,"Back",20,h-105,170,34,!s->pid,false);
 }else if(s->review){const char*title=s->review==REVIEW_IMPORT?"Import reviewed local build":s->review==REVIEW_ENABLE?"Approve individual permissions":"Remove managed copy?";
   ui_text_fit(c,title,20,116,560,32,18,1,fg);ui_text_fit(c,s->candidate.name,20,154,560,28,15,1,fg);
   ui_text(c,"Manifest SHA-256",20,188,20,11,0,muted);ui_text_fit(c,s->candidate.mh,20,208,560,24,11,0,fg);
   ui_text(c,"Artifact SHA-256",20,235,20,11,0,muted);ui_text_fit(c,s->candidate.ah,20,255,560,24,11,0,fg);
   if(s->review==REVIEW_DELETE)ui_text_fit(c,"Only the managed copy is removed. Original files stay untouched.",20,286,560,30,12,0,muted);
   else for(int i=0;i<4;i++)if(s->candidate.caps&(1u<<i)){int y=280+i*32;ui_fill(c,20,y,560,28,6,card);ui_text(c,role_names[i],34,y,28,12,0,fg);ui_text(c,s->review==REVIEW_ENABLE?(s->chosen&(1u<<i)?"Granted":"Off"):"Requested",500,y,28,11,0,muted);}
   if(s->review==REVIEW_IMPORT)ui_text_fit(c,"Only import source you wrote or audited. Import does not run code.",20,h-145,560,28,12,0,muted);
   button(s,c,"Cancel",20,h-105,170,34,!s->pid,false);button(s,c,s->review==REVIEW_IMPORT?"Trust & import":s->review==REVIEW_ENABLE?"Approve & enable":"Confirm remove",392,h-105,188,34,!s->pid&&(s->review!=REVIEW_ENABLE||s->chosen),true);
 }else{
   button(s,c,"Import local",20,116,124,32,!s->pid,true);button(s,c,"Refresh",452,116,128,32,!s->pid,false);
   ui_text_fit(c,s->available?"Sandbox verified":"Sandbox unavailable · all plugins OFF",154,116,288,32,12,0,muted);
   int viewport=list_viewport(h),content=list_content(s);s->drawn_offset=(int)lround(sangui_shm_list_scroll_clamp(s->scroll,content,viewport));
   cairo_save(c);cairo_rectangle(c,20,164,560,viewport);cairo_clip(c);
   for(int i=s->drawn_offset/42;i<s->count;i++){struct Row*r=&s->rows[i];int y=164+i*42-s->drawn_offset;if(y>=164+viewport)break;ui_fill(c,20,y,560,38,7,i==s->selected?cfg_color(C_SELECTED):card);ui_text_fit(c,r->name,34,y,420,38,14,1,fg);ui_text(c,r->enabled?"ON":"OFF",520,y,38,12,0,muted);}
   if(!s->count)ui_text_fit(c,"No local Blood plugins installed.",20,164,560,36,13,0,muted);
   cairo_restore(c);if(content>viewport&&viewport>0){int thumb=MAX(12,viewport*viewport/content);int y=164+(viewport-thumb)*s->drawn_offset/(content-viewport);ui_fill(c,584,y,3,thumb,2,muted);}
   if(s->selected>=0&&s->selected<s->count){struct Row*r=&s->rows[s->selected];int y=h-190;ui_text_fit(c,r->id,20,y,560,22,12,1,fg);char role[160]="Permissions: ";for(int i=0;i<4;i++)if(r->caps&(1u<<i)){g_strlcat(role,roles[i],sizeof role);g_strlcat(role,(r->grants&(1u<<i))?" (allowed)  ":"  ",sizeof role);}ui_text_fit(c,role,20,y+22,560,22,11,0,muted);
     button(s,c,r->grants?"Disable":"Enable",20,h-146,130,32,!s->pid&&(s->available||r->grants),true);button(s,c,"Preview",154,h-146,106,32,!s->pid&&r->enabled&&(r->grants&1u)&&s->available,false);button(s,c,"Pin widget",266,h-146,94,32,!s->pid&&r->enabled&&(r->grants&1u)&&s->available,false);button(s,c,"Actions",366,h-146,88,32,!s->pid&&r->enabled&&(r->grants&6u)&&s->available,false);button(s,c,"Remove",460,h-146,120,32,!s->pid,false);
     if(*s->preview)ui_text_fit(c,s->preview,20,h-108,560,24,13,0,fg);
   }
 }
 ui_text_fit(c,s->notice,20,h-64,560,24,11,0,muted);
}

bool plugin_settings_take_change(PluginSettings*s){if(!s)return false;bool changed=s->changed;s->changed=false;return changed;}
static PluginSettings *panel_action;
void plugin_panel_click(const char*id,const char*name){
 if(panel_action||!word(id))return;
 panel_action=g_new0(PluginSettings,1);panel_action->fd=-1;panel_action->wire=g_byte_array_new();panel_action->count=1;panel_action->selected=0;
 g_strlcpy(panel_action->rows[0].id,id,33);g_strlcpy(panel_action->rows[0].name,name,129);
 char*root=managed_root(false);const char*a[]={"click-widget",root,id,NULL};
 if(!launch(panel_action,OP_PANEL_CLICK,a)){cfg_sdk_plugin_revoke(id);plugin_settings_free(panel_action);panel_action=NULL;}
 g_free(root);
}
bool plugin_panel_pending(void){return panel_action&&panel_action->pid;}
bool plugin_panel_step(void){if(!panel_action)return false;if(!plugin_settings_step(panel_action))return false;bool changed=plugin_settings_take_change(panel_action);plugin_settings_free(panel_action);panel_action=NULL;return changed;}
void plugin_panel_cancel(void){plugin_settings_free(panel_action);panel_action=NULL;}
