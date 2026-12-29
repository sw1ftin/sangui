#define WORKSPACE_STATE_LIMIT (512U*1024)
#define WORKSPACE_CONFIG_LIMIT (4U*1024*1024)
static const char workspace_empty_state[]="SANGUI-WORKSPACES\t1\t1\t0\n";
char*cfg_workspace_state(void){bool present=key&&g_key_file_has_key(key,"workspace-profiles","state-v1",NULL);char*value=present?g_key_file_get_string(key,"workspace-profiles","state-v1",NULL):NULL;return value?value:g_strdup(present?"invalid":workspace_empty_state);}
static GBytes*workspace_disk(bool*missing){
 *missing=false;int fd=open(file,O_RDONLY|O_CLOEXEC|O_NOFOLLOW|O_NONBLOCK);if(fd<0){if(errno==ENOENT){*missing=true;return g_bytes_new_static("",0);}return NULL;}
 struct stat before,after;if(fstat(fd,&before)||!S_ISREG(before.st_mode)||before.st_uid!=geteuid()||(before.st_mode&0022)||before.st_size<0||before.st_size>WORKSPACE_CONFIG_LIMIT){close(fd);return NULL;}
 size_t n=(size_t)before.st_size,at=0;uint8_t*b=g_try_malloc(n?n:1);if(!b){close(fd);return NULL;}
 while(at<n){ssize_t readn=read(fd,b+at,n-at);if(readn<0&&errno==EINTR)continue;if(readn<=0)break;at+=(size_t)readn;}
 bool valid=at==n&&!fstat(fd,&after)&&before.st_size==after.st_size&&before.st_mtim.tv_sec==after.st_mtim.tv_sec&&before.st_mtim.tv_nsec==after.st_mtim.tv_nsec&&before.st_ctim.tv_sec==after.st_ctim.tv_sec&&before.st_ctim.tv_nsec==after.st_ctim.tv_nsec;close(fd);
 if(!valid||memchr(b,0,n)){g_free(b);return NULL;}return g_bytes_new_take(b,n);
}
static bool workspace_key_same(GKeyFile*a,GKeyFile*b,const char*group,const char*name){char*x=g_key_file_get_value(a,group,name,NULL),*y=g_key_file_get_value(b,group,name,NULL);bool same=!g_strcmp0(x,y);g_free(x);g_free(y);return same;}
static bool workspace_group_same(GKeyFile*a,GKeyFile*b,const char*group){gsize na=0,nb=0;char**names=g_key_file_get_keys(a,group,&na,NULL),**other=g_key_file_get_keys(b,group,&nb,NULL);bool same=na==nb;for(gsize i=0;same&&i<na;i++)same=workspace_key_same(a,b,group,names[i]);g_strfreev(names);g_strfreev(other);return same;}
static bool workspace_source_matches(GKeyFile*fresh){
 if(!workspace_group_same(key,fresh,"panel")||!workspace_key_same(key,fresh,"wallpaper","selected")||!workspace_key_same(key,fresh,"workspace-profiles","state-v1"))return false;
 if(!g_key_file_has_key(key,"panel","instances-v1",NULL)&&(!workspace_group_same(key,fresh,"zones")||!workspace_group_same(key,fresh,"widget-width")||!workspace_group_same(key,fresh,"clock")))return false;
 const char*appearance[]={"theme","icons","motion","background"};for(size_t i=0;i<G_N_ELEMENTS(appearance);i++)if(!workspace_key_same(key,fresh,"appearance",appearance[i]))return false;return true;
}
static bool workspace_wallpaper_valid(const char*path){return !strcmp(path,"Pulse")||!strcmp(path,"Pulse Angular")||selected_image_valid(path);}
static bool workspace_panel_apply(GKeyFile*fresh,const uint8_t*panel,int length,int padding,int gap,const char*wall){
 if(length<=0||length>16384||padding<0||padding>24||gap<0||gap>12||!workspace_wallpaper_valid(wall))return false;
 struct wi_snapshot p={0};if(!sangui_shm_cfg_widget_decode(panel,length,p.meta,3,p.fields,64*7,p.kinds,64*80)||p.meta[0]<0||p.meta[0]>32||p.meta[1]>=0)return false;
 const char*modules_list[32];for(int i=0;i<p.meta[0];i++){const char*kind=(const char*)p.kinds+i*80;if(!memchr(kind,0,80)||g_str_has_prefix(kind,"plugin:")||!strcmp(kind,"weather"))return false;int type=id_for(!strcmp(kind,"control-center")?"controls":kind);if(!type||!*cfg_module_name(type))return false;modules_list[i]=cfg_module_name(type);}
 g_key_file_set_string(fresh,"panel","instances-v1",(const char*)panel);g_key_file_set_string_list(fresh,"panel","modules",modules_list,p.meta[0]);g_key_file_set_integer(fresh,"panel","padding",padding);g_key_file_set_integer(fresh,"panel","gap",gap);g_key_file_set_string(fresh,"wallpaper","selected",wall);return true;
}
int cfg_workspace_action(int action,int id,int dnd,int out[2]){
 if(out){out[0]=0;out[1]=-1;}if(!key||!file||!out||malformed_instances||(dnd!=0&&dnd!=1))return -1;
 bool missing=false;GBytes*raw=workspace_disk(&missing);if(!raw)return -1;GKeyFile*fresh=g_key_file_new();gsize raw_size=0;const char*raw_data=g_bytes_get_data(raw,&raw_size);
 int result=-1;char*state=NULL,*encoded=NULL;uint8_t*next=NULL;int meta[8]={0};uint8_t panel[16385]={0},apply_panel[16385]={0},apply_wall[4096]={0};
 if((!missing&&!g_key_file_load_from_data(fresh,raw_data,raw_size,G_KEY_FILE_KEEP_COMMENTS,NULL))||!workspace_source_matches(fresh))goto done;
 state=cfg_workspace_state();if(strlen(state)>WORKSPACE_STATE_LIMIT||!g_utf8_validate(state,-1,NULL))goto done;
 struct wi_snapshot current={0};wi_snapshot_write(&current);int panel_len=sangui_shm_cfg_widget_encode(current.meta,3,current.fields,64*7,current.kinds,64*80,panel,sizeof panel);if(panel_len<=0||panel_len>16384)goto done;
 const char*wall=cfg_wallpaper_name();size_t wall_len=strlen(wall);if(wall_len>4095||((action==1||action==5)&&!workspace_wallpaper_valid(wall)))goto done;
 next=g_try_malloc0(WORKSPACE_STATE_LIMIT+1);if(!next)goto done;
 int n=sangui_shm_cfg_workspace_action((const uint8_t*)state,strlen(state),panel,panel_len,(const uint8_t*)wall,wall_len,cfg_padding(),cfg_gap(),dnd,action,id,next,WORKSPACE_STATE_LIMIT,apply_panel,16384,apply_wall,4095,meta,8);
 if(n<=0||n>(int)WORKSPACE_STATE_LIMIT||meta[0]<=0)goto done;if(!meta[1]){out[0]=meta[0];result=1;goto done;}
 if(meta[2]&&(meta[6]<=0||meta[6]>16384||meta[7]<=0||meta[7]>4095||!workspace_panel_apply(fresh,apply_panel,meta[6],meta[3],meta[4],(const char*)apply_wall)))goto done;
 g_key_file_set_string(fresh,"workspace-profiles","state-v1",(const char*)next);gsize len=0;encoded=g_key_file_to_data(fresh,&len,NULL);if(!encoded||len>WORKSPACE_CONFIG_LIMIT||g_mkdir_with_parents(root,0700)<0)goto done;
 bool missing_now=false;GBytes*again=workspace_disk(&missing_now);bool unchanged=again&&missing_now==missing&&g_bytes_equal(raw,again);if(again)g_bytes_unref(again);
 if(!unchanged||!g_file_set_contents_full(file,encoded,(gssize)len,G_FILE_SET_CONTENTS_CONSISTENT|G_FILE_SET_CONTENTS_DURABLE,0600,NULL))goto done;
 out[0]=meta[0];if(meta[2]){out[1]=meta[5];cfg_load();result=2;}else{g_key_file_unref(key);key=fresh;fresh=NULL;result=1;}
 done:if(fresh)g_key_file_unref(fresh);g_bytes_unref(raw);g_free(state);g_free(encoded);g_free(next);return result;
}
