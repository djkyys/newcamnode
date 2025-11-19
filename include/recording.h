#ifndef RECORDING_H
#define RECORDING_H

#include <time.h>
#include "errors.h"

typedef enum {
    STATE_IDLE,
    STATE_RECORDING,
    STATE_CONVERTING,
    STATE_SCHEDULED
} RecState;

typedef struct {
    RecState state;
    char session_id[128];
    time_t start_time;
    time_t scheduled_time;
    int duration_sec;
} RecordingInfo;

Error recording_init(void);
void recording_cleanup(void);
Error recording_start(const char *session_id, time_t scheduled);
Error recording_stop(void);
Error recording_schedule(time_t when, const char *session_id);
Error recording_cancel_scheduled(void);
void recording_check_scheduled(void);
Error recording_get_info(RecordingInfo *out);

#endif

