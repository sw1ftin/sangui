#define _GNU_SOURCE
#include "ipc.h"
#include "service_policy.h"
#include "input_layout_cycle.h"
#include <json-c/json.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <poll.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include <math.h>
#define MAX_WS 32
#define MAX_MANGO_WS 1024
#define MAX_MONITORS 32
#define CONNECTOR_LENGTH 128
struct owner { long long id; bool has_id; char name[CONNECTOR_LENGTH]; };
static struct ws { long long id,idx; char label[32]; bool active; struct owner owner; } workspaces[MAX_MANGO_WS];
static struct monitor {long long id,active;bool has_active,focused;char name[CONNECTOR_LENGTH];} monitors[MAX_MONITORS];
static int monitor_count,monitor_kind;
static char view_name[CONNECTOR_LENGTH];
static unsigned view_revision;
static int count, kind, eventfd=-1;
static uint64_t retry_at;
static char title[256], wm_layout[32]="";
static struct task {char address[40],title[256],class_name[128],initial_class[128];bool active,urgent;struct owner owner;long long workspace;bool has_workspace;} tasks[64];
static int nt;static unsigned task_revision;static bool task_snapshot_valid;static uint64_t layout_checked;static bool layout_event_seen;
static bool address_ok(const char*a){return a&&sangui_shm_service_address_valid((const uint8_t*)a,strlen(a));}
static struct niri_window {long long id,workspace;bool has_workspace,urgent;char title[256],app_id[128];} windows[128];
static bool niri_windows_valid,niri_workspaces_valid,niri_stream_invalid;
static bool niri_connected(void);
static bool niri_quiescent(void);
static dev_t niri_dev;
static ino_t niri_ino;
static pid_t niri_peer;
static bool niri_identity_valid;
static bool niri_action_handled(struct json_object*r);
static int nw;static long long focused;
static char layout[128]="—", layout_cycle_device[192], hyprpath[108], niri[108], eventbuf[262144];
static size_t used;
static struct json_object *field(struct json_object *o,const char*k){struct json_object*v=NULL;if(o)json_object_object_get_ex(o,k,&v);return v;}
static const char*str(struct json_object*o,const char*k){struct json_object*v=field(o,k);const char*s=v?json_object_get_string(v):NULL;return s?s:"";}
static long long num(struct json_object*o,const char*k){return json_object_get_int64(field(o,k));}
static bool yes(struct json_object*o,const char*k){return json_object_get_boolean(field(o,k));}
static bool int_field(struct json_object*o,const char*k,long long*out){
 struct json_object*v=field(o,k);if(!v||!json_object_is_type(v,json_type_int))return false;
 *out=json_object_get_int64(v);return true;
}
static void read_owner(struct owner*out,struct json_object*o){
 memset(out,0,sizeof *out);
 long long id;
 if(int_field(o,"monitorID",&id)||int_field(o,"monitor",&id)){out->id=id;out->has_id=id>=0;}
 struct json_object*v=field(o,"monitor");
 const char*name=v&&json_object_is_type(v,json_type_string)?json_object_get_string(v):NULL;
 if(name&&*name&&strlen(name)<sizeof out->name)snprintf(out->name,sizeof out->name,"%s",name);
}
static int monitor_named(const char*name){
 if(!name||!*name)return -1;
 for(int i=0;i<monitor_count;i++)if(!strcmp(name,monitors[i].name))return i;
 return -1;
}
static int monitor_id(long long id){
 for(int i=0;i<monitor_count;i++)if(id==monitors[i].id)return i;
 return -1;
}
static int owner_monitor(const struct owner*owner){
 int by_name=monitor_named(owner->name);
 int by_id=owner->has_id?monitor_id(owner->id):-1;
 /* Connector name is authoritative if older/newer metadata disagree. */
 if(owner->name[0])return by_name;
 return by_id;
}
static int selected_monitor(void){return kind&&kind==monitor_kind?monitor_named(view_name):-1;}
static void read_monitors(struct json_object*a){
 monitor_count=0;monitor_kind=2;view_revision++;
 if(!a||!json_object_is_type(a,json_type_array))return;
 for(size_t i=0;i<json_object_array_length(a)&&monitor_count<MAX_MONITORS;i++){
   struct json_object*m=json_object_array_get_idx(a,i);long long id;
   struct json_object*name_field=field(m,"name");
   if(!name_field||!json_object_is_type(name_field,json_type_string)||!int_field(m,"id",&id)||id<0||yes(m,"disabled"))continue;
   const char*name=json_object_get_string(name_field);if(!*name||strlen(name)>=CONNECTOR_LENGTH||monitor_named(name)>=0||monitor_id(id)>=0)continue;
   struct monitor*out=&monitors[monitor_count++];memset(out,0,sizeof *out);out->id=id;
   snprintf(out->name,sizeof out->name,"%s",name);out->focused=yes(m,"focused");
   out->has_active=int_field(field(m,"activeWorkspace"),"id",&out->active)&&out->active>0;
 }
}
int ipc_view_output(const char*connector){
 const char*next=connector&&strlen(connector)<sizeof view_name?connector:"";
 if(strcmp(view_name,next)){snprintf(view_name,sizeof view_name,"%s",next);view_revision++;}
 return selected_monitor()>=0;
}
unsigned ipc_view_revision(void){return view_revision;}
static int dial(const char *path){
    struct sockaddr_un a={.sun_family=AF_UNIX};if(!path||strlen(path)>=sizeof a.sun_path)return -1;
    strcpy(a.sun_path,path);int fd=socket(AF_UNIX,SOCK_STREAM|SOCK_CLOEXEC,0);if(fd<0)return -1;
    struct timeval t={.tv_sec=0,.tv_usec=250000};setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&t,sizeof t);setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&t,sizeof t);
    if(connect(fd,(struct sockaddr*)&a,sizeof a)<0){close(fd);return -1;}return fd;
}
static bool niri_socket_stat(const char*path,struct stat*out){
 return path&&path[0]=='/'&&!lstat(path,out)&&S_ISSOCK(out->st_mode)&&out->st_uid==getuid();
}
static bool niri_socket_same(const struct stat*a,const struct stat*b){return a->st_dev==b->st_dev&&a->st_ino==b->st_ino;}
static int dial_niri(const char*path,bool initial){
 struct stat before,after;
 if(!niri_socket_stat(path,&before)||(!initial&&(!niri_identity_valid||before.st_dev!=niri_dev||before.st_ino!=niri_ino)))return -1;
 int fd=dial(path);if(fd<0)return -1;
 struct ucred peer={0};socklen_t n=sizeof peer;
 if(getsockopt(fd,SOL_SOCKET,SO_PEERCRED,&peer,&n)<0||n!=sizeof peer||peer.uid!=getuid()||peer.pid<=0||
    !niri_socket_stat(path,&after)||!niri_socket_same(&before,&after)||(!initial&&peer.pid!=niri_peer)){close(fd);return -1;}
 if(initial){niri_dev=before.st_dev;niri_ino=before.st_ino;niri_peer=peer.pid;niri_identity_valid=true;}return fd;
}
static struct json_object *niri_json(const char*data,size_t n){
 if(!data||!n||n>262143||memchr(data,0,n))return NULL;
 struct json_tokener*t=json_tokener_new();if(!t)return NULL;json_tokener_set_flags(t,JSON_TOKENER_STRICT|JSON_TOKENER_VALIDATE_UTF8);
 struct json_object*o=json_tokener_parse_ex(t,data,(int)n);bool ok=json_tokener_get_error(t)==json_tokener_success&&json_tokener_get_parse_end(t)==n;
 json_tokener_free(t);if(!ok){if(o)json_object_put(o);return NULL;}return o;
}
static struct json_object *request(const char*path,const char*req,bool niri_protocol){
    int fd=niri_protocol?dial_niri(path,false):dial(path);if(fd<0)return NULL;
    if(niri_protocol&&!niri_quiescent()){close(fd);return NULL;}
    if(send(fd,req,strlen(req),MSG_NOSIGNAL)!=(ssize_t)strlen(req)){close(fd);return NULL;}
    shutdown(fd,SHUT_WR);
    char b[262144];size_t n=0;ssize_t r;
    while(n<sizeof b-1 && (r=read(fd,b+n,sizeof b-1-n))>0){n+=(size_t)r;if(niri_protocol && memchr(b,'\n',n))break;}
    close(fd);b[n]=0;if(!niri_protocol)return json_tokener_parse(b);
    char*nl=memchr(b,'\n',n);if(!nl||nl!=b+n-1||memchr(b,0,n))return NULL;
    return niri_json(b,n);
}
static int cmp(const void*a,const void*b){const struct ws*x=a,*y=b;return (x->id>y->id)-(x->id<y->id);}
static int cmp_niri(const void*a,const void*b){
 const struct ws*x=a,*y=b;
 int output=strcmp(x->owner.name,y->owner.name);if(output)return output;
 if(x->idx!=y->idx)return (x->idx>y->idx)-(x->idx<y->idx);
 return cmp(a,b);
}
static void read_niri_monitor(struct ws*s,struct json_object*w){
    int mon=monitor_named(s->owner.name);
    if(mon<0&&s->owner.name[0]&&monitor_count<MAX_MONITORS){
        mon=monitor_count++;struct monitor*m=&monitors[mon];memset(m,0,sizeof *m);
        m->id=-1;snprintf(m->name,sizeof m->name,"%s",s->owner.name);
    }
    if(mon<0)return;
    if(yes(w,"is_active")){monitors[mon].has_active=true;monitors[mon].active=s->id;}
    if(s->active)monitors[mon].focused=true;
}
static void read_ws(struct json_object*a,long long active,bool is_niri){
    count=0;view_revision++;
    if(is_niri){monitor_count=0;monitor_kind=1;}
    if(!a||!json_object_is_type(a,json_type_array))return;
    size_t n=json_object_array_length(a);
    for(size_t i=0;i<n && count<MAX_WS;i++){
        struct json_object*w=json_object_array_get_idx(a,i);long long id=num(w,"id");
        if(id<=0)continue;struct ws*s=&workspaces[count++];s->id=id;read_owner(&s->owner,is_niri?NULL:w);
        s->idx=is_niri?num(w,"idx"):id;
        if(is_niri){
            const char*output=str(w,"output");
            if(strlen(output)<sizeof s->owner.name)snprintf(s->owner.name,sizeof s->owner.name,"%s",output);
        }
        snprintf(s->label,sizeof s->label,"%lld",s->idx);s->active=is_niri?yes(w,"is_focused"):id==active;
        if(is_niri)read_niri_monitor(s,w);
    }qsort(workspaces,count,sizeof workspaces[0],is_niri?cmp_niri:cmp);
}
static void read_tasks(struct json_object*a,const char*active){
    struct task old[64];int old_count=nt;memcpy(old,tasks,sizeof old);nt=0;task_revision++;view_revision++;
    int32_t ranks[64],order[64];
    task_snapshot_valid=a&&json_object_is_type(a,json_type_array);if(!task_snapshot_valid)return;
    for(size_t i=0;i<json_object_array_length(a)&&nt<64;i++){
       struct json_object*v=json_object_array_get_idx(a,i);const char*addr=str(v,"address");
       if(!address_ok(addr)||!yes(v,"mapped")||yes(v,"hidden"))continue;
       bool duplicate=false;for(int j=0;j<nt;j++)if(!strcmp(addr,tasks[j].address))duplicate=true;if(duplicate)continue;
       struct task*t=&tasks[nt++];memset(t,0,sizeof *t);read_owner(&t->owner,v);t->has_workspace=int_field(field(v,"workspace"),"id",&t->workspace);snprintf(t->address,sizeof t->address,"%s",addr);
       snprintf(t->title,sizeof t->title,"%s",str(v,"title"));snprintf(t->class_name,sizeof t->class_name,"%s",str(v,"class"));
       snprintf(t->initial_class,sizeof t->initial_class,"%s",str(v,"initialClass"));
       t->active=!strcmp(addr,active);int rank=-1;for(int j=0;j<old_count;j++)if(!strcmp(old[j].address,addr)){rank=j;break;}
       ranks[nt-1]=rank;t->urgent=sangui_shm_service_task_urgent(t->active,field(v,"urgent")!=NULL,yes(v,"urgent"),rank>=0&&old[rank].urgent);
    }
    if(sangui_shm_service_stable_order(ranks,nt,order,64)==nt){
        memcpy(old,tasks,nt*sizeof tasks[0]);for(int i=0;i<nt;i++)tasks[i]=old[order[i]];
    }
}
static uint64_t monotonic_ms(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (uint64_t)t.tv_sec*1000+t.tv_nsec/1000000;}
static bool read_wm_layout(struct json_object*a){
    const char*l=str(a,"tiledLayout");if(!*l)l=str(a,"layout");
    if(!strcmp(l,"unknown")||strlen(l)>=sizeof wm_layout)l="";
    bool changed=strcmp(wm_layout,l)!=0;snprintf(wm_layout,sizeof wm_layout,"%s",l);layout_checked=monotonic_ms();return changed;
}
static bool mark_urgent(const char*wire){
 size_t len=strlen(wire);
 for(int i=0;i<nt;i++)if(!tasks[i].active&&!tasks[i].urgent&&sangui_shm_service_address_equal((const uint8_t*)wire,len,(const uint8_t*)tasks[i].address,strlen(tasks[i].address))){tasks[i].urgent=true;task_revision++;return true;}
 return false;
}
static unsigned hypr_refresh_flags(const char*line){return (unsigned)sangui_shm_service_hypr_flags((const uint8_t*)line,strlen(line));}
static bool layout_poll_due(uint64_t now,uint64_t last,bool hook){return sangui_shm_service_layout_poll(now,last,hook);}
static int refresh_layout(bool hook){
 layout_checked=monotonic_ms();
 struct json_object*a=request(hyprpath,"j/activeworkspace",false);if(!a)return 0;
 bool changed=read_wm_layout(a);json_object_put(a);if(hook)layout_event_seen=true;return changed;
}
/* Existing activelayout/config events already request devices. Cache the
 * observed label and action capability without introducing an idle poll. */
