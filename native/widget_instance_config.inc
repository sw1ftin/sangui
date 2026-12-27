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
static int wi_option_count(int type){return type==M_CLOCK?6:type==M_LANGUAGE?3:type==M_MEDIA?4:type>=M_CPU&&type<=M_NETWORK?2:1;}
static int wi_default_zone(int type){return type==M_WORKSPACES||type==M_SPACER?0:type==M_START||type==M_RUNNER||type==M_TASKS?1:2;}
static int wi_legacy_zone(int type){const char*n=cfg_module_name(type);if(!*n)return 0;GError*err=NULL;int z=g_key_file_get_integer(key,"zones",n,&err);if(err){g_error_free(err);return wi_default_zone(type);}return z>=0&&z<=2?z:wi_default_zone(type);}
static int wi_legacy_width(int type){int w=g_key_file_get_integer(key,"widget-width",cfg_module_name(type),NULL);return w>=32&&w<=320?w:0;}
static int wi_default_option(int type){if(type==M_LANGUAGE)return language;if(type==M_CLOCK)return !cfg_clock_date()?0:cfg_clock_date_format()==0?4:cfg_clock_date_format()==1?2:5;return 0;}
static bool wi_kind_valid(const char*k){if(g_str_has_prefix(k,"plugin:")){const char*n=k+7;return *n&&strlen(n)<64&&strspn(n,"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_- ")==strlen(n);}return id_for(k)>0||!strcmp(k,"control-center")||!strcmp(k,"notifications")||!strcmp(k,"gpu");}
static struct wi wi_create(int type,int id,int zone){struct wi w={.id=id,.zone=zone,.width=0,.min_width=0,.gap=cfg_gap(),.align=0,.option=wi_default_option(type)};const char*n=cfg_module_name(type);g_snprintf(w.kind,sizeof w.kind,"%s%s",type>=M_PLUGIN?"plugin:":"",type==M_CONTROLS?"control-center":n);return w;}
static bool wi_number(const char*s,int*out){if(!s||!*s||strlen(s)>10||strspn(s,"0123456789")!=strlen(s))return false;guint64 n=g_ascii_strtoull(s,NULL,10);if(n>INSTANCE_MAX)return false;*out=(int)n;return true;}
static bool wi_valid(const struct wi*w){int t=wi_type(w);return w->id>0&&w->id<INSTANCE_MAX&&wi_kind_valid(w->kind)&&w->zone>=0&&w->zone<=2&&(w->width==0||(w->width>=32&&w->width<=640))&&w->min_width>=0&&w->min_width<=320&&(!w->width||w->min_width<=w->width)&&w->gap>=0&&w->gap<=64&&w->align>=0&&w->align<=2&&w->option>=0&&w->option<wi_option_count(t);}
static bool wi_parse(const char*data){if(!data||strlen(data)>16384)return false;char**lines=g_strsplit(data,"\n",-1);char**head=g_strsplit(lines[0],"\t",-1);int next=0,has=0;bool ok=g_strv_length(head)==4&&!strcmp(head[0],"SANGUI-WIDGETS")&&!strcmp(head[1],"1")&&wi_number(head[2],&next)&&next>0&&wi_number(head[3],&has)&&has<=1;g_strfreev(head);struct wi a[32],u[32];int n=0,un=0;
 for(int l=1;ok&&lines[l];l++){if(!*lines[l]&&!lines[l+1])break;char**f=g_strsplit(lines[l],"\t",-1);struct wi w={0};ok=g_strv_length(f)==9&&strlen(f[2])<sizeof w.kind&&wi_number(f[1],&w.id)&&wi_number(f[3],&w.zone)&&wi_number(f[4],&w.width)&&wi_number(f[5],&w.min_width)&&wi_number(f[6],&w.gap)&&wi_number(f[7],&w.align)&&wi_number(f[8],&w.option);if(ok){g_strlcpy(w.kind,f[2],sizeof w.kind);ok=wi_valid(&w)&&w.id<next;}
 if(ok){bool current=!strcmp(f[0],"I");struct wi*list=current?a:u;int*count=current?&n:&un;ok=(current||(!strcmp(f[0],"U")&&has))&&*count<32;for(int j=0;ok&&j<*count;j++)if(list[j].id==w.id)ok=false;if(ok)list[(*count)++]=w;}g_strfreev(f);}
 g_strfreev(lines);if(!ok)return false;memcpy(items,a,n*sizeof *a);memcpy(undo_items,u,un*sizeof *u);nm=n;undo_nm=has?un:-1;next_id=next;return true;}
static void wi_load(void){next_id=1;malformed_instances=false;char*data=g_key_file_get_string(key,"panel","instances-v1",NULL);if(data){if(wi_parse(data)){g_free(data);return;}malformed_instances=true;g_free(data);}
 for(int i=0;i<nm;i++){items[i]=wi_create(modules[i],next_id++,wi_legacy_zone(modules[i]));items[i].min_width=wi_legacy_width(modules[i]);}undo_nm=-1;}
