/* Persistent weather preferences are separate from the optional panel instance.
 * Merely storing a network preference or city never starts a provider. */
int cfg_weather_installed(void){return wi_find(M_WEATHER)>=0;}
int cfg_set_weather_widget(int enabled){
 if(!key||enabled<0||enabled>1)return -1;int i=wi_find(M_WEATHER);
 if(enabled)return i>=0?0:cfg_add_instance(M_WEATHER,2,0)?0:-1;
 return i<0?0:cfg_remove_widget(cfg_instance(i));
}
static const char*weather_flags[]={"network","fahrenheit","days"};
int cfg_weather_flag(int field){
 if(field<0||field>2)return 0;
 if(field==2){int days=key?g_key_file_get_integer(key,"weather",weather_flags[field],NULL):0;return days==3?3:5;}
 return key&&g_key_file_get_boolean(key,"weather",weather_flags[field],NULL);
}
static void weather_restore(const char*field,char*old){
 if(old)g_key_file_set_value(key,"weather",field,old);else g_key_file_remove_key(key,"weather",field,NULL);g_free(old);
}
int cfg_set_weather_flag(int field,int value){
 if(!key||field<0||field>2||(field==2?(value!=3&&value!=5):(value<0||value>1)))return -1;
 if(cfg_weather_flag(field)==value)return 0;
 const char*f=weather_flags[field];char*old=g_key_file_get_value(key,"weather",f,NULL);
 if(field==2)g_key_file_set_integer(key,"weather",f,value);else g_key_file_set_boolean(key,"weather",f,value!=0);
 int rc=cfg_save();if(rc)weather_restore(f,old);else g_free(old);return rc;
}
static bool weather_label_valid(const char*label){
 if(!label||!*label||strlen(label)>96||!g_utf8_validate(label,-1,NULL))return false;
 bool content=false;for(const unsigned char*p=(const unsigned char*)label;*p;p++){if(*p<32||*p==127)return false;if(*p!=32)content=true;}return content;
}
static bool weather_coords_valid(int latitude,int longitude){return latitude>=-90000000&&latitude<=90000000&&longitude>=-180000000&&longitude<=180000000;}
static bool weather_read_location(char**label,int*latitude,int*longitude){
 if(!key||!g_key_file_get_boolean(key,"weather","confirmed",NULL))return false;
 char*city=g_key_file_get_string(key,"weather","city",NULL);GError*err=NULL;
 int lat=g_key_file_get_integer(key,"weather","latitude-e6",&err);if(err){g_clear_error(&err);g_free(city);return false;}
 int lon=g_key_file_get_integer(key,"weather","longitude-e6",&err);if(err){g_clear_error(&err);g_free(city);return false;}
 if(!weather_label_valid(city)||!weather_coords_valid(lat,lon)){g_free(city);return false;}
 if(label)*label=city;else g_free(city);if(latitude)*latitude=lat;if(longitude)*longitude=lon;return true;
}
int cfg_weather_confirmed(void){return weather_read_location(NULL,NULL,NULL);}
char *cfg_weather_city(void){char*city=NULL;return weather_read_location(&city,NULL,NULL)?city:g_strdup("");}
int cfg_weather_coord(int field){int latitude=0,longitude=0;return field>=0&&field<=1&&weather_read_location(NULL,&latitude,&longitude)?field?longitude:latitude:0;}
static const char*weather_location_fields[]={"city","latitude-e6","longitude-e6","confirmed"};
static int weather_save_location(const char*label,int latitude,int longitude){
 if(!key)return -1;char*old[4];for(int i=0;i<4;i++)old[i]=g_key_file_get_value(key,"weather",weather_location_fields[i],NULL);
 if(label){g_key_file_set_string(key,"weather","city",label);g_key_file_set_integer(key,"weather","latitude-e6",latitude);g_key_file_set_integer(key,"weather","longitude-e6",longitude);g_key_file_set_boolean(key,"weather","confirmed",TRUE);}
 else for(int i=0;i<4;i++)g_key_file_remove_key(key,"weather",weather_location_fields[i],NULL);
 int rc=cfg_save();for(int i=0;i<4;i++)if(rc)weather_restore(weather_location_fields[i],old[i]);else g_free(old[i]);return rc;
}
int cfg_set_weather_location(const char*label,int latitude,int longitude){return weather_label_valid(label)&&weather_coords_valid(latitude,longitude)?weather_save_location(label,latitude,longitude):-1;}
int cfg_clear_weather_location(void){return weather_save_location(NULL,0,0);}

int32_t sangui_shm_weather_cfg_installed(void){return cfg_weather_installed();}
int32_t sangui_shm_weather_cfg_flag(int32_t field){return cfg_weather_flag(field);}
int32_t sangui_shm_weather_cfg_confirmed(void){return cfg_weather_confirmed();}
int32_t sangui_shm_weather_cfg_coord(int32_t field){return cfg_weather_coord(field);}
int32_t sangui_shm_weather_cfg_city(uint8_t*out,uint64_t cap){
 char*city=cfg_weather_city();size_t n=strlen(city);int rc=out&&n<=cap?(int)n:-1;if(rc>=0&&n)memcpy(out,city,n);g_free(city);return rc;
}
int32_t sangui_shm_weather_cfg_choose(const uint8_t*label,uint64_t n,int32_t latitude,int32_t longitude){
 if(!label||!n||n>96||memchr(label,0,(size_t)n))return -1;char*city=g_strndup((const char*)label,(gsize)n);int rc=cfg_set_weather_location(city,latitude,longitude);g_free(city);return rc;
}