static bool keyboard_layout_label(const char*s,size_t cap){
 if(!s||!cap)return false;size_t n=strnlen(s,cap);
 if(!n||n>=cap||n>=sizeof layout)return false;
 memcpy(layout,s,n+1);return true;
}
static void keyboard_snapshot(const InputSnapshot*s){
 layout_cycle_device[0]=0;
 if(!s)return;
 const InputDevice*shown=NULL;
 for(int i=0;i<s->count&&i<INPUT_LIMIT;i++){
   const InputDevice*d=&s->devices[i];
   if(d->kind!=INPUT_KEYBOARD||!*d->active||strnlen(d->active,sizeof d->active)>=sizeof layout)continue;
   if(!shown||d->main==1)shown=d;
   if(d->main==1)break;
 }
 if(!shown||!keyboard_layout_label(shown->active,sizeof shown->active))strcpy(layout,"—");
 InputCycleTarget t;
 if(!input_cycle_target(s,&t)&&keyboard_layout_label(t.active,sizeof t.active)){
   snprintf(layout_cycle_device,sizeof layout_cycle_device,"%s",t.name);
 }
}
static bool hypr_refresh(unsigned flags){
    bool changed=(flags&7)!=0;
    if(flags&1){
    task_snapshot_valid=false;
    struct json_object*win=request(hyprpath,"j/activewindow",false);
    snprintf(title,sizeof title,"%s",str(win,"title"));
    struct json_object*c=request(hyprpath,"j/clients",false);if(c){if(json_object_is_type(c,json_type_array))read_tasks(c,str(win,"address"));json_object_put(c);}
    if(win)json_object_put(win);}
    if(flags&2){struct json_object*m=request(hyprpath,"j/monitors",false);
    read_monitors(m);if(m)json_object_put(m);
    struct json_object*a=request(hyprpath,"j/activeworkspace",false);
    struct json_object*w=request(hyprpath,"j/workspaces",false);
    if(w)read_ws(w,num(a,"id"),false);
    if(a){changed|=read_wm_layout(a);if(flags&8)layout_event_seen=true;}
    if(a)json_object_put(a);if(w)json_object_put(w);}
    else if(flags&8)changed|=refresh_layout(true);
    if(flags&4){InputSnapshot snapshot;
      if(*hyprpath&&!input_devices_load(&snapshot))keyboard_snapshot(&snapshot);
      else keyboard_snapshot(NULL);}
    return changed;
}
static struct json_object *layouts;
static void niri_layout(long long idx){
    snprintf(layout,sizeof layout,"—");
    if(layouts && json_object_is_type(layouts,json_type_array)&&idx>=0 &&(size_t)idx<json_object_array_length(layouts)){
        const char*l=json_object_get_string(json_object_array_get_idx(layouts,(size_t)idx));if(l)snprintf(layout,sizeof layout,"%s",l);
    }
}
static void update_title(void){title[0]=0;for(int i=0;i<nw;i++)if(windows[i].id==focused)snprintf(title,sizeof title,"%s",windows[i].title);}
/* Backend-tagged task IDs are opaque to the UI; never pass them into Hyprland. */
static bool ipc_numeric_task_id(const char *token,const char *prefix,long long *out){
    if(!token||!prefix||!out)return false;size_t n=strlen(prefix);if(strncmp(token,prefix,n))return false;
    const char *p=token+n;if(*p<'1'||*p>'9')return false;
    for(const char*q=p;*q;q++)if(*q<'0'||*q>'9')return false;
    errno=0;char*end=NULL;long long id=strtoll(p,&end,10);if(errno||*end||id<=0)return false;*out=id;return true;
}
static bool niri_id(struct json_object*o,const char*key,long long*out){
    if(!int_field(o,key,out)||*out<=0)return false;return json_object_get_uint64(field(o,key))==(uint64_t)*out;
}
static bool niri_read_window(struct json_object*w,bool snapshot){
    long long id;if(!niri_id(w,"id",&id))return false;int i=0;
    while(i<nw&&windows[i].id!=id)i++;if(i==nw){if(nw>=128)return false;nw++;}else if(snapshot)return false;
    struct niri_window *v=&windows[i];memset(v,0,sizeof *v);v->id=id;
    v->has_workspace=niri_id(w,"workspace_id",&v->workspace);
    v->urgent=yes(w,"is_urgent");
    struct json_object*t=field(w,"title"),*app=field(w,"app_id");
    if(t&&json_object_is_type(t,json_type_string))snprintf(v->title,sizeof v->title,"%s",json_object_get_string(t));
    if(app&&json_object_is_type(app,json_type_string))snprintf(v->app_id,sizeof v->app_id,"%s",json_object_get_string(app));
    if(yes(w,"is_focused"))focused=id;else if(focused==id)focused=0;return true;
}
static void niri_project_tasks(void){
    update_title();task_revision++;view_revision++;nt=0;task_snapshot_valid=niri_windows_valid&&niri_workspaces_valid&&nw<=64;
    if(!task_snapshot_valid)return;
    for(int i=0;i<nw;i++){
        struct task*t=&tasks[nt++];struct niri_window *v=&windows[i];memset(t,0,sizeof *t);
        snprintf(t->address,sizeof t->address,"niri:%lld",v->id);
        snprintf(t->title,sizeof t->title,"%s",v->title);snprintf(t->class_name,sizeof t->class_name,"%s",v->app_id);
        t->has_workspace=v->has_workspace;t->workspace=v->workspace;t->active=v->id==focused;t->urgent=v->urgent&&!t->active;
    }
}
static bool niri_activate_workspace(struct json_object*v){
    long long id=num(v,"id");int mon=-1;
    for(int i=0;i<count;i++)if(workspaces[i].id==id){mon=owner_monitor(&workspaces[i].owner);break;}
    if(mon>=0){monitors[mon].has_active=true;monitors[mon].active=id;}
    bool focus=yes(v,"focused");
    if(focus){
        for(int i=0;i<count;i++)workspaces[i].active=workspaces[i].id==id;
        for(int i=0;i<monitor_count;i++)monitors[i].focused=i==mon;
    }
    if(mon>=0||focus){view_revision++;return true;}
    return false;
}
static void niri_invalidate_windows(void){niri_stream_invalid=true;niri_windows_valid=niri_workspaces_valid=false;nw=0;focused=0;niri_project_tasks();}
static bool niri_event(const char*line){
    struct json_object*o=niri_json(line,strlen(line)),*v;
    if(!o||!json_object_is_type(o,json_type_object)){if(o)json_object_put(o);niri_invalidate_windows();return true;}
    bool changed=true;
    if((v=field(o,"WorkspacesChanged"))){struct json_object*a=field(v,"workspaces");niri_workspaces_valid=a&&json_object_is_type(a,json_type_array)&&json_object_array_length(a)<=MAX_WS;
        if(niri_workspaces_valid){for(size_t i=0;i<json_object_array_length(a);i++){struct json_object*w=json_object_array_get_idx(a,i);long long id,idx;if(!niri_id(w,"id",&id)||!int_field(w,"idx",&idx)||idx<1||idx>255){niri_workspaces_valid=false;break;}for(size_t j=0;j<i;j++)if(num(json_object_array_get_idx(a,j),"id")==id)niri_workspaces_valid=false;}}
        if(!niri_workspaces_valid){count=monitor_count=0;niri_invalidate_windows();}else {read_ws(a,0,true);if(niri_windows_valid)niri_project_tasks();}}
    else if((v=field(o,"WorkspaceActivated")))changed=niri_activate_workspace(v);
    else if((v=field(o,"KeyboardLayoutsChanged"))){
        struct json_object*k=field(v,"keyboard_layouts");if(layouts)json_object_put(layouts);layouts=field(k,"names");if(layouts)json_object_get(layouts);niri_layout(num(k,"current_idx"));
    }else if((v=field(o,"KeyboardLayoutSwitched")))niri_layout(num(v,"idx"));
    else if((v=field(o,"WindowsChanged"))){
        struct json_object*a=field(v,"windows");nw=0;focused=0;
        niri_windows_valid=a&&json_object_is_type(a,json_type_array)&&json_object_array_length(a)<=128;
        if(niri_windows_valid)for(size_t i=0;i<json_object_array_length(a);i++)if(!niri_read_window(json_object_array_get_idx(a,i),true)){niri_windows_valid=false;break;}
        if(!niri_windows_valid)niri_invalidate_windows();else niri_project_tasks();
    }else if((v=field(o,"WindowOpenedOrChanged"))){if(niri_windows_valid&&!niri_read_window(field(v,"window"),false))niri_invalidate_windows();else niri_project_tasks();}
    else if((v=field(o,"WindowFocusChanged"))){long long id=0;struct json_object*value=NULL;if(!json_object_object_get_ex(v,"id",&value)||(value&&!niri_id(v,"id",&id)))niri_invalidate_windows();else {focused=id;niri_project_tasks();}}
    else if((v=field(o,"WindowUrgencyChanged"))){long long id;if(niri_id(v,"id",&id))for(int i=0;i<nw;i++)if(windows[i].id==id){windows[i].urgent=yes(v,"urgent");break;}niri_project_tasks();}
    else if((v=field(o,"WindowClosed"))){long long id=0;if(!niri_id(v,"id",&id))niri_invalidate_windows();else {for(int i=0;i<nw;i++)if(windows[i].id==id){memmove(&windows[i],&windows[i+1],(size_t)(nw-i-1)*sizeof windows[0]);nw--;break;}if(focused==id)focused=0;niri_project_tasks();}}
    else changed=false;
    json_object_put(o);return changed;
}
#include "ipc_mango.inc"
int ipc_open(void){
    if(eventfd>=0)return eventfd;
    retry_at=0;kind=0;niri_identity_valid=false;
    const char*n=getenv("NIRI_SOCKET"),*h=getenv("HYPRLAND_INSTANCE_SIGNATURE"),*r=getenv("XDG_RUNTIME_DIR"),*m=getenv("MANGO_INSTANCE_SIGNATURE");
    if(m&&*m){if((n&&*n)||(h&&*h))return -1;kind=3;eventfd=mango_start(m);if(eventfd<0)retry_at=monotonic_ms()+1000;return eventfd;}
    if(n&&*n&&!(h&&*h)&&strlen(n)<sizeof niri){kind=1;strcpy(niri,n);eventfd=dial_niri(niri,true);if(eventfd>=0){const char*q="\"EventStream\"\n";if(send(eventfd,q,strlen(q),MSG_NOSIGNAL)!=(ssize_t)strlen(q)){close(eventfd);eventfd=-1;}else shutdown(eventfd,SHUT_WR);}}
    else if(h&&*h&&r&&*r&&!(n&&*n)){
        char path[108];int len=snprintf(hyprpath,sizeof hyprpath,"%s/hypr/%s/.socket.sock",r,h);
        if(len<=0||len>=(int)sizeof hyprpath)return -1;
        len=snprintf(path,sizeof path,"%s/hypr/%s/.socket2.sock",r,h);if(len<=0||len>=(int)sizeof path)return -1;
        kind=2;eventfd=dial(path);if(eventfd>=0)hypr_refresh(7);
    }
    if(eventfd>=0)fcntl(eventfd,F_SETFL,fcntl(eventfd,F_GETFL)|O_NONBLOCK);
    else if(kind)retry_at=monotonic_ms()+1000;
    return eventfd;
}
int ipc_fd(void){return eventfd;}
int ipc_timeout(int timeout){
    if(!retry_at)return timeout;
    uint64_t now=monotonic_ms();int left=retry_at>now?(int)(retry_at-now):0;
    return timeout<0||left<timeout?left:timeout;
}
static int ipc_lost(void){
    ipc_close();
    if(kind)retry_at=monotonic_ms()+1000;
    return 1;
}
int ipc_events(void){
    if(eventfd<0)return retry_at&&monotonic_ms()>=retry_at&&ipc_open()>=0;
    if(kind==3){int r=mango_drain();if(r<0)return ipc_lost();if(!r)return 0;task_revision++;view_revision++;if(!mango_commit()){count=nt=monitor_count=0;task_snapshot_valid=false;title[0]=wm_layout[0]=0;strcpy(layout,"—");}return 1;}
    bool changed=false;unsigned refresh=0;char urgent[64][40];int nu=0;
    for(int rounds=0;rounds<8;rounds++){
        if(used==sizeof eventbuf-1)return ipc_lost();
        ssize_t n=read(eventfd,eventbuf+used,sizeof eventbuf-1-used);
        if(n<0&&(errno==EAGAIN||errno==EWOULDBLOCK||errno==EINTR))break;
        if(n<=0)return ipc_lost();
        used+=(size_t)n;eventbuf[used]=0;char*start=eventbuf,*end;
        while((end=memchr(start,'\n',used-(size_t)(start-eventbuf)))){
          *end=0;if(kind==1){if(memchr(start,0,(size_t)(end-start)))return ipc_lost();changed |= niri_event(start);if(niri_stream_invalid)return ipc_lost();}
          else if(!strncmp(start,"urgent>>",8)&&nu<64){snprintf(urgent[nu++],40,"%s",start+8);}
          else {unsigned f=hypr_refresh_flags(start);
            /* A visibility/membership event invalidates prior UI captures
               even when the subsequent compositor snapshot request fails. */
            if(f&3)view_revision++;
            if(f&1){task_revision++;task_snapshot_valid=false;}
            if(f==7){layout_event_seen=false;refresh&=~8u;}refresh|=f;}
          start=end+1;
        }
        size_t remain=used-(size_t)(start-eventbuf);memmove(eventbuf,start,remain);used=remain;
    }
    if(refresh)changed|=hypr_refresh(refresh);for(int i=0;i<nu;i++)changed|=mark_urgent(urgent[i]);return changed;
}
void ipc_close(void){mango_close();if(eventfd>=0)close(eventfd);eventfd=-1;retry_at=0;count=0;monitor_count=0;monitor_kind=0;view_name[0]=0;view_revision++;used=0;nw=0;niri_windows_valid=niri_workspaces_valid=niri_stream_invalid=niri_identity_valid=false;focused=0;nt=0;task_revision++;task_snapshot_valid=false;wm_layout[0]=0;layout_checked=0;layout_event_seen=false;title[0]=0;strcpy(layout,"—");layout_cycle_device[0]=0;if(layouts)json_object_put(layouts);layouts=NULL;}
int ipc_layout_tick(void){
    if(kind!=2||eventfd<0||!layout_poll_due(monotonic_ms(),layout_checked,layout_event_seen))return 0;
    return refresh_layout(false);
}
int ipc_layout_refresh(void){return kind==2&&eventfd>=0?refresh_layout(false):0;}
static bool ws_visible(int i,int mon){
 if(kind==3&&*view_name&&mon<0)return false;
 return sangui_shm_service_ws_visible(mon,mon<0?-1:owner_monitor(&workspaces[i].owner));
}
static int ws_view_index(int i){
 if(i<0)return -1;
 int mon=selected_monitor();for(int j=0;j<count;j++)if(ws_visible(j,mon)&&i--==0)return j;
 return -1;
}
int ipc_count(void){int mon=selected_monitor(),n=0;for(int i=0;i<count;i++)if(ws_visible(i,mon))n++;return n;}
int ipc_active(int i){
 int j=ws_view_index(i);if(j<0)return 0;
 if(kind==3)return workspaces[j].active;
 int mon=selected_monitor();
 return sangui_shm_service_ws_active(mon,workspaces[j].active,mon>=0&&monitors[mon].has_active,workspaces[j].id,mon>=0?monitors[mon].active:0);
}
const char*ipc_label(int i){int j=ws_view_index(i);return j>=0?workspaces[j].label:"";}
static int task_monitor(int i){
 if(i<0||i>=nt)return -1;
 int mon=owner_monitor(&tasks[i].owner);if(mon>=0)return mon;
 if(tasks[i].has_workspace)for(int j=0;j<count;j++)if(workspaces[j].id==tasks[i].workspace)return owner_monitor(&workspaces[j].owner);
 return -1;
}
int ipc_task_on_output(int i){
 if(i<0||i>=nt)return 0;int selected=selected_monitor();
 if((kind==1||kind==3)&&*view_name&&selected<0)return 0;
 if(kind==1&&selected>=0)return task_monitor(i)==selected;
 return sangui_shm_service_ws_visible(selected,selected<0?-1:task_monitor(i));
}
const char*ipc_layout(void){return layout;}
int ipc_keyboard_layout_cycle_can(void){if(kind==1)return niri_connected()&&layouts&&json_object_is_type(layouts,json_type_array)&&json_object_array_length(layouts)>1&&strcmp(layout,"—");return kind==2&&layout_cycle_device[0]&&ipc_idle_supported();}
int ipc_keyboard_layout_cycle(void){
 if(!ipc_keyboard_layout_cycle_can())return 0;
 if(kind==1){if(ipc_events()||!niri_quiescent()||!ipc_keyboard_layout_cycle_can())return 0;struct json_object*r=request(niri,"{\"Action\":{\"SwitchLayout\":{\"layout\":\"Next\"}}}\n",true);bool handled=niri_action_handled(r);if(r)json_object_put(r);return handled;}
 char expected[sizeof layout_cycle_device];snprintf(expected,sizeof expected,"%s",layout_cycle_device);
 InputCycleTarget observed;int result=input_layout_cycle(expected,&observed);
 layout_cycle_device[0]=0;
 if(input_layout_device_name(observed.name)&&keyboard_layout_label(observed.active,sizeof observed.active)){
   snprintf(layout_cycle_device,sizeof layout_cycle_device,"%s",observed.name);
 }else snprintf(layout,sizeof layout,"—");
 return result==1;
}

