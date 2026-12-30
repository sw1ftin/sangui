/* Mango 0.19.23+ JSON IPC. Protocol verified against upstream
 * 0ad5688fe7013b5fb44854ccdaa1ed76d3f8894c src/ipc/ipc.c.
 * Separate complete monitor/client event streams, one readiness fd. */
#include <sys/epoll.h>
#include <sys/stat.h>
#include <limits.h>
static char mango_path[108];
static dev_t mango_dev;static ino_t mango_ino;
static char mango_foreign_ids[64][128];
static int mango_dial(void){
 struct stat st;if(lstat(mango_path,&st)||!S_ISSOCK(st.st_mode)||st.st_uid!=getuid()||st.st_dev!=mango_dev||st.st_ino!=mango_ino)return -1;
 struct sockaddr_un a={.sun_family=AF_UNIX};snprintf(a.sun_path,sizeof a.sun_path,"%s",mango_path);
 int fd=socket(AF_UNIX,SOCK_STREAM|SOCK_CLOEXEC|SOCK_NONBLOCK,0);if(fd<0)return -1;
 int rc=connect(fd,(struct sockaddr*)&a,sizeof a);if(rc<0&&errno==EINPROGRESS){struct pollfd p={.fd=fd,.events=POLLOUT};int err=0;socklen_t len=sizeof err;if(poll(&p,1,250)>0&&!getsockopt(fd,SOL_SOCKET,SO_ERROR,&err,&len)&&!err)rc=0;}
 struct ucred peer;socklen_t len=sizeof peer;if(rc<0||getsockopt(fd,SOL_SOCKET,SO_PEERCRED,&peer,&len)||peer.uid!=getuid()){close(fd);return -1;}return fd;
}
static struct mango_feed { int fd; size_t len; char buf[262144]; struct json_object *last; } mango_feeds[2]={{.fd=-1},{.fd=-1}};
static void mango_close(void){
 memset(mango_foreign_ids,0,sizeof mango_foreign_ids);
 for(int i=0;i<2;i++){struct mango_feed*f=&mango_feeds[i];if(f->fd>=0)close(f->fd);f->fd=-1;f->len=0;if(f->last)json_object_put(f->last);f->last=NULL;}
}
static struct json_object *mango_parse(const char*s,size_t n){
 if(!n||n>262143||memchr(s,0,n))return NULL;
 struct json_tokener*t=json_tokener_new_ex(32);if(!t)return NULL;
 json_tokener_set_flags(t,JSON_TOKENER_STRICT|JSON_TOKENER_VALIDATE_UTF8);
 struct json_object*v=json_tokener_parse_ex(t,s,(int)n);
 if(json_tokener_get_error(t)!=json_tokener_success||json_tokener_get_parse_end(t)!=n||!json_object_is_type(v,json_type_object)||field(v,"error")){if(v)json_object_put(v);v=NULL;}
 json_tokener_free(t);return v;
}
static struct json_object *mango_request(const char*q){
 int fd=mango_dial();if(fd<0)return NULL;
 char b[262144];size_t n=0;uint64_t deadline=monotonic_ms()+250;struct json_object*r=NULL;
 if(send(fd,q,strlen(q),MSG_NOSIGNAL)!=(ssize_t)strlen(q))goto done;
 while(n<sizeof b-1&&monotonic_ms()<deadline){
  uint64_t now=monotonic_ms();if(now>=deadline)break;int remain=(int)(deadline-now);
  struct pollfd p={.fd=fd,.events=POLLIN};if(poll(&p,1,remain)<=0)break;
  ssize_t got=recv(fd,b+n,sizeof b-1-n,MSG_DONTWAIT);if(got<=0)break;
  n+=(size_t)got;char*nl=memchr(b,'\n',n);if(nl){if((size_t)(nl-b)+1==n)r=mango_parse(b,(size_t)(nl-b));break;}
 }
 done:close(fd);return r;
}
static bool mango_version(const char*s){
 unsigned a,b,c;int n=0;
 return s&&sscanf(s,"%u.%u.%u%n",&a,&b,&c,&n)==3&&n>0&&(!s[n]||s[n]=='-')&&a==0&&b==19&&c>=23;
}
static bool mango_string(struct json_object*o,const char*k,char*out,size_t cap,bool allow_empty){
 struct json_object*v=field(o,k);if(!json_object_is_type(v,json_type_string))return false;
 size_t n=(size_t)json_object_get_string_len(v);const char*s=json_object_get_string(v);
 if(n>=cap||(!allow_empty&&!n)||strlen(s)!=n)return false;memcpy(out,s,n+1);return true;
}
static bool mango_bool(struct json_object*o,const char*k,bool*out){struct json_object*v=field(o,k);if(!json_object_is_type(v,json_type_boolean))return false;*out=json_object_get_boolean(v);return true;}
static bool mango_mask(struct json_object*a,unsigned*mask){
 *mask=0;if(!json_object_is_type(a,json_type_array)||json_object_array_length(a)>32)return false;
 for(size_t i=0;i<json_object_array_length(a);i++){struct json_object*v=json_object_array_get_idx(a,i);if(!json_object_is_type(v,json_type_int))return false;int64_t n=json_object_get_int64(v);if(n<0||n>31||(*mask&(1u<<n)))return false;*mask|=1u<<n;}
 return true;
}
static int mango_start(const char*path){
 struct stat st;if(!path||path[0]!='/'||strlen(path)>=sizeof mango_path||lstat(path,&st)||!S_ISSOCK(st.st_mode)||st.st_uid!=getuid())return -1;
 snprintf(mango_path,sizeof mango_path,"%s",path);mango_dev=st.st_dev;mango_ino=st.st_ino;
 struct json_object*v=mango_request("get version\n");bool ok=v&&mango_version(str(v,"version"));if(v)json_object_put(v);if(!ok)return -1;
 int ep=epoll_create1(EPOLL_CLOEXEC);if(ep<0)return -1;
 const char*commands[]={"watch all-monitors\n","watch all-clients\n"};
 for(int i=0;i<2;i++){
  struct mango_feed*f=&mango_feeds[i];f->fd=mango_dial();if(f->fd<0||send(f->fd,commands[i],strlen(commands[i]),MSG_NOSIGNAL)!=(ssize_t)strlen(commands[i])||fcntl(f->fd,F_SETFL,fcntl(f->fd,F_GETFL)|O_NONBLOCK)<0)goto fail;
  struct epoll_event e={.events=EPOLLIN|EPOLLRDHUP,.data.u32=(unsigned)i};if(epoll_ctl(ep,EPOLL_CTL_ADD,f->fd,&e)<0)goto fail;
 }
 return ep;
 fail:mango_close();close(ep);return -1;
}
/* Return -1 on malformed, overflow or disconnected input, 1 for any new
 * complete typed snapshot, 0 when drained. Partial lines are never exposed. */
