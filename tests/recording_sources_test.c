#include "../native/recording_sources.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 const char*wire="[{\"name\":\"alsa_input.mic\",\"description\":\"USB microphone\",\"monitor_source\":null},"
 "{\"name\":\"alsa_output.foo.monitor\",\"monitor_source\":\"speaker\"},"
 "{\"name\":\"alsa_input.fake\",\"monitor_source\":null,\"monitor_of_sink\":\"speaker\"},"
 "{\"name\":\"alsa_input.unknown\"},"
 "{\"name\":\"bluez_input.headset\",\"monitor_of_sink\":null,\"description\":\"Headset\"},"
 "{\"name\":\"alsa_input.mic\",\"monitor_source\":null}]";
 RecordingSources s;
 assert(recording_sources_parse(wire,strlen(wire),&s)==0&&s.count==2);
 assert(recording_sources_has(&s,"alsa_input.mic")&&recording_sources_has(&s,"bluez_input.headset"));
 assert(!recording_sources_has(&s,"alsa_input.fake")&&!recording_sources_has(&s,"alsa_input.unknown"));
 assert(!strcmp(s.rows[0].label,"USB microphone"));
 assert(recording_sources_parse("[]garbage",9,&s)<0&&s.count==0);
 puts("PASS: verified microphone metadata excludes output monitors, unknown and conflicting sources");
}