int ipc_task_active_on_output(int i){
 if(!ipc_task_active(i))return 0;int selected=selected_monitor();
 return sangui_shm_service_task_active(1,selected,selected<0?-1:task_monitor(i),selected>=0&&monitors[selected].focused);
}
static bool hypr_dispatch(const char*q){
 int fd=dial(hyprpath);if(fd<0)return false;ssize_t n=send(fd,q,strlen(q),MSG_NOSIGNAL);shutdown(fd,SHUT_WR);
 char b[128];ssize_t got=read(fd,b,sizeof b);close(fd);return n>0&&got>=2&&!memcmp(b,"ok",2);
}
int ipc_idle_supported(void){
 if(kind!=2||!hyprpath[0]||eventfd<0)return 0;
 struct pollfd p={.fd=eventfd,.events=POLLIN|POLLRDHUP};int rc=poll(&p,1,0);
 if(rc<0||p.revents&(POLLHUP|POLLRDHUP|POLLERR|POLLNVAL))return 0;
 if(p.revents&POLLIN){char c;ssize_t n=recv(eventfd,&c,1,MSG_DONTWAIT|MSG_PEEK);
   if(n==0||(n<0&&(errno!=EAGAIN&&errno!=EWOULDBLOCK)))return 0;}
 return 1;
}
int ipc_idle_dpms(int on){
 if(kind!=2||!hyprpath[0]||(!on&&!ipc_idle_supported()))return -1;
 if(hypr_dispatch(on?"/dispatch hl.dsp.dpms({ action = \"enable\" })":"/dispatch hl.dsp.dpms({ action = \"disable\" })"))return 0;
 if(!on&&!ipc_idle_supported())return -1;
 return hypr_dispatch(on?"/dispatch dpms on":"/dispatch dpms off")?0:-1;
}
static bool niri_action_handled(struct json_object*r){
    struct json_object*ok=field(r,"Ok");
    return json_object_is_type(r,json_type_object)&&json_object_object_length(r)==1&&
        json_object_is_type(ok,json_type_string)&&json_object_get_string_len(ok)==sizeof("Handled")-1&&
        !strcmp(json_object_get_string(ok),"Handled");
}
int ipc_workspace_read_only(void){return kind==3;}
int ipc_focus(int i){
    i=ws_view_index(i);if(i<0)return -1;if(kind==3)return -1;char q[180];
    if(kind==1){
        unsigned rev=view_revision;if(!niri_workspaces_valid||!niri_connected())return -1;ipc_events();if(rev!=view_revision||!niri_quiescent())return -1;
        snprintf(q,sizeof q,"{\"Action\":{\"FocusWorkspace\":{\"reference\":{\"Id\":%lld}}}}\n",workspaces[i].id);
        struct json_object*r=request(niri,q,true);bool handled=niri_action_handled(r);
        if(r)json_object_put(r);
        return handled?0:-1;
    }
    if(kind==2){snprintf(q,sizeof q,"/dispatch hl.dsp.focus({ workspace = \"%lld\" })",workspaces[i].id);if(hypr_dispatch(q))return 0;
      snprintf(q,sizeof q,"/dispatch workspace %lld",workspaces[i].id);return hypr_dispatch(q)?0:-1;}
    return -1;
}

