#ifndef SANGUI_RECORDING_BACKEND_H
#define SANGUI_RECORDING_BACKEND_H
#include <stddef.h>
#include <stdint.h>
typedef struct {int32_t x,y,w,h;} RecorderRect;
typedef struct {
 const char*output;
 RecorderRect bounds,area;
 int region,fps,format,mic,mic_verified,indicator,unlocked;
 const char*source;
} RecorderOptions;
typedef struct RecorderSession RecorderSession;
enum {
 RECORDER_FAILED=-1, RECORDER_CANCELLED=-2, RECORDER_RUNNING=1,
 RECORDER_STOPPING=2, RECORDER_REVIEW=3, RECORDER_SAVED=4, RECORDER_ABORTING=5
};
int recorder_options_valid(const RecorderOptions*);
int recorder_available(void);
int recorder_region_available(void);
RecorderSession*recorder_start(const char*directory,const RecorderOptions*);
int recorder_poll(RecorderSession*);
int recorder_poll_fd(const RecorderSession*);
int recorder_stop(RecorderSession*);
void recorder_abort(RecorderSession*);
int recorder_destination(const RecorderSession*,char*,size_t);
int recorder_save(RecorderSession*,char*saved,size_t capacity);
void recorder_close(RecorderSession*);
#endif
