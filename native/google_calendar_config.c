#include "google_calendar_config.h"
#include <string.h>
static const char *group="google-calendar";
static const char *fields[]={"enabled","connected","scopes","connection","calendar","tasks"};
static bool identity(const char *id){
 if(strlen(id)!=32)return false;
 for(size_t i=0;i<32;i++)if(!(g_ascii_isdigit(id[i])||(id[i]>='a'&&id[i]<='f')))return false;
 return true;
}
static bool source(const char *s){
 if(strlen(s)>512||!g_utf8_validate(s,-1,NULL))return false;
 for(const char*p=s;*p;p=g_utf8_next_char(p))if(g_unichar_iscntrl(g_utf8_get_char(p)))return false;
 return true;
}
bool google_calendar_scopes_valid(int scopes){return scopes>0&&(scopes&15)==scopes&&(scopes&3)&&(!(scopes&4)||(scopes&1))&&(!(scopes&8)||(scopes&2));}
static bool valid(const GoogleCalendarConfig*c){
 if(!c||!memchr(c->connection,0,sizeof c->connection)||!memchr(c->calendar,0,sizeof c->calendar)||!memchr(c->tasks,0,sizeof c->tasks))return false;
 if((c->scopes!=0&&!google_calendar_scopes_valid(c->scopes))||((c->enabled||c->connected||*c->connection)&&c->scopes==0))return false;
 if((*c->connection&&!identity(c->connection))||(c->connected&&!*c->connection)||(!c->connected&&(*c->calendar||*c->tasks)))return false;
 return source(c->calendar)&&source(c->tasks)&&(!*c->calendar||c->scopes&1)&&(!*c->tasks||c->scopes&2);
}
static bool field(GKeyFile*k,const char*name,char*out,size_t cap){
 GError*err=NULL;char*s=g_key_file_get_string(k,group,name,&err);bool ok=!err&&s&&strlen(s)<cap;
 if(ok)g_strlcpy(out,s,cap);
 g_free(s);g_clear_error(&err);return ok;
}
int google_calendar_config_read(GKeyFile*k,GoogleCalendarConfig*out){
 if(!out)return -1;
 memset(out,0,sizeof *out);if(!k)return -1;
 if(!g_key_file_has_group(k,group))return 0;
 GoogleCalendarConfig next={0};GError*err=NULL;
 next.enabled=g_key_file_get_boolean(k,group,fields[0],&err);if(err)goto invalid;
 next.connected=g_key_file_get_boolean(k,group,fields[1],&err);if(err)goto invalid;
 next.scopes=g_key_file_get_integer(k,group,fields[2],&err);if(err)goto invalid;
 if(!field(k,fields[3],next.connection,sizeof next.connection)||!field(k,fields[4],next.calendar,sizeof next.calendar)||!field(k,fields[5],next.tasks,sizeof next.tasks)||!valid(&next))goto invalid;
 *out=next;return 0;
 invalid:g_clear_error(&err);return -1;
}
int google_calendar_config_apply(GKeyFile*k,const GoogleCalendarConfig*c,int(*save)(void*),void*context){
 if(!k||!save||!valid(c))return -1;
 bool had_group=g_key_file_has_group(k,group);char*old[G_N_ELEMENTS(fields)]={0};
 for(size_t i=0;i<G_N_ELEMENTS(fields);i++)old[i]=g_key_file_get_value(k,group,fields[i],NULL);
 g_key_file_set_boolean(k,group,fields[0],c->enabled);g_key_file_set_boolean(k,group,fields[1],c->connected);
 g_key_file_set_integer(k,group,fields[2],c->scopes);g_key_file_set_string(k,group,fields[3],c->connection);
 g_key_file_set_string(k,group,fields[4],c->calendar);g_key_file_set_string(k,group,fields[5],c->tasks);
 int rc=save(context);if(rc){
  if(!had_group)g_key_file_remove_group(k,group,NULL);
  else for(size_t i=0;i<G_N_ELEMENTS(fields);i++){if(old[i])g_key_file_set_value(k,group,fields[i],old[i]);else g_key_file_remove_key(k,group,fields[i],NULL);}
 }
 for(size_t i=0;i<G_N_ELEMENTS(fields);i++)g_free(old[i]);
 return rc? -1:0;
}