const char *ipc_title(void){int m=selected_monitor();return m<0||monitors[m].focused?title:"";}
void ipc_preview(void){
    /* Explicit visual fixture invoked only by --preview, never in the live bar. */
    niri_event("{\"WorkspacesChanged\":{\"workspaces\":[{\"id\":1,\"idx\":1},{\"id\":2,\"idx\":2,\"is_focused\":true},{\"id\":3,\"idx\":3}]}}");
    snprintf(layout,sizeof layout,"English (US)");
    snprintf(title,sizeof title,"Preview · Sangui");
    snprintf(wm_layout,sizeof wm_layout,"scrolling");
    /* Explicit fixture only: never claim these are live app windows. */
    struct json_object*a=json_tokener_parse("[{\"address\":\"0x1\",\"mapped\":true,\"class\":\"blender\",\"title\":\"Preview: Blender\"},{\"address\":\"0x2\",\"mapped\":true,\"class\":\"chromium\",\"title\":\"Preview: Browser\"}]");
    read_tasks(a,"0x1");json_object_put(a);
}

const char *ipc_wm_layout(void){int m=selected_monitor();return m<0||monitors[m].focused?wm_layout:"";}
int ipc_task_count(void){return nt;}
const char *ipc_task_title(int i){return i>=0&&i<nt?tasks[i].title:"";}
const char *ipc_task_class(int i){return i>=0&&i<nt?tasks[i].class_name:"";}
int ipc_task_active(int i){return i>=0&&i<nt&&tasks[i].active;}
int ipc_task_urgent(int i){return i>=0&&i<nt&&tasks[i].urgent;}
void ipc_preview_attention(void){if(nt>2&&!tasks[2].active){tasks[2].urgent=true;snprintf(tasks[2].class_name,sizeof tasks[2].class_name,"gimp");snprintf(tasks[2].title,sizeof tasks[2].title,"Preview: attention");task_revision++;}}
const char *ipc_task_address(int i){return i>=0&&i<nt?tasks[i].address:"";}
const char *ipc_task_initial_class(int i){return i>=0&&i<nt?tasks[i].initial_class:"";}
unsigned ipc_task_revision(void){return task_revision;}
int ipc_task_snapshot_valid(void){return task_snapshot_valid;}
int ipc_task_index(const char*address){
 long long id;if((kind==1||kind==3)?(!task_snapshot_valid||!ipc_numeric_task_id(address,kind==1?"niri:":"mango:",&id)):!address_ok(address))return -1;for(int i=0;i<nt;i++)if(!strcmp(address,tasks[i].address))return i;return -1;
}
static bool niri_connected(void){
 if(kind!=1||eventfd<0)return false;struct pollfd p={.fd=eventfd,.events=POLLIN|POLLRDHUP};int rc=poll(&p,1,0);return rc>=0&&!(p.revents&(POLLHUP|POLLRDHUP|POLLERR|POLLNVAL));
}
static bool niri_quiescent(void){
 if(kind!=1||eventfd<0||used||!niri_identity_valid||niri_stream_invalid||!niri_workspaces_valid||!niri_windows_valid)return false;
 struct pollfd p={.fd=eventfd,.events=POLLIN|POLLRDHUP};return poll(&p,1,0)==0;
}
static int niri_task_action(const char*token,bool close_window){
 unsigned rev=task_revision;if(!niri_connected())return -1;ipc_events();if(rev!=task_revision||!niri_quiescent())return -1;
 long long id;if(ipc_task_index(token)<0||!ipc_numeric_task_id(token,"niri:",&id))return -1;
 char q[120];snprintf(q,sizeof q,"{\"Action\":{\"%s\":{\"id\":%lld}}}\n",close_window?"CloseWindow":"FocusWindow",id);
 struct json_object*r=request(niri,q,true);bool handled=niri_action_handled(r);if(r)json_object_put(r);return handled?0:-1;
}
int ipc_task_focus_address(const char*address){
    if(kind==1)return niri_task_action(address,false);
    if(kind==3)return mango_task_action(address,false);
    if(kind!=2||ipc_task_index(address)<0)return -1;
    char q[180];snprintf(q,sizeof q,"/dispatch hl.dsp.focus({ window = \"address:%s\" })",address);if(hypr_dispatch(q))return 0;
    snprintf(q,sizeof q,"/dispatch focuswindow address:%s",address);return hypr_dispatch(q)?0:-1;
}
int ipc_task_close_address(const char*address){
    if(kind==1)return niri_task_action(address,true);
    if(kind==3)return mango_task_action(address,true);
    if(kind!=2||ipc_task_index(address)<0)return -1;
    char q[180];snprintf(q,sizeof q,"/dispatch hl.dsp.window.close({ window = \"address:%s\" })",address);if(hypr_dispatch(q))return 0;
    snprintf(q,sizeof q,"/dispatch closewindow address:%s",address);return hypr_dispatch(q)?0:-1;
}
int ipc_task_focus(int i){return ipc_task_focus_address(ipc_task_address(i));}