static int mango_drain(void){
 int changed=0;struct epoll_event events[2];if(epoll_wait(eventfd,events,2,0)<0&&errno!=EINTR)return -1;
 for(int i=0;i<2;i++){
  struct mango_feed*f=&mango_feeds[i];
  for(int rounds=0;rounds<8;rounds++){
   if(f->len>=sizeof f->buf-1)return -1;
   ssize_t got=recv(f->fd,f->buf+f->len,sizeof f->buf-1-f->len,MSG_DONTWAIT);
   if(got<0&&(errno==EAGAIN||errno==EWOULDBLOCK||errno==EINTR))break;
   if(got<=0)return -1;f->len+=(size_t)got;
   size_t start=0;char*nl;
   while((nl=memchr(f->buf+start,'\n',f->len-start))){
    struct json_object*v=mango_parse(f->buf+start,(size_t)(nl-(f->buf+start)));if(!v)return -1;
    if(!json_object_is_type(field(v,i?"clients":"monitors"),json_type_array)){json_object_put(v);return -1;}
    if(f->last)json_object_put(f->last);f->last=v;changed=1;start=(size_t)(nl-f->buf)+1;
   }
   if(start){memmove(f->buf,f->buf+start,f->len-start);f->len-=start;}
  }
 }
 return changed;
}
static bool mango_commit(void){
 struct json_object*m=field(mango_feeds[0].last,"monitors"),*c=field(mango_feeds[1].last,"clients");
 if(!m||!c)return false;
 size_t nm=json_object_array_length(m),nc=json_object_array_length(c);if(nm>MAX_MONITORS||nc>64)return false;
 struct monitor mons[MAX_MONITORS]={0};struct ws ws[MAX_MANGO_WS]={0};struct task wins[64]={0};char foreign_ids[64][128]={0};int n=0,ntmp=0,focused_mon=-1;char new_title[256]="",new_layout[128]="—",new_wm[32]="";
 for(size_t i=0;i<nm;i++){
  struct json_object*v=json_object_array_get_idx(m,i);bool active;unsigned mask;
  if(!mango_string(v,"name",mons[i].name,sizeof mons[i].name,false)||!mango_bool(v,"active",&active)||!mango_mask(field(v,"active_tags"),&mask))return false;
  for(size_t j=0;j<i;j++)if(!strcmp(mons[i].name,mons[j].name))return false;
  mons[i].id=(long long)i+1;mons[i].focused=active;
  if(active){if(focused_mon>=0)return false;focused_mon=(int)i;if(!mango_string(v,"keyboardlayout",new_layout,sizeof new_layout,true)||!mango_string(v,"layout_symbol",new_wm,sizeof new_wm,true))return false;}
  struct json_object*a=field(v,"tags");if(!json_object_is_type(a,json_type_array)||json_object_array_length(a)>31)return false;
  unsigned seen=0;for(size_t j=0;j<json_object_array_length(a);j++){
   long long idx;bool on;struct json_object*t=json_object_array_get_idx(a,j);
   if(n>=MAX_MANGO_WS||!int_field(t,"index",&idx)||idx<1||idx>31||!mango_bool(t,"is_active",&on)||(seen&(1u<<idx)))return false;
   seen|=1u<<idx;struct ws*w=&ws[n++];w->id=idx;w->idx=idx;w->active=on;snprintf(w->label,sizeof w->label,"%lld",idx);memcpy(w->owner.name,mons[i].name,sizeof w->owner.name);
  }
  if(mask&~(seen|1u))return false;
 }
 for(size_t i=0;i<nc;i++){
  struct json_object*v=json_object_array_get_idx(c,i);long long id;unsigned tags;bool focus,urgent,visible;struct task*t=&wins[ntmp];
  if(!int_field(v,"id",&id)||id<=0||id>INT_MAX||!mango_string(v,"monitor",t->owner.name,sizeof t->owner.name,true)||!mango_string(v,"foreign_toplevel_id",foreign_ids[ntmp],sizeof foreign_ids[ntmp],false)||!mango_string(v,"title",t->title,sizeof t->title,true)||!mango_string(v,"appid",t->class_name,sizeof t->class_name,true)||!mango_mask(field(v,"tags"),&tags)||!mango_bool(v,"is_focused",&focus)||!mango_bool(v,"is_urgent",&urgent)||!mango_bool(v,"is_visible",&visible))return false;
  if(!t->owner.name[0])continue; /* parked group member: no output ownership, no action row */
  int mon=-1;for(size_t j=0;j<nm;j++)if(!strcmp(t->owner.name,mons[j].name))mon=(int)j;
  if(mon<0)return false; /* monitor and client streams may be between generations */
  snprintf(t->address,sizeof t->address,"mango:%lld",id);for(int j=0;j<ntmp;j++)if(!strcmp(t->address,wins[j].address)||!strcmp(foreign_ids[ntmp],foreign_ids[j]))return false;
  memcpy(t->initial_class,t->class_name,sizeof t->initial_class);t->active=focus;t->urgent=urgent&&!focus;t->has_workspace=false;
  if(focus&&mon==focused_mon)snprintf(new_title,sizeof new_title,"%s",t->title);
  ntmp++;
 }
 /* Preserve existing taskbar slot order across full lists. */
 int32_t ranks[64],order[64];for(int i=0;i<ntmp;i++){ranks[i]=-1;for(int j=0;j<nt;j++)if(!strcmp(wins[i].address,tasks[j].address)){ranks[i]=j;break;}}
 if(sangui_shm_service_stable_order(ranks,ntmp,order,64)==ntmp){for(int i=0;i<ntmp;i++){tasks[i]=wins[order[i]];memcpy(mango_foreign_ids[i],foreign_ids[order[i]],sizeof mango_foreign_ids[i]);}}else{memcpy(tasks,wins,sizeof wins);memcpy(mango_foreign_ids,foreign_ids,sizeof foreign_ids);}
 memcpy(monitors,mons,sizeof mons);memcpy(workspaces,ws,sizeof ws);monitor_count=(int)nm;monitor_kind=3;count=n;nt=ntmp;task_snapshot_valid=true;
 snprintf(title,sizeof title,"%s",new_title);snprintf(layout,sizeof layout,"%s",new_layout);snprintf(wm_layout,sizeof wm_layout,"%s",new_wm);return true;
}
static bool mango_ready(void){struct pollfd p={.fd=eventfd,.events=POLLIN};return kind==3&&eventfd>=0&&task_snapshot_valid&&poll(&p,1,0)==0&&mango_feeds[0].len==0&&mango_feeds[1].len==0;}
static int mango_dispatch(const char*q){if(!mango_ready())return -1;struct json_object*r=mango_request(q);bool ok=json_object_is_type(field(r,"success"),json_type_boolean)&&yes(r,"success");if(r)json_object_put(r);return ok?0:-1;}
static bool mango_connector(const char*s){return s&&*s&&strlen(s)<CONNECTOR_LENGTH&&strspn(s,"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_.")==strlen(s)&&strcmp(s,"left")&&strcmp(s,"right")&&strcmp(s,"up")&&strcmp(s,"down")&&strcmp(s,"next")&&strcmp(s,"prev");}
static int mango_focus_ws(int i){
 if(i<0||i>=count||!mango_connector(workspaces[i].owner.name)||workspaces[i].idx<1||workspaces[i].idx>9||!mango_ready())return -1;
 char q[180];snprintf(q,sizeof q,"get monitor %s\n",workspaces[i].owner.name);struct json_object*r=mango_request(q);char name[CONNECTOR_LENGTH];bool found=false;
 if(r&&mango_string(r,"name",name,sizeof name,false)&&!strcmp(name,workspaces[i].owner.name)){
  struct json_object*a=field(r,"tags");if(json_object_is_type(a,json_type_array))for(size_t j=0;j<json_object_array_length(a);j++){long long idx;if(int_field(json_object_array_get_idx(a,j),"index",&idx)&&idx==workspaces[i].idx)found=true;}
 }
 if(r)json_object_put(r);if(!found)return -1;
 /* Upstream current viewcrossmon uses selected output after focus lookup;
  * fresh matching connector plus no pending changes protects observed stale actions,
  * but hot-unplug between transactions cannot be made atomic by this protocol. */
 snprintf(q,sizeof q,"dispatch viewcrossmon,%lld,%s\n",workspaces[i].idx,workspaces[i].owner.name);return mango_dispatch(q);
}
static int mango_task_action(const char*address,bool close_task){
 if(!mango_ready()||!address||strncmp(address,"mango:",6))return -1;
 int i=-1;for(int j=0;j<nt;j++)if(!strcmp(tasks[j].address,address))i=j;if(i<0)return -1;
 char q[120];snprintf(q,sizeof q,"get client %s\n",address+6);struct json_object*v=mango_request(q);long long id;char mon[CONNECTOR_LENGTH],app[128],label[256],foreign[128];
 bool match=v&&int_field(v,"id",&id)&&id==strtoll(address+6,NULL,10)&&mango_string(v,"monitor",mon,sizeof mon,false)&&!strcmp(mon,tasks[i].owner.name)&&mango_string(v,"appid",app,sizeof app,true)&&!strcmp(app,tasks[i].class_name)&&mango_string(v,"title",label,sizeof label,true)&&!strcmp(label,tasks[i].title)&&mango_string(v,"foreign_toplevel_id",foreign,sizeof foreign,false)&&!strcmp(foreign,mango_foreign_ids[i]);if(v)json_object_put(v);if(!match)return -1;
 /* Official kill_client uses arg.tc and normal close unless force is passed. */
 snprintf(q,sizeof q,"dispatch %s client,%lld\n",close_task?"killclient":"focusid",id);return mango_dispatch(q);
}
