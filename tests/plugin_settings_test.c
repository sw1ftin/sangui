#include "../native/plugin_settings.c"
#include <assert.h>
int cfg_sdk_plugin_pin(const char*i,const char*n,const char*t){(void)i;(void)n;(void)t;return 0;}
int cfg_sdk_plugin_update(const char*i,const char*t){(void)i;(void)t;return 0;}
void cfg_sdk_plugin_revoke(const char*i){(void)i;}
uint32_t cfg_color(int role){
    const uint32_t colors[]={0x181a24,0x11131b,0x242735,0xf48fa4,0xf5f2f7,0xb4b8cb,0x3c4052};
    return role==C_ON_ACCENT?0x181a24:role==C_SELECTED?0x303443:role>=0&&role<7?colors[role]:0xf48fa4;
}
static void wait_ui(PluginSettings*s){for(int i=0;i<500&&plugin_settings_pending(s);i++){plugin_settings_step(s);g_usleep(10000);}assert(!plugin_settings_pending(s));}
int main(int argc,char **argv){
  if(argc==4&&!strcmp(argv[1],"--synthetic")){
    assert(!setenv("XDG_DATA_HOME",argv[2],1));PluginSettings*s=plugin_settings_new(false);wait_ui(s);
    plugin_settings_selected(s,argv[3]);wait_ui(s);assert(s->review==REVIEW_IMPORT&&word(s->candidate.id));
    assert(plugin_settings_click(s,PS_BACK)==1&&s->review==REVIEW_NONE);
    plugin_settings_selected(s,argv[3]);wait_ui(s);assert(s->review==REVIEW_IMPORT);
    assert(plugin_settings_click(s,PS_CONFIRM)==1);wait_ui(s);
    assert(s->count==1&&s->selected==0&&!s->rows[0].enabled&&!s->available);
    assert(plugin_settings_click(s,PS_ENABLE)==1&&!s->pid&&s->review==REVIEW_NONE);
    assert(plugin_settings_click(s,PS_PIN)==0);assert(plugin_settings_click(s,PS_ACTIONS)==0);
    assert(plugin_settings_click(s,PS_DELETE)==1&&s->review==REVIEW_DELETE);
    assert(plugin_settings_click(s,PS_BACK)==1&&s->count==1);
    assert(plugin_settings_click(s,PS_DELETE)==1);assert(plugin_settings_click(s,PS_CONFIRM)==1);wait_ui(s);assert(s->count==0);
    assert(g_file_test(argv[3],G_FILE_TEST_IS_REGULAR));plugin_settings_free(s);puts("Native Settings companion import/review/cancel/deny/remove smoke passed");return 0;
  }

  PluginSettings*s=plugin_settings_new(true);assert(s&&s->count==1&&!s->available);
  assert(plugin_settings_click(s,PS_ENABLE)==1&&s->review==REVIEW_NONE&&!s->pid);
  assert(plugin_settings_click(s,PS_PREVIEW)==0&&!s->pid);
  assert(plugin_settings_click(s,PS_DELETE)==1&&s->review==REVIEW_DELETE);
  assert(plugin_settings_click(s,PS_BACK)==1&&s->review==REVIEW_NONE);
  const char *j="{\"id\":\"sample\",\"name\":\"Example\",\"caps\":[\"panel.widget\"],\"grants\":[],\"manifest_hash\":\"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\",\"artifact_hash\":\"bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb\",\"enabled\":false}";
  json_object*o=parse((const uint8_t*)j,strlen(j));struct Row r={0};assert(o&&row(o,&r)&&r.caps==1&&!r.grants);json_object_put(o);
  assert(!parse((const uint8_t*)"{}{}",4));assert(!word("../x"));
  if(argc==2){cairo_surface_t*surf=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,600,620);cairo_t*c=cairo_create(surf);ui_fill(c,0,0,600,620,0,0x181a24);plugin_settings_draw(s,c,620);assert(cairo_surface_write_to_png(surf,argv[1])==CAIRO_STATUS_SUCCESS);cairo_destroy(c);cairo_surface_destroy(surf);}
  plugin_settings_free(s);puts("Plugin Settings fixture: default OFF, denied activation/run, explicit delete confirmation, strict model passed");
}