void ipc_preview_count(int count){
 ipc_preview();task_revision++;if(count<0)count=0;if(count>64)count=64;nt=count;
 for(int i=0;i<nt;i++){memset(&tasks[i],0,sizeof tasks[i]);snprintf(tasks[i].address,sizeof tasks[i].address,"0x%x",i+1);snprintf(tasks[i].title,sizeof tasks[i].title,"Preview: App %d",i+1);snprintf(tasks[i].class_name,sizeof tasks[i].class_name,"%s",i%2?"chromium":"blender");tasks[i].initial_class[0]=0;tasks[i].active=i==0;tasks[i].urgent=false;}
}

void ipc_preview_drag(void){
 ipc_preview_count(3);snprintf(tasks[2].class_name,sizeof tasks[2].class_name,"firefox");
}

void ipc_preview_group(void){
 ipc_preview_count(3);for(int i=0;i<nt;i++){snprintf(tasks[i].class_name,sizeof tasks[i].class_name,"sangui.settings");snprintf(tasks[i].title,sizeof tasks[i].title,"Fixture window %d",i+1);}
}

int ipc_overview_supported(void){return kind==2&&eventfd>=0;}
int ipc_overview_count(void){return count;}
long long ipc_overview_id(int i){return i>=0&&i<count?workspaces[i].id:0;}
static int overview_ws_index(long long id){
 if(id<=0)return -1;
 for(int i=0;i<count;i++)if(workspaces[i].id==id)return i;
 return -1;
}
const char *ipc_overview_monitor(int i){
 int m=i>=0&&i<count?owner_monitor(&workspaces[i].owner):-1;
 return m>=0?monitors[m].name:"";
}
int ipc_overview_active(int i){
 int m=i>=0&&i<count?owner_monitor(&workspaces[i].owner):-1;
 return m>=0&&monitors[m].has_active&&monitors[m].active==workspaces[i].id;
}
long long ipc_overview_task_workspace(int i){
 return i>=0&&i<nt&&tasks[i].has_workspace&&overview_ws_index(tasks[i].workspace)>=0?tasks[i].workspace:0;
}
int ipc_overview_task_visible(int i){
 int w=overview_ws_index(ipc_overview_task_workspace(i));
 return w>=0&&ipc_overview_active(w)&&task_monitor(i)==owner_monitor(&workspaces[w].owner);
}
static int cursor_coordinates(struct json_object*reply,double*x,double*y){
 struct json_object*a=field(reply,"x"),*b=field(reply,"y");
 if(!a||!b||!(json_object_is_type(a,json_type_int)||json_object_is_type(a,json_type_double))||!(json_object_is_type(b,json_type_int)||json_object_is_type(b,json_type_double)))return 0;
 double xx=json_object_get_double(a),yy=json_object_get_double(b);
 if(!isfinite(xx)||!isfinite(yy)||fabs(xx)>100000000.0||fabs(yy)>100000000.0)return 0;
 *x=xx;*y=yy;return 1;
}
int ipc_cursor_position(double*x,double*y){
 if(!x||!y||(kind!=2&&kind!=3)||eventfd<0)return 0;
 if(kind==3){if(!mango_ready())return 0;struct json_object*r=mango_request("get cursorpos\n");int ok=cursor_coordinates(r,x,y);if(r)json_object_put(r);return ok;}
 struct json_object*a=request(hyprpath,"j/cursorpos",false);if(!a)return 0;
 int ok=cursor_coordinates(a,x,y);json_object_put(a);return ok;
}
const char *ipc_overview_focused_monitor(void){
 for(int i=0;i<monitor_count;i++)if(monitors[i].focused)return monitors[i].name;
 return "";
}
/* A capture must be visible both in the observed snapshot and fresh
 * compositor replies. Unknown or contradictory metadata fails closed. */
