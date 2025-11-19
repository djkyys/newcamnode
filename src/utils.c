#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE
#include "utils.h"
#include "paths.h"
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <sys/statvfs.h>
#include <string.h>
#include <stdio.h>

// JSON helpers
json_t* J(void) { return json_object(); }

void Js(json_t *j, const char *k, const char *v) {
    json_object_set_new(j, k, json_string(v));
}

void Ji(json_t *j, const char *k, long long v) {
    json_object_set_new(j, k, json_integer(v));
}

void Jb(json_t *j, const char *k, int v) {
    json_object_set_new(j, k, json_boolean(v));
}

// HTTP helpers
enum MHD_Result http_json(struct MHD_Connection *c, int code, json_t *j) {
    char *s = json_dumps(j, JSON_COMPACT);
    struct MHD_Response *r = MHD_create_response_from_buffer(
        strlen(s), s, MHD_RESPMEM_MUST_FREE);
    MHD_add_response_header(r, "Content-Type", "application/json");
    MHD_add_response_header(r, "Access-Control-Allow-Origin", "*");
    enum MHD_Result ret = MHD_queue_response(c, code, r);
    MHD_destroy_response(r);
    json_decref(j);
    return ret;
}

enum MHD_Result http_ok(struct MHD_Connection *c, const char *msg) {
    json_t *j = J();
    Js(j, "status", msg);
    return http_json(c, 200, j);
}

enum MHD_Result http_err(struct MHD_Connection *c, int code, const char *msg) {
    json_t *j = J();
    Js(j, "error", msg);
    return http_json(c, code, j);
}

// Process helpers
pid_t spawn(const char *cmd, char **args, const char *log) {
    pid_t pid = fork();
    if (pid == 0) {
        if (log) {
            FILE *f = fopen(log, "a");
            if (f) {
                dup2(fileno(f), 1);
                dup2(fileno(f), 2);
                fclose(f);
            }
        }
        execvp(cmd, args);
        exit(1);
    }
    return pid;
}

int stop_pid(pid_t pid, int timeout) {
    kill(pid, SIGINT);
    for (int i = 0; i < timeout * 10; i++) {
        int s;
        if (waitpid(pid, &s, WNOHANG)) return 0;
        usleep(100000);
    }
    kill(pid, SIGKILL);
    waitpid(pid, NULL, 0);
    return -1;
}

// Storage info
void storage_info(unsigned long *total_mb, unsigned long *free_mb, int *pct) {
    struct statvfs vfs;
    *total_mb = *free_mb = *pct = 0;
    
    if (statvfs(path_recordings(), &vfs) == 0) {
        unsigned long tot = vfs.f_blocks * vfs.f_frsize / (1024 * 1024);
        unsigned long fre = vfs.f_bfree * vfs.f_frsize / (1024 * 1024);
        *total_mb = tot;
        *free_mb = fre;
        if (tot > 0) *pct = ((tot - fre) * 100) / tot;
    }
}

