#include "../native/plugin_settings.c"
#include <assert.h>
int cfg_sdk_plugin_pin(const char*i,const char*n,const char*t){(void)i;(void)n;(void)t;return 0;}
int cfg_sdk_plugin_update(const char*i,const char*t){(void)i;(void)t;return 0;}
void cfg_sdk_plugin_revoke(const char*i){(void)i;}
uint32_t cfg_color(int role){
    const uint32_t colors[]={0x181a24,0x11131b,0x242735,0xf48fa4,0xf5f2f7,0xb4b8cb,0x3c4052};
    return role==C_ON_ACCENT?0x181a24:role==C_SELECTED?0x303443:role>=0&&role<7?colors[role]:0xf48fa4;
}
static void paint_fixture(PluginSettings*s,cairo_t*c,int h){ui_fill(c,0,0,600,h,0,0x181a24);plugin_settings_draw(s,c,h);plugin_settings_present(s,h);}
static int click_fixture(PluginSettings*s,int action){cairo_surface_t*surf=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,600,620);cairo_t*c=cairo_create(surf);paint_fixture(s,c,620);int result=plugin_settings_click(s,action);cairo_destroy(c);cairo_surface_destroy(surf);return result;}
static void wait_ui(PluginSettings*s){for(int i=0;i<500&&plugin_settings_pending(s);i++){plugin_settings_step(s);g_usleep(10000);}assert(!plugin_settings_pending(s));}
int main(int argc,char **argv){
  if(argc==4&&!strcmp(argv[1],"--synthetic")){
    assert(!setenv("XDG_DATA_HOME",argv[2],1));PluginSettings*s=plugin_settings_new(false);wait_ui(s);
    plugin_settings_selected(s,argv[3]);wait_ui(s);assert(s->review==REVIEW_IMPORT&&word(s->candidate.id));
    assert(click_fixture(s,PS_BACK)==1&&s->review==REVIEW_NONE);
    plugin_settings_selected(s,argv[3]);wait_ui(s);assert(s->review==REVIEW_IMPORT);
    assert(click_fixture(s,PS_CONFIRM)==1);wait_ui(s);
    assert(s->count==1&&s->selected==0&&!s->rows[0].enabled&&!s->available);
    assert(click_fixture(s,PS_ENABLE)==1&&!s->pid&&s->review==REVIEW_NONE);
    assert(click_fixture(s,PS_PIN)==0);assert(click_fixture(s,PS_ACTIONS)==0);
    assert(click_fixture(s,PS_DELETE)==1&&s->review==REVIEW_DELETE);
    assert(click_fixture(s,PS_BACK)==1&&s->count==1);
    assert(click_fixture(s,PS_DELETE)==1);assert(click_fixture(s,PS_CONFIRM)==1);wait_ui(s);assert(s->count==0);
    assert(g_file_test(argv[3],G_FILE_TEST_IS_REGULAR));plugin_settings_free(s);puts("Native Settings companion import/review/cancel/deny/remove smoke passed");return 0;
  }

  PluginSettings*s=plugin_settings_new(true);assert(s&&s->count==1&&!s->available);
  assert(plugin_settings_hit(s,30,490,620)<0&&plugin_settings_hit(s,180,490,620)<0&&plugin_settings_hit(s,290,490,620)<0);
  assert(click_fixture(s,PS_ENABLE)==1&&s->review==REVIEW_NONE&&!s->pid);
  assert(click_fixture(s,PS_PREVIEW)==0&&!s->pid);
  assert(click_fixture(s,PS_DELETE)==1&&s->review==REVIEW_DELETE);
  assert(click_fixture(s,PS_BACK)==1&&s->review==REVIEW_NONE);
  const char *j="{\"id\":\"sample\",\"name\":\"Example\",\"caps\":[\"panel.widget\"],\"grants\":[],\"manifest_hash\":\"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\",\"artifact_hash\":\"bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb\",\"enabled\":false}";
  json_object*o=parse((const uint8_t*)j,strlen(j));struct Row r={0};assert(o&&row(o,&r)&&r.caps==1&&!r.grants);json_object_put(o);
  assert(!parse((const uint8_t*)"{}{}",4));assert(!word("../x"));
  if(argc==2){cairo_surface_t*surf=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,600,620);cairo_t*c=cairo_create(surf);ui_fill(c,0,0,600,620,0,0x181a24);plugin_settings_draw(s,c,620);assert(cairo_surface_write_to_png(surf,argv[1])==CAIRO_STATUS_SUCCESS);cairo_destroy(c);cairo_surface_destroy(surf);}
  // Thirty inert local rows; scrolling must not run or approve anything.
  s->count=30;s->selected=0;
  for(int i=0;i<30;i++){snprintf(s->rows[i].id,sizeof s->rows[i].id,"fixture-%d",i);snprintf(s->rows[i].name,sizeof s->rows[i].name,"Fixture plugin %d",i);}
  cairo_surface_t*list=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,600,620);cairo_t*ctx=cairo_create(list);
  paint_fixture(s,ctx,620);
  assert(plugin_settings_hit(s,30,164,620)==PS_ROW);
  assert(plugin_settings_hit(s,30,206,620)==PS_ROW+1);
  assert(plugin_settings_click(s,PS_ROW+1)==1&&s->selected==1);
  assert(plugin_settings_hit(s,500,490,620)<0&&!plugin_settings_click(s,PS_DELETE));
  paint_fixture(s,ctx,620);assert(plugin_settings_hit(s,500,490,620)==PS_DELETE);
  assert(plugin_settings_click(s,PS_DELETE)==1&&s->review==REVIEW_DELETE);
  assert(!plugin_settings_click(s,PS_CONFIRM)&&!s->pid);
  paint_fixture(s,ctx,620);assert(plugin_settings_hit(s,500,535,620)==PS_CONFIRM);
  assert(plugin_settings_click(s,PS_BACK)==1);paint_fixture(s,ctx,620);

  assert(plugin_settings_scroll(s,620,30,100,100,false));
  assert(plugin_settings_animating(s)&&plugin_settings_hit(s,30,164,620)<0);
  assert(plugin_settings_scroll_tick(s,620,150,100));paint_fixture(s,ctx,620);
  assert(s->painted_offset>0&&s->painted_offset<30);
  assert(plugin_settings_scroll(s,620,17,150,100,true));
  assert(!plugin_settings_animating(s));paint_fixture(s,ctx,620);
  assert(s->painted_offset>17&&s->painted_offset<47);
  assert(plugin_settings_hit(s,30,163,620)<0);
  assert(plugin_settings_move(s,620,29));paint_fixture(s,ctx,620);
  assert(s->selected==29&&s->painted_offset==30*42-(620-362));
  assert(plugin_settings_hit(s,30,620-203,620)==PS_ROW+29);
  assert(!plugin_settings_animating(s)&&!s->pid&&!s->rows[29].enabled);
  // Reordering on refresh preserves identity and visible anchor, not row ordinal.
  const double prior=s->scroll;char selected[33];g_strlcpy(selected,s->rows[s->selected].id,sizeof selected);
  json_object*reply=json_object_new_object(),*rows=json_object_new_array();json_object_object_add(reply,"rows",rows);json_object_object_add(reply,"available",json_object_new_boolean(false));
  for(int i=29;i>=0;i--){json_object*item=json_object_new_object();json_object_object_add(item,"id",json_object_new_string(s->rows[i].id));json_object_object_add(item,"name",json_object_new_string(s->rows[i].name));json_object_object_add(item,"manifest_hash",json_object_new_string("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"));json_object_object_add(item,"artifact_hash",json_object_new_string("bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"));json_object_object_add(item,"caps",json_object_new_array());json_object_object_add(item,"grants",json_object_new_array());json_object_object_add(item,"enabled",json_object_new_boolean(false));json_object_array_add(rows,item);}
  const char*wire=json_object_to_json_string_ext(reply,JSON_C_TO_STRING_PLAIN);g_byte_array_append(s->wire,(const guint8*)wire,strlen(wire));
  uint64_t before_refresh=plugin_settings_revision(s);assert(finish(s,OP_LIST,true)&&plugin_settings_revision(s)!=before_refresh&&!s->painted_list&&s->selected==0&&!strcmp(s->rows[s->selected].id,selected));json_object_put(reply);assert(!plugin_settings_click(s,PS_DELETE));
  plugin_settings_scroll_tick(s,620,300,100);paint_fixture(s,ctx,620);assert(s->scroll<prior&&!s->pid);
  plugin_settings_move(s,620,-30);paint_fixture(s,ctx,620);assert(s->scroll==0&&s->selected==0);
  // Return to the end for the delivered preview.
  plugin_settings_move(s,620,29);paint_fixture(s,ctx,620);
  if(argc==3){assert(cairo_surface_write_to_png(list,argv[2])==CAIRO_STATUS_SUCCESS);}
  cairo_destroy(ctx);cairo_surface_destroy(list);
  plugin_settings_free(s);puts("Plugin Settings fixture: default OFF, denied activation/run, explicit delete confirmation, strict model passed");
}
