#include "server.h"
#include "recording.h"
#include "storage.h"
#include "errors.h"
#include "utils.h"
#include <microhttpd.h>
#include <string.h>
#include <time.h>

static struct MHD_Daemon *g_srv = NULL;

static enum MHD_Result h_ready(struct MHD_Connection *c) {
    RecordingInfo info;
    Error err = recording_get_info(&info);
    if (err != ERR_OK) {
        return http_err(c, 500, error_string(err));
    }
    
    json_t *j = J();
    Jb(j, "ready", info.state == STATE_IDLE);
    Js(j, "state", info.state == STATE_IDLE ? "idle" :
                   info.state == STATE_RECORDING ? "recording" :
                   info.state == STATE_CONVERTING ? "converting" : "scheduled");
    
    if (info.state == STATE_RECORDING) {
        Js(j, "session_id", info.session_id);
        Ji(j, "duration", info.duration_sec);
    }
    
    return http_json(c, 200, j);
}

static enum MHD_Result h_status(struct MHD_Connection *c) {
    RecordingInfo info;
    Error err = recording_get_info(&info);
    if (err != ERR_OK) {
        return http_err(c, 500, error_string(err));
    }
    
    unsigned long total, free;
    int pct;
    storage_info(&total, &free, &pct);
    
    json_t *j = J();
    Js(j, "state", info.state == STATE_IDLE ? "idle" :
                   info.state == STATE_RECORDING ? "recording" :
                   info.state == STATE_CONVERTING ? "converting" : "scheduled");
    Jb(j, "recording", info.state == STATE_RECORDING);
    
    if (info.state == STATE_RECORDING) {
        Js(j, "session_id", info.session_id);
        Ji(j, "duration", info.duration_sec);
    }
    
    json_t *stor = J();
    Ji(stor, "total_mb", total);
    Ji(stor, "free_mb", free);
    Ji(stor, "used_percent", pct);
    json_object_set_new(j, "storage", stor);
    
    return http_json(c, 200, j);
}

static enum MHD_Result h_recordings(struct MHD_Connection *c) {
    RecordingList *list = NULL;
    Error err = storage_list_create(&list);
    if (err != ERR_OK) {
        return http_err(c, 500, error_string(err));
    }
    
    json_t *j = J();
    Ji(j, "count", storage_list_count(list));
    
    json_error_t jerr;
    json_t *arr = json_loads(storage_list_json(list), 0, &jerr);
    if (arr) {
        json_object_set_new(j, "recordings", arr);
    } else {
        json_object_set_new(j, "recordings", json_array());
    }
    
    storage_list_free(list);
    return http_json(c, 200, j);
}

static enum MHD_Result h_start(struct MHD_Connection *c) {
    const char *sched_str = MHD_lookup_connection_value(c, MHD_GET_ARGUMENT_KIND, "scheduled");
    const char *sid = MHD_lookup_connection_value(c, MHD_GET_ARGUMENT_KIND, "session_id");
    
    time_t sched = sched_str ? (time_t)atoll(sched_str) : 0;
    
    char gen_sid[128];
    if (!sid || !*sid) {
        time_t t = sched ? sched : time(NULL);
        struct tm *tm = localtime(&t);
        snprintf(gen_sid, sizeof(gen_sid), "s_%04d%02d%02d_%02d%02d%02d",
                tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday,
                tm->tm_hour, tm->tm_min, tm->tm_sec);
        sid = gen_sid;
    }
    
    Error err = sched ? recording_schedule(sched, sid) :
                        recording_start(sid, 0);
    
    if (err != ERR_OK) {
        int code = (err == ERR_BUSY) ? 409 :
                   (err == ERR_NO_SPACE) ? 507 :
                   (err == ERR_INVALID_TIME || err == ERR_INVALID_PARAM) ? 400 : 500;
        return http_err(c, code, error_string(err));
    }
    
    json_t *j = J();
    Js(j, "status", sched ? "scheduled" : "started");
    Js(j, "session_id", sid);
    return http_json(c, 200, j);
}

static enum MHD_Result h_stop(struct MHD_Connection *c) {
    Error err = recording_stop();
    if (err != ERR_OK) {
        int code = (err == ERR_NOT_RECORDING) ? 400 : 500;
        return http_err(c, code, error_string(err));
    }
    return http_ok(c, "stopped");
}

static enum MHD_Result h_cancel(struct MHD_Connection *c) {
    Error err = recording_cancel_scheduled();
    if (err != ERR_OK) {
        int code = (err == ERR_NOT_SCHEDULED) ? 400 : 500;
        return http_err(c, code, error_string(err));
    }
    return http_ok(c, "cancelled");
}

static enum MHD_Result h_delete(struct MHD_Connection *c, const char *sid) {
    Error err = storage_delete(sid);
    if (err != ERR_OK) {
        int code = (err == ERR_NOT_FOUND) ? 404 : 500;
        return http_err(c, code, error_string(err));
    }
    return http_ok(c, "deleted");
}

static enum MHD_Result route(void *cls, struct MHD_Connection *c,
        const char *url, const char *method, const char *ver,
        const char *up, size_t *upsz, void **ctx) {
    
    if (strcmp(method, "OPTIONS") == 0) return http_ok(c, "ok");
    
    if (!strcmp(url, "/ready") && !strcmp(method, "GET")) return h_ready(c);
    if (!strcmp(url, "/status") && !strcmp(method, "GET")) return h_status(c);
    if (!strcmp(url, "/recordings") && !strcmp(method, "GET")) return h_recordings(c);
    if (!strcmp(url, "/start") && !strcmp(method, "POST")) return h_start(c);
    if (!strcmp(url, "/stop") && !strcmp(method, "POST")) return h_stop(c);
    if (!strcmp(url, "/scheduled") && !strcmp(method, "DELETE")) return h_cancel(c);
    
    if (!strncmp(url, "/recordings/", 12) && !strcmp(method, "DELETE"))
        return h_delete(c, url + 12);
    
    return http_err(c, 404, "Not found");
}

int srv_start(int port) {
    Error err = recording_init();
    if (err != ERR_OK) return -1;
    
    g_srv = MHD_start_daemon(MHD_USE_SELECT_INTERNALLY, port,
                             NULL, NULL, &route, NULL, MHD_OPTION_END);
    return g_srv ? 0 : -1;
}

void srv_stop(void) {
    if (g_srv) {
        MHD_stop_daemon(g_srv);
        g_srv = NULL;
    }
    recording_cleanup();
}

