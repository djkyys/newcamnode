#define _POSIX_C_SOURCE 200809L
#include "recording.h"
#include "config.h"
#include "paths.h"
#include "log.h"
#include "utils.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <errno.h>
#include <signal.h>
#include <pthread.h>

// Shared state
static struct {
    int initialized;
    RecState state;
    pid_t rec_pid;
    pid_t conv_pid;
    char session_id[128];
    time_t start_time;
    time_t scheduled_time;
    char scheduled_session_id[128];
    pthread_mutex_t lock; // Added mutex
} g_rec = {0};

Error recording_init(void) {
    if (g_rec.initialized) return ERR_OK;
    
    memset(&g_rec, 0, sizeof(g_rec));
    pthread_mutex_init(&g_rec.lock, NULL);
    
    g_rec.state = STATE_IDLE;
    g_rec.initialized = 1;
    return ERR_OK;
}

void recording_cleanup(void) {
    pthread_mutex_lock(&g_rec.lock);
    if (!g_rec.initialized) {
        pthread_mutex_unlock(&g_rec.lock);
        return;
    }

    if (g_rec.rec_pid > 0) {
        kill(g_rec.rec_pid, SIGKILL);
        waitpid(g_rec.rec_pid, NULL, 0);
    }
    if (g_rec.conv_pid > 0) {
        kill(g_rec.conv_pid, SIGKILL);
        waitpid(g_rec.conv_pid, NULL, 0);
    }
    g_rec.initialized = 0;
    pthread_mutex_unlock(&g_rec.lock);
    pthread_mutex_destroy(&g_rec.lock);
}

Error recording_get_info(RecordingInfo *out) {
    if (!out) return ERR_INVALID_PARAM;
    
    pthread_mutex_lock(&g_rec.lock);
    if (!g_rec.initialized) {
        pthread_mutex_unlock(&g_rec.lock);
        return ERR_IO;
    }
    
    // Check conversion process status
    if (g_rec.state == STATE_CONVERTING && g_rec.conv_pid > 0) {
        int status;
        if (waitpid(g_rec.conv_pid, &status, WNOHANG) != 0) {
            g_rec.conv_pid = 0;
            g_rec.state = STATE_IDLE;
        }
    }
    
    memset(out, 0, sizeof(*out));
    out->state = g_rec.state;
    strncpy(out->session_id, g_rec.session_id, sizeof(out->session_id) - 1);
    out->start_time = g_rec.start_time;
    out->scheduled_time = g_rec.scheduled_time;
    out->duration_sec = (g_rec.state == STATE_RECORDING) ?
                        (int)(time(NULL) - g_rec.start_time) : 0;
    
    pthread_mutex_unlock(&g_rec.lock);
    return ERR_OK;
}

static Error write_metadata(const char *session_id, time_t scheduled) {
    char path[512];
    path_meta(path, sizeof(path), session_id, 0);
    
    json_t *j = json_object();
    if (!j) return ERR_IO;
    
    json_object_set_new(j, "session_id", json_string(session_id));
    json_object_set_new(j, "node_id", json_string(cfg()->node_id));
    if (scheduled > 0) {
        json_object_set_new(j, "scheduled_time", json_integer(scheduled));
    }
    json_object_set_new(j, "start_time", json_integer(time(NULL)));
    
    int ret = json_dump_file(j, path, JSON_INDENT(2));
    json_decref(j);
    
    return (ret == 0) ? ERR_OK : ERR_IO;
}

static void start_conversion(const char *session_id) {
    char h264[512], mp4[512];
    path_video(h264, sizeof(h264), session_id, 1, "h264");
    path_video(mp4, sizeof(mp4), session_id, 1, "mp4");
    
    char *args[] = {"ffmpeg", "-y", "-i", h264, "-c:v", "copy",
                    "-movflags", "+faststart", mp4, NULL};
    
    g_rec.conv_pid = spawn("ffmpeg", args, path_video_log());
    if (g_rec.conv_pid > 0) {
        g_rec.state = STATE_CONVERTING;
        logger("MP4 conversion started: %s", session_id);
    } else {
        logger("Warning: MP4 conversion failed to start");
        g_rec.state = STATE_IDLE;
    }
}

// Internal version without locking, used by public start and scheduler
static Error _recording_start_internal(const char *session_id, time_t scheduled) {
    if (g_rec.state != STATE_IDLE) return ERR_BUSY;
    
    unsigned long total, free;
    int pct;
    storage_info(&total, &free, &pct);
    if (free < (unsigned long)cfg()->min_space_mb) {
        return ERR_NO_SPACE;
    }
    
    char sdir[512];
    path_session(sdir, sizeof(sdir), session_id, 0);
    if (mkdir(sdir, 0755) != 0 && errno != EEXIST) {
        logger("Error: Failed to create session directory: %s", sdir);
        return ERR_IO;
    }
    
    Error err = write_metadata(session_id, scheduled);
    if (err != ERR_OK) {
        logger("Error: Failed to write metadata");
        return err;
    }
    
    char vfile[512], tfile[512];
    path_video(vfile, sizeof(vfile), session_id, 0, "h264");
    snprintf(tfile, sizeof(tfile), "%s/timestamps.txt", sdir);
    
    char wstr[16], hstr[16], bstr[16];
    snprintf(wstr, sizeof(wstr), "%d", cfg()->width);
    snprintf(hstr, sizeof(hstr), "%d", cfg()->height);
    snprintf(bstr, sizeof(bstr), "%d", cfg()->bitrate);
    
    // Using rpicam-vid (libcamera)
    char *args[] = {"rpicam-vid", "-t", "0",
                    "--width", wstr, "--height", hstr,
                    "--bitrate", bstr, "--framerate", "30",
                    "--level", "4.2", "--denoise", "cdn_off",
                    "-n", "--inline", "--save-pts", tfile,
                    "-o", vfile, NULL};
    
    g_rec.rec_pid = spawn("rpicam-vid", args, path_video_log());
    if (g_rec.rec_pid < 0) {
        logger("Error: Failed to spawn rpicam-vid");
        return ERR_SPAWN_FAILED;
    }
    
    strncpy(g_rec.session_id, session_id, sizeof(g_rec.session_id) - 1);
    g_rec.session_id[sizeof(g_rec.session_id) - 1] = '\0';
    g_rec.start_time = time(NULL);
    g_rec.state = STATE_RECORDING;
    
    logger("Recording started: %s (pid=%d)", session_id, g_rec.rec_pid);
    return ERR_OK;
}