static bool overview_fresh_visible(struct json_object*c,struct json_object*m,const char*address,long long workspace){
 if(!json_object_is_type(c,json_type_array)||!json_object_is_type(m,json_type_array))return false;
 long long monitor=-1;bool found=false;
 for(size_t i=0;i<json_object_array_length(c);i++){
   struct json_object*v=json_object_array_get_idx(c,i);long long ws=0;
   if(strcmp(str(v,"address"),address))continue;
   if(found||!yes(v,"mapped")||yes(v,"hidden")||!int_field(field(v,"workspace"),"id",&ws)||ws!=workspace||
      !int_field(v,"monitor",&monitor)||monitor<0)return false;
   found=true;
 }
 if(!found)return false;
 /* A fullscreen peer can conceal otherwise mapped windows; do not capture
    those pixels just because the regular workspace is active. */
 for(size_t i=0;i<json_object_array_length(c);i++){
   struct json_object*v=json_object_array_get_idx(c,i);long long ws=0,mon=-1;
   if(strcmp(str(v,"address"),address)&&yes(v,"mapped")&&!yes(v,"hidden")&&
      int_field(field(v,"workspace"),"id",&ws)&&ws==workspace&&int_field(v,"monitor",&mon)&&mon==monitor&&yes(v,"fullscreen"))return false;
 }
 for(size_t i=0;i<json_object_array_length(m);i++){
   struct json_object*v=json_object_array_get_idx(m,i);long long id=-1,ws=0,special=-1;
   if(int_field(v,"id",&id)&&id==monitor&&!yes(v,"disabled")&&int_field(field(v,"activeWorkspace"),"id",&ws)&&ws==workspace&&
      int_field(field(v,"specialWorkspace"),"id",&special)&&special==0)return true;
 }
 return false;
}
int ipc_overview_capture_valid(int index,unsigned revision){
 if(!ipc_overview_supported()||revision!=view_revision||!ipc_overview_task_visible(index))return 0;
 char address[40];snprintf(address,sizeof address,"%s",ipc_task_address(index));long long workspace=ipc_overview_task_workspace(index);
 struct json_object*c=request(hyprpath,"j/clients",false),*m=request(hyprpath,"j/monitors",false);
 bool ok=overview_fresh_visible(c,m,address,workspace);
 if(c)json_object_put(c);if(m)json_object_put(m);
 ipc_events();
 return ok&&ipc_overview_supported()&&revision==view_revision&&ipc_overview_task_visible(index);
}
static bool overview_move_valid(const char *address,long long source,long long target,unsigned revision){
 return revision==view_revision&&address_ok(address)&&source>0&&target>0&&source!=target&&
        overview_ws_index(target)>=0&&ipc_overview_task_workspace(ipc_task_index(address))==source;
}
/* Refresh queued events and then confirm membership against fresh bounded replies,
 * without treating an incomplete IPC reply as permission to act. */
