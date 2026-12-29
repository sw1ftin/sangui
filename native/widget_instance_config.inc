/* Native GKeyFile adapter for the Blood WidgetPanel schema. Type IDs remain the
 * legacy renderer API; instance handles use a disjoint numerical range. */
#define INSTANCE_BASE 10000
#define INSTANCE_MAX 1000000000
struct wi {int id,zone,width,min_width,gap,align,option;char kind[80];};
static struct wi items[32],undo_items[32];static int next_id=1;static bool malformed_instances;
static int wi_type(const struct wi*w){const char*n=w->kind;return g_str_has_prefix(n,"plugin:")?sdk_plugin_type(n+7):id_for(strcmp(n,"control-center")?n:"controls");}
static int wi_find(int id){for(int i=0;i<nm;i++)if(id>=INSTANCE_BASE?items[i].id==id-INSTANCE_BASE:wi_type(items+i)==id)return i;return -1;}
int cfg_instance(int i){return i>=0&&i<nm?INSTANCE_BASE+items[i].id:0;}
int cfg_instance_kind(int id){int i=wi_find(id);return i>=0?wi_type(items+i):id<INSTANCE_BASE?id:0;}
static int wi_default_zone(int type){return type==M_WORKSPACES||type==M_SPACER?0:type==M_START||type==M_RUNNER||type==M_TASKS?1:2;}
static int wi_legacy_zone(int type){const char*n=cfg_module_name(type);if(!*n)return 0;GError*err=NULL;int z=g_key_file_get_integer(key,"zones",n,&err);if(err){g_error_free(err);return wi_default_zone(type);}return z>=0&&z<=2?z:wi_default_zone(type);}
static int wi_legacy_width(int type){int w=g_key_file_get_integer(key,"widget-width",cfg_module_name(type),NULL);return w>=32&&w<=320?w:0;}
static int wi_default_option(int type){if(type==M_LANGUAGE)return language;if(type==M_CLOCK)return cfg_clock_default_mode();if(type==M_MEDIA)return 1;return 0;}
static struct wi wi_create(int type,int id,int zone){struct wi w={.id=id,.zone=zone,.width=0,.min_width=0,.gap=cfg_gap(),.align=0,.option=wi_default_option(type)};const char*n=cfg_module_name(type);g_snprintf(w.kind,sizeof w.kind,"%s%s",type>=M_PLUGIN?"plugin:":"",type==M_CONTROLS?"control-center":n);return w;}
_Static_assert(offsetof(struct wi,kind)==7*sizeof(int32_t),"widget ABI scalar layout");
struct wi_snapshot {int32_t meta[3],fields[64*7];uint8_t kinds[64*80];};
static void wi_snapshot_write(struct wi_snapshot*p){
 p->meta[0]=nm;p->meta[1]=undo_nm;p->meta[2]=next_id;
 for(int g=0;g<2;g++){struct wi*list=g?undo_items:items;int n=g?undo_nm:nm;for(int i=0;i<n;i++){int at=g*32+i;memcpy(p->fields+at*7,list+i,7*sizeof(int32_t));memcpy(p->kinds+at*80,list[i].kind,80);}}
}
static void wi_snapshot_read(const struct wi_snapshot*p){
 nm=p->meta[0];undo_nm=p->meta[1];next_id=p->meta[2];
 for(int g=0;g<2;g++){struct wi*list=g?undo_items:items;int n=g?undo_nm:nm;for(int i=0;i<n;i++){int at=g*32+i;memcpy(list+i,p->fields+at*7,7*sizeof(int32_t));memcpy(list[i].kind,p->kinds+at*80,80);}}
}
static int wi_dedup_singletons(struct wi*list,int count){int n=0;bool tasks=false,tray=false;for(int i=0;i<count;i++){int type=wi_type(list+i);if(type==M_TASKS){if(tasks)continue;tasks=true;}if(type==M_TRAY){if(tray)continue;tray=true;}list[n++]=list[i];}return n;}
static bool wi_parse(const char*data){
 struct wi_snapshot p={0};
 if(!data||!sangui_shm_cfg_widget_decode((const uint8_t*)data,strlen(data),p.meta,3,p.fields,64*7,p.kinds,64*80))return false;
 wi_snapshot_read(&p);nm=wi_dedup_singletons(items,nm);if(undo_nm>=0)undo_nm=wi_dedup_singletons(undo_items,undo_nm);return true;
}
static void wi_load(void){next_id=1;malformed_instances=false;char*data=g_key_file_get_string(key,"panel","instances-v1",NULL);if(data){if(wi_parse(data)){g_free(data);return;}malformed_instances=true;g_free(data);}
 for(int i=0;i<nm;i++){items[i]=wi_create(modules[i],next_id++,wi_legacy_zone(modules[i]));items[i].min_width=wi_legacy_width(modules[i]);}nm=wi_dedup_singletons(items,nm);undo_nm=-1;}
