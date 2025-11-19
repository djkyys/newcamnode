#include "paths.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static char g_base[512], g_logs[512], g_rec[512], g_act[512], g_cmp[512];
static char g_nlog[512], g_vlog[512];

void paths_init(const char *base) {
    const char *b = base ? base : getenv("DATA_PATH");
    if (!b) b = "/home/pi/data";
    
    snprintf(g_base, sizeof(g_base), "%s", b);
    snprintf(g_logs, sizeof(g_logs), "%s/logs", b);
    snprintf(g_rec, sizeof(g_rec), "%s/recordings", b);
    snprintf(g_act, sizeof(g_act), "%s/active", g_rec);
    snprintf(g_cmp, sizeof(g_cmp), "%s/completed", g_rec);
    snprintf(g_nlog, sizeof(g_nlog), "%s/node.log", g_logs);
    snprintf(g_vlog, sizeof(g_vlog), "%s/video.log", g_logs);
    
    mkdir(g_base, 0755);
    mkdir(g_logs, 0755);
    mkdir(g_rec, 0755);
    mkdir(g_act, 0755);
    mkdir(g_cmp, 0755);
}

const char* path_base(void) { return g_base; }
const char* path_logs(void) { return g_logs; }
const char* path_node_log(void) { return g_nlog; }
const char* path_video_log(void) { return g_vlog; }
const char* path_recordings(void) { return g_rec; }
const char* path_active(void) { return g_act; }
const char* path_completed(void) { return g_cmp; }

void path_session(char *buf, size_t sz, const char *sid, int done) {
    snprintf(buf, sz, "%s/%s", done ? g_cmp : g_act, sid);
}

void path_video(char *buf, size_t sz, const char *sid, int done, const char *ext) {
    char d[512];
    path_session(d, sizeof(d), sid, done);
    snprintf(buf, sz, "%s/video.%s", d, ext);
}

void path_meta(char *buf, size_t sz, const char *sid, int done) {
    char d[512];
    path_session(d, sizeof(d), sid, done);
    snprintf(buf, sz, "%s/metadata.json", d);
}

