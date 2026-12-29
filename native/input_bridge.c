#include "input_snapshot.h"
#include <glib.h>
#include <stdio.h>
#include <string.h>
static InputSnapshot current;
int32_t sangui_shm_input_load(void){return input_snapshot_load(&current);}
typedef struct {gint refs,done;int result;InputSnapshot snapshot;} InputLoadTask;
static void input_task_unref(InputLoadTask*t){if(t&&g_atomic_int_dec_and_test(&t->refs))g_free(t);}
static gpointer input_task_worker(gpointer data){InputLoadTask*t=data;t->result=input_snapshot_load(&t->snapshot);g_atomic_int_set(&t->done,1);input_task_unref(t);return NULL;}
uint64_t sangui_shm_input_load_start(void){InputLoadTask*t=g_try_new0(InputLoadTask,1);if(!t)return 0;t->refs=2;GError*error=NULL;GThread*worker=g_thread_try_new("sangui-input-read",input_task_worker,t,&error);if(!worker){g_clear_error(&error);g_free(t);return 0;}g_thread_unref(worker);return (uint64_t)(uintptr_t)t;}
int32_t sangui_shm_input_load_poll(uint64_t task){InputLoadTask*t=(InputLoadTask*)(uintptr_t)task;if(!t)return -1;if(!g_atomic_int_get(&t->done))return 0;int result=t->result;if(!result)current=t->snapshot;else memset(&current,0,sizeof current);input_task_unref(t);return result==0?1:-1;}
void sangui_shm_input_load_cancel(uint64_t task){input_task_unref((InputLoadTask*)(uintptr_t)task);}
int32_t sangui_shm_input_fixture(int32_t scenario){
 memset(&current,0,sizeof current);if(scenario==2)return -1;
 const char*wire= scenario==1?"{\"mice\":[],\"keyboards\":[]}":
  "{\"mice\":[{\"name\":\"usb-mouse\",\"defaultSpeed\":0.0,\"scrollFactor\":-1},{\"name\":\"precision-touchpad\",\"defaultSpeed\":0.2,\"scrollFactor\":1.1}],"
  "\"keyboards\":[{\"name\":\"built-in-keyboard\",\"main\":true,\"layout\":\"us,ru\",\"variant\":\"\",\"options\":\"grp:win_space_toggle\",\"active_keymap\":\"Russian\",\"active_layout_index\":1},{\"name\":\"usb-keyboard\",\"main\":false,\"layout\":\"us\",\"active_keymap\":\"English (US)\",\"active_layout_index\":0}]}";
 if(input_devices_parse(wire,strlen(wire),&current))return -1;
 if(scenario==4){for(int i=4;i<20&&i<INPUT_LIMIT;i++){current.devices[i]=current.devices[0];snprintf(current.devices[i].name,sizeof current.devices[i].name,"pointer-fixture-%02d",i);current.count=i+1;}}
 const char*replies[INPUT_OPTION_COUNT]={
  "{\"option\":\"input.sensitivity\",\"float\":-0.25,\"set\":true}",
  "{\"option\":\"input.accel_profile\",\"str\":\"flat\",\"set\":true}",
  "{\"option\":\"input.natural_scroll\",\"bool\":false}",
  "{\"option\":\"input.touchpad.tap_to_click\",\"bool\":true}",
  "{\"option\":\"input.touchpad.disable_while_typing\",\"bool\":true}",
  "{\"option\":\"input.touchpad.natural_scroll\",\"bool\":true}",
  "{\"option\":\"input.touchpad.scroll_factor\",\"float\":0.85}",
  "{\"option\":\"input.touchpad.clickfinger_behavior\",\"int\":0}",
  "{\"option\":\"input.kb_layout\",\"str\":\"us,ru\"}",
  "{\"option\":\"input.repeat_rate\",\"int\":35}",
  "{\"option\":\"input.repeat_delay\",\"int\":500}"
 };
 for(int i=0;i<INPUT_OPTION_COUNT;i++)if(scenario!=3||i%3==0)input_option_parse(i,replies[i],strlen(replies[i]),&current.options[i]);
 return 0;
}
int32_t sangui_shm_input_count(void){return current.count;}
int32_t sangui_shm_input_omitted(void){return current.omitted+(current.truncated?1:0);}
int32_t sangui_shm_input_number(int32_t index,int32_t field){
 if(index<0||index>=current.count)return -1;InputDevice*d=&current.devices[index];
 switch(field){case 0:return d->kind;case 1:return d->enabled;case 2:return d->main;case 3:return d->active_index;case 4:return d->speed_known;case 5:return d->scroll_known;default:return -1;}
}
static int32_t copy(const char*s,uint8_t*out,uint64_t cap){if(!out||!cap)return 0;size_t n=strlen(s);if(n>cap)n=cap;memcpy(out,s,n);return (int32_t)n;}
int32_t sangui_shm_input_text(int32_t i,int32_t field,uint8_t*out,uint64_t cap){
 if(i<0||i>=current.count)return 0;InputDevice*d=&current.devices[i];char num[G_ASCII_DTOSTR_BUF_SIZE];
 const char*s="";
 switch(field){case 0:s=d->name;break;case 1:s=d->layout;break;case 2:s=d->variant;break;case 3:s=d->options;break;case 4:s=d->active;break;
 case 5:if(d->speed_known)s=g_ascii_formatd(num,sizeof num,"%.6g",d->speed);break;
 case 6:if(d->scroll_known)s=g_ascii_formatd(num,sizeof num,"%.6g",d->scroll);break;default:break;}
 return copy(s,out,cap);
}
int32_t sangui_shm_input_option_kind(int32_t i){return i>=0&&i<INPUT_OPTION_COUNT?current.options[i].type:0;}
int32_t sangui_shm_input_option_text(int32_t i,uint8_t*out,uint64_t cap){
 if(i<0||i>=INPUT_OPTION_COUNT)return 0;InputValue*v=&current.options[i];char num[G_ASCII_DTOSTR_BUF_SIZE];const char*s="";
 if(v->type==INPUT_BOOL||v->type==INPUT_INT){snprintf(num,sizeof num,"%d",v->integer);s=num;}
 else if(v->type==INPUT_FLOAT)s=g_ascii_formatd(num,sizeof num,"%.6g",v->number);
 else if(v->type==INPUT_STRING)s=v->text;
 return copy(s,out,cap);
}
