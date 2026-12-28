#ifndef SANGUI_RECORDING_SOURCES_H
#define SANGUI_RECORDING_SOURCES_H
#include <stddef.h>
#define RECORDING_SOURCE_LIMIT 16
typedef struct {char name[129],label[128];} RecordingSource;
typedef struct {int count;RecordingSource rows[RECORDING_SOURCE_LIMIT];} RecordingSources;
int recording_sources_parse(const char*,size_t,RecordingSources*);
int recording_sources_read(RecordingSources*);
int recording_sources_has(const RecordingSources*,const char*);
#endif
