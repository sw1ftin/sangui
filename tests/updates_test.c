#include "../native/updates.c"
#include <assert.h>

int main(void){
 assert(updates_revision()==1&&!sangui_shm_update_request_presented(1,NULL,0,0)); /* no request before first presented revision */
 assert(path_kind("/usr/bin/sangui","/home/test",1)==1);
 assert(path_kind("/home/test/.local/bin/sangui","/home/test",0)==0);
 assert(path_kind("/home/test/.local/bin/sangui","/home/test",1)==2);
 assert(path_kind("/home/test/src/sangui","/home/test",1)==0);
 assert(path_kind("/home/test/.local/bin/sangui (deleted)","/home/test",1)==0);
 assert(valid_tag("v0.0.1")&&!valid_tag("v01.0.1")&&!valid_tag("v0.0.1/other"));
 const char*json="[{\"draft\":false,\"prerelease\":true,\"tag_name\":\"v0.0.2\",\"published_at\":\"2026-12-28T12:00:00Z\",\"body\":\"## Changes\\n- Fixed Calendar\\u202e\\n\\u0001Updated Settings\",\"assets\":[{\"name\":\"sangui-v0.0.2-linux-x86_64.tar.gz\",\"browser_download_url\":\"https://github.com/sw1ftin/sangui/releases/download/v0.0.2/sangui-v0.0.2-linux-x86_64.tar.gz\"},{\"name\":\"SHA256SUMS\",\"browser_download_url\":\"https://github.com/sw1ftin/sangui/releases/download/v0.0.2/SHA256SUMS\"}]}]";
 char out[UPDATE_TAGS][32];assert(parse_releases(json,strlen(json),out)==1&&!strcmp(out[0],"v0.0.2"));
 char*wrong=g_strdup(json);char*repo=strstr(wrong,"sw1ftin");repo[0]='x';assert(parse_releases(wrong,strlen(wrong),out)==0);g_free(wrong);
 assert(parse_releases("not json",8,out)==-1);
 char published[UPDATE_TAGS][11]={{0}},bodies[UPDATE_TAGS][UPDATE_NOTE_LIMIT+1]={{0}};
 assert(parse_releases_full(json,strlen(json),out,published,bodies)==1&&!strcmp(published[0],"2026-12-28"));
 assert(strstr(bodies[0],"Changes")&&strstr(bodies[0],"Fixed Calendar")&&strstr(bodies[0],"Updated Settings")&&!strstr(bodies[0],"\342\200\256")&&!strchr(bodies[0],1));
 char*cache=g_dir_make_tmp("sangui-release-notes-XXXXXX",NULL);assert(cache);g_setenv("XDG_CACHE_HOME",cache,TRUE);
 GByteArray*metadata=g_byte_array_new();g_byte_array_append(metadata,(const uint8_t*)json,strlen(json));release_cache_store(metadata);g_byte_array_unref(metadata);
 GByteArray*cached=release_cache_read();assert(cached&&cached->len==strlen(json));g_byte_array_unref(cached);
 release_cache_load_once();assert(count==1&&status==UPDATE_IDLE&&!strcmp(dates[0],published[0])&&!strcmp(notes[0],bodies[0]));
 char*cachefile=cache_path(0);assert(cachefile);g_remove(cachefile);g_free(cachefile);char*cachedir=g_build_filename(cache,"sangui",NULL);g_rmdir(cachedir);g_free(cachedir);g_rmdir(cache);g_free(cache);
 const char*commit_json="{\"sha\":\"0123456789abcdef0123456789abcdef01234567\"}";char commit[41];
 assert(commit_sha((const uint8_t*)commit_json,strlen(commit_json),commit)&&strlen(commit)==40);
 assert(!commit_sha((const uint8_t*)"{}",2,commit));
 const char*name="sangui-v0.0.2-linux-x86_64.tar.gz";GByteArray*b=g_byte_array_new();g_byte_array_append(b,(uint8_t*)"inert fixture",13);
 char*sha=g_compute_checksum_for_data(G_CHECKSUM_SHA256,b->data,b->len);
 char*line=g_strdup_printf("%s  %s\n",sha,name);char actual[65];assert(checksum_line((uint8_t*)line,strlen(line),name,actual)&&!strcmp(sha,actual));
 char path[4096]={0};assert(stage_archive(b,name,sha,path));char*contents=NULL;gsize size=0;
 assert(g_file_get_contents(path,&contents,&size,NULL)&&size==13&&!memcmp(contents,"inert fixture",13));g_free(contents);
 struct stat st;assert(!stat(path,&st)&&(st.st_mode&0777)==0600);
 char bad[4096]={0};assert(!stage_archive(b,name,"invalid",bad)&&!*bad);
 assert(!stat(path,&st));char*dir=g_path_get_dirname(path);g_remove(path);g_rmdir(dir);g_free(dir);
 g_free(line);g_free(sha);g_byte_array_unref(b);
 puts("PASS: fail-safe detection, official prerelease metadata, checksum and isolated inert staging without overwrite");
}