int ipc_overview_move(const char *address,long long source,long long target,unsigned revision){
 if(!ipc_overview_supported()||!overview_move_valid(address,source,target,revision))return -1;
 ipc_events();
 if(!ipc_overview_supported()||!overview_move_valid(address,source,target,revision))return -1;
 struct json_object*c=request(hyprpath,"j/clients",false),*w=request(hyprpath,"j/workspaces",false);
 bool member=false,destination=false;
 if(c&&json_object_is_type(c,json_type_array))for(size_t i=0;i<json_object_array_length(c);i++){
   struct json_object*v=json_object_array_get_idx(c,i);long long id=0;
   if(!strcmp(str(v,"address"),address)&&yes(v,"mapped")&&!yes(v,"hidden")&&int_field(field(v,"workspace"),"id",&id)&&id==source){member=true;break;}
 }
 if(w&&json_object_is_type(w,json_type_array))for(size_t i=0;i<json_object_array_length(w);i++){
   long long id=0;if(int_field(json_object_array_get_idx(w,i),"id",&id)&&id==target){destination=true;break;}
 }
 if(c)json_object_put(c);if(w)json_object_put(w);
 if(!member||!destination)return -1;
 char q[240];snprintf(q,sizeof q,"/dispatch hl.dsp.window.move({ window = \"address:%s\", workspace = \"%lld\", follow = false })",address,target);
 if(hypr_dispatch(q))return 0;
 snprintf(q,sizeof q,"/dispatch movetoworkspacesilent %lld,address:%s",target,address);
 return hypr_dispatch(q)?0:-1;
}
void ipc_overview_fixture(void){
 ipc_close();kind=2;
 struct json_object*m=json_tokener_parse("[{\"id\":1,\"name\":\"eDP-1\",\"activeWorkspace\":{\"id\":1},\"focused\":true},{\"id\":2,\"name\":\"DP-2\",\"activeWorkspace\":{\"id\":4}}]");
 read_monitors(m);json_object_put(m);
 struct json_object*w=json_tokener_parse("[{\"id\":1,\"monitor\":\"eDP-1\"},{\"id\":2,\"monitor\":\"eDP-1\"},{\"id\":3,\"monitor\":\"eDP-1\"},{\"id\":4,\"monitor\":\"DP-2\"},{\"id\":5,\"monitor\":\"DP-2\"}]");
 read_ws(w,1,false);json_object_put(w);
 struct json_object*c=json_tokener_parse("[{\"address\":\"0x1\",\"mapped\":true,\"monitor\":1,\"workspace\":{\"id\":1},\"class\":\"firefox\",\"title\":\"Documentation\"},{\"address\":\"0x2\",\"mapped\":true,\"monitor\":1,\"workspace\":{\"id\":1},\"class\":\"org.gnome.Nautilus\",\"title\":\"Project files\"},{\"address\":\"0x3\",\"mapped\":true,\"monitor\":1,\"workspace\":{\"id\":2},\"class\":\"code\",\"title\":\"Sangui editor\"},{\"address\":\"0x4\",\"mapped\":true,\"monitor\":2,\"workspace\":{\"id\":4},\"class\":\"kitty\",\"title\":\"Terminal\"},{\"address\":\"0x5\",\"mapped\":true,\"monitor\":2,\"workspace\":{\"id\":4},\"class\":\"org.telegram.desktop\",\"title\":\"Messages\"},{\"address\":\"0x6\",\"mapped\":true,\"monitor\":2,\"workspace\":{\"id\":5},\"class\":\"blender\",\"title\":\"Blender scene\"},{\"address\":\"0x7\",\"mapped\":true,\"hidden\":true,\"workspace\":{\"id\":1}}]");
 read_tasks(c,"0x1");json_object_put(c);
}