Error recording_start(const char *session_id, time_t scheduled) {
    if (!g_rec.initialized) return ERR_IO;
    if (!session_id || session_id[0] == '\0') return ERR_INVALID_PARAM;
    
    pthread_mutex_lock(&g_rec.lock);
    Error err = _recording_start_internal(session_id, scheduled);
    pthread_mutex_unlock(&g_rec.lock);
    
    return err;
}

Error recording_stop(void) {
    pthread_mutex_lock(&g_rec.lock);
    
    if (!g_rec.initialized) {
        pthread_mutex_unlock(&g_rec.lock);
        return ERR_IO;
    }
    if (g_rec.state != STATE_RECORDING) {
        pthread_mutex_unlock(&g_rec.lock);
        return ERR_NOT_RECORDING;
    }
    
    logger("Stopping recording: %s (pid=%d)", g_rec.session_id, g_rec.rec_pid);
    
    pid_t pid_to_stop = g_rec.rec_pid;
    int timeout = cfg()->stop_timeout;
    
    int stopped = stop_pid(pid_to_stop, timeout);
    if (stopped != 0) {
        logger("Warning: Had to force-kill recording process");
    }
    
    char old_path[512], new_path[512];
    path_session(old_path, sizeof(old_path), g_rec.session_id, 0);
    path_session(new_path, sizeof(new_path), g_rec.session_id, 1);
    
    if (rename(old_path, new_path) != 0) {
        logger("Warning: Failed to move recording to completed");
    }
    
    char session_copy[128];
    strncpy(session_copy, g_rec.session_id, sizeof(session_copy) - 1);
    session_copy[sizeof(session_copy) - 1] = '\0';
    
    g_rec.rec_pid = 0;
    g_rec.session_id[0] = '\0';
    g_rec.start_time = 0;
    
    // Conversion runs in background, we can start it and return
    start_conversion(session_copy);
    
    pthread_mutex_unlock(&g_rec.lock);
    return ERR_OK;
}

Error recording_schedule(time_t when, const char *session_id) {
    if (!session_id || session_id[0] == '\0') return ERR_INVALID_PARAM;
    if (when <= time(NULL)) return ERR_INVALID_TIME;
    
    pthread_mutex_lock(&g_rec.lock);
    
    if (!g_rec.initialized) {
        pthread_mutex_unlock(&g_rec.lock);
        return ERR_IO;
    }
    if (g_rec.state != STATE_IDLE) {
        pthread_mutex_unlock(&g_rec.lock);
        return ERR_BUSY;
    }
    
    g_rec.scheduled_time = when;
    strncpy(g_rec.scheduled_session_id, session_id,
            sizeof(g_rec.scheduled_session_id) - 1);
    g_rec.scheduled_session_id[sizeof(g_rec.scheduled_session_id) - 1] = '\0';
    g_rec.state = STATE_SCHEDULED;
    
    logger("Recording scheduled for %lld: %s", (long long)when, session_id);
    
    pthread_mutex_unlock(&g_rec.lock);
    return ERR_OK;
}

Error recording_cancel_scheduled(void) {
    pthread_mutex_lock(&g_rec.lock);
    
    if (!g_rec.initialized) {
        pthread_mutex_unlock(&g_rec.lock);
        return ERR_IO;
    }
    if (g_rec.state != STATE_SCHEDULED) {
        pthread_mutex_unlock(&g_rec.lock);
        return ERR_NOT_SCHEDULED;
    }
    
    g_rec.scheduled_time = 0;
    g_rec.scheduled_session_id[0] = '\0';
    g_rec.state = STATE_IDLE;
    
    logger("Cancelled scheduled recording");
    
    pthread_mutex_unlock(&g_rec.lock);
    return ERR_OK;
}

void recording_check_scheduled(void) {
    // This is called from main loop
    pthread_mutex_lock(&g_rec.lock);
    
    if (!g_rec.initialized) {
        pthread_mutex_unlock(&g_rec.lock);
        return;
    }
    
    if (g_rec.state == STATE_SCHEDULED && time(NULL) >= g_rec.scheduled_time) {
        logger("Starting scheduled recording: %s", g_rec.scheduled_session_id);
        
        char session_copy[128];
        strncpy(session_copy, g_rec.scheduled_session_id, sizeof(session_copy) - 1);
        session_copy[sizeof(session_copy) - 1] = '\0';
        
        time_t sched_time = g_rec.scheduled_time;
        
        g_rec.scheduled_time = 0;
        g_rec.scheduled_session_id[0] = '\0';
        
        // Use internal start to avoid deadlock (since we already hold lock)
        Error err = _recording_start_internal(session_copy, sched_time);
        
        if (err != ERR_OK) {
            logger("ERROR: Failed to start scheduled recording: %s",
                 error_string(err));
            g_rec.state = STATE_IDLE;
        }
    }
    
    pthread_mutex_unlock(&g_rec.lock);
}