static bool wi_save(void){
 if(malformed_instances)return true;
 struct wi_snapshot p={0};uint8_t out[16385];wi_snapshot_write(&p);
 int n=sangui_shm_cfg_widget_encode(p.meta,3,p.fields,64*7,p.kinds,64*80,out,sizeof out);
 if(n<=0)return false;g_key_file_set_string(key,"panel","instances-v1",(const char*)out);return true;
}
/* Blood owns constructor mutations and undo snapshots; native commits or
 * atomically restores the previous record if persistent write fails. */
static int wi_apply(int op,int a,int b,int c,const char*kind,int option,bool save){
 if(malformed_instances)return -1;
 struct wi_snapshot old={0},after;wi_snapshot_write(&old);after=old;
 int rc=sangui_shm_cfg_widget_apply(op,a,b,c,(const uint8_t*)kind,kind?strlen(kind):0,option,after.meta,3,after.fields,64*7,after.kinds,64*80);
 if(rc<=0)return rc;wi_snapshot_read(&after);
 if(save&&cfg_save()!=0){wi_snapshot_read(&old);return -1;}return rc;
}
static int wi_target(int zone,int before){if(!before)return nm;int i=wi_find(before);return i>=0&&items[i].zone==zone?i:-1;}
int cfg_can_add_widget(int type){return !malformed_instances&&*cfg_module_name(type)&&nm<32&&next_id<INSTANCE_MAX&&((type!=M_TASKS&&type!=M_TRAY)||wi_find(type)<0);}
int cfg_add_instance(int type,int zone,int before){if(!cfg_can_add_widget(type))return 0;int target=wi_target(zone,before);if(!*cfg_module_name(type)||target<0)return 0;struct wi w=wi_create(type,next_id,zone);return wi_apply(0,zone,target==nm?0:items[target].id,w.gap,w.kind,w.option,true)>0?INSTANCE_BASE+next_id-1:0;}
int cfg_panel_undo_available(void){return undo_nm>=0&&!malformed_instances;}
int cfg_panel_undo(void){return wi_apply(6,0,0,0,NULL,0,true)<0?-1:0;}
int cfg_zone(int id){int i=wi_find(id);return i>=0?items[i].zone:id<INSTANCE_BASE?wi_legacy_zone(id):0;}
int cfg_place_widget(int id,int z,int before){int source=wi_find(id),target=wi_target(z,before);if(id<INSTANCE_BASE&&target<0){before=0;target=nm;}if(malformed_instances||z<0||z>2||target<0||source==target)return -1;if(source<0)return id<INSTANCE_BASE&&cfg_add_instance(id,z,before)?0:-1;return wi_apply(1,items[source].id,z,target==nm?0:items[target].id,NULL,0,true)<0?-1:0;}
int cfg_remove_widget(int id){int i=wi_find(id);return i<0||wi_apply(2,items[i].id,0,0,NULL,0,true)<0?-1:0;}
int cfg_set_zone(int id,int z){int i=wi_find(id);if(malformed_instances||z<0||z>2)return -1;if(i<0){const char*n=cfg_module_name(id);if(!*n)return -1;g_key_file_set_integer(key,"zones",n,z);return cfg_save();}return wi_apply(4,items[i].id,z,0,NULL,0,true)<0?-1:0;}
int cfg_widget_width(int id){int i=wi_find(id);return i>=0?items[i].width:id<INSTANCE_BASE?wi_legacy_width(id):0;}
int cfg_instance_min_width(int id){int i=wi_find(id);return i>=0?items[i].min_width:0;}
int cfg_instance_gap(int id){int i=wi_find(id);return i>=0?items[i].gap:cfg_gap();}
int cfg_instance_align(int id){int i=wi_find(id);return i>=0?items[i].align:0;}
int cfg_instance_option(int id){int i=wi_find(id);return i>=0?items[i].option:wi_default_option(id);}
static int wi_set(int id,int field,int value){int i=wi_find(id);return i<0||wi_apply(3,items[i].id,field,value,NULL,0,true)<0?-1:0;}
int cfg_set_widget_width(int id,int w){return wi_set(id,0,w<=0?0:CLAMP(w,32,640));}
int cfg_set_instance_min_width(int id,int v){return wi_set(id,1,CLAMP(v,0,320));}
int cfg_set_instance_gap(int id,int v){return wi_set(id,2,CLAMP(v,0,64));}
int cfg_set_instance_align(int id,int v){return wi_set(id,3,v);}
int cfg_set_instance_option(int id,int v){return wi_set(id,4,v);}