static void wi_save(void){if(malformed_instances)return;GString*s=g_string_new(NULL);g_string_append_printf(s,"SANGUI-WIDGETS\t1\t%d\t%d\n",next_id,undo_nm>=0);for(int k=0;k<2;k++){struct wi*list=k?undo_items:items;int n=k?undo_nm:nm;for(int i=0;i<n;i++){struct wi*w=list+i;g_string_append_printf(s,"%c\t%d\t%s\t%d\t%d\t%d\t%d\t%d\t%d\n",k?'U':'I',w->id,w->kind,w->zone,w->width,w->min_width,w->gap,w->align,w->option);}}g_key_file_set_string(key,"panel","instances-v1",s->str);g_string_free(s,TRUE);}
static struct wi saved_undo[32];static int saved_undo_nm,saved_next;
static void save_panel_undo(void){saved_undo_nm=undo_nm;saved_next=next_id;memcpy(saved_undo,undo_items,sizeof saved_undo);undo_nm=nm;memcpy(undo_items,items,nm*sizeof *items);}
static int wi_commit(void){if(cfg_save()==0)return 0;nm=undo_nm;memcpy(items,undo_items,nm*sizeof *items);undo_nm=saved_undo_nm;memcpy(undo_items,saved_undo,sizeof saved_undo);next_id=saved_next;return -1;}
static int wi_target(int zone,int before){if(!before)return nm;int i=wi_find(before);return i>=0&&items[i].zone==zone?i:-1;}
int cfg_add_instance(int type,int zone,int before){int target=wi_target(zone,before);if(((type==M_TASKS||type==M_TRAY)&&wi_find(type)>=0)||malformed_instances||nm>=32||next_id>=INSTANCE_MAX||! *cfg_module_name(type)||zone<0||zone>2||target<0)return 0;save_panel_undo();struct wi w=wi_create(type,next_id++,zone);memmove(items+target+1,items+target,(nm-target)*sizeof *items);items[target]=w;nm++;return wi_commit()==0?INSTANCE_BASE+w.id:0;}
int cfg_panel_undo_available(void){return undo_nm>=0&&!malformed_instances;}
int cfg_panel_undo(void){if(!cfg_panel_undo_available())return -1;struct wi previous[32];int n=nm,un=undo_nm;memcpy(previous,items,n*sizeof *items);nm=undo_nm;memcpy(items,undo_items,nm*sizeof *items);undo_nm=-1;if(cfg_save()==0)return 0;nm=n;memcpy(items,previous,n*sizeof *items);undo_nm=un;return -1;}
int cfg_zone(int id){int i=wi_find(id);return i>=0?items[i].zone:id<INSTANCE_BASE?wi_legacy_zone(id):0;}
int cfg_place_widget(int id,int z,int before){int source=wi_find(id),target=wi_target(z,before);if(id<INSTANCE_BASE&&target<0){before=0;target=nm;}if(malformed_instances||z<0||z>2||target<0||source==target)return -1;if(source<0)return id<INSTANCE_BASE&&cfg_add_instance(id,z,before)?0:-1;save_panel_undo();struct wi w=items[source];w.zone=z;memmove(items+source,items+source+1,(nm-source-1)*sizeof *items);nm--;if(target>source)target--;memmove(items+target+1,items+target,(nm-target)*sizeof *items);items[target]=w;nm++;return wi_commit();}
int cfg_remove_widget(int id){int i=wi_find(id);if(malformed_instances||i<0)return -1;save_panel_undo();memmove(items+i,items+i+1,(nm-i-1)*sizeof *items);nm--;return wi_commit();}
int cfg_set_zone(int id,int z){int i=wi_find(id);if(malformed_instances||z<0||z>2)return -1;if(i<0){const char*n=cfg_module_name(id);if(!*n)return -1;g_key_file_set_integer(key,"zones",n,z);return cfg_save();}if(items[i].zone==z)return 0;save_panel_undo();items[i].zone=z;return wi_commit();}
int cfg_widget_width(int id){int i=wi_find(id);return i>=0?items[i].width:id<INSTANCE_BASE?wi_legacy_width(id):0;}
int cfg_instance_min_width(int id){int i=wi_find(id);return i>=0?items[i].min_width:0;}
int cfg_instance_gap(int id){int i=wi_find(id);return i>=0?items[i].gap:cfg_gap();}
int cfg_instance_align(int id){int i=wi_find(id);return i>=0?items[i].align:0;}
int cfg_instance_option(int id){int i=wi_find(id);return i>=0?items[i].option:wi_default_option(id);}
static int wi_set(int id,int field,int value){int i=wi_find(id);if(malformed_instances||i<0)return -1;struct wi w=items[i];int*p=field==0?&w.width:field==1?&w.min_width:field==2?&w.gap:field==3?&w.align:&w.option;if(*p==value)return 0;*p=value;if(!wi_valid(&w))return -1;save_panel_undo();items[i]=w;return wi_commit();}
int cfg_set_widget_width(int id,int w){return wi_set(id,0,w<=0?0:CLAMP(w,32,640));}
int cfg_set_instance_min_width(int id,int v){return wi_set(id,1,CLAMP(v,0,320));}
int cfg_set_instance_gap(int id,int v){return wi_set(id,2,CLAMP(v,0,64));}
int cfg_set_instance_align(int id,int v){return wi_set(id,3,v);}
int cfg_set_instance_option(int id,int v){return wi_set(id,4,v);}
