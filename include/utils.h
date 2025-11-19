#ifndef UTILS_H
#define UTILS_H

#include <jansson.h>
#include <microhttpd.h>
#include <sys/types.h>

// JSON helpers
json_t* J(void);
void Js(json_t *j, const char *k, const char *v);
void Ji(json_t *j, const char *k, long long v);
void Jb(json_t *j, const char *k, int v);

// HTTP helpers
enum MHD_Result http_json(struct MHD_Connection *c, int code, json_t *j);
enum MHD_Result http_ok(struct MHD_Connection *c, const char *msg);
enum MHD_Result http_err(struct MHD_Connection *c, int code, const char *msg);

// Process helpers
pid_t spawn(const char *cmd, char **args, const char *log);
int stop_pid(pid_t pid, int timeout);

// Storage info
void storage_info(unsigned long *total_mb, unsigned long *free_mb, int *pct);

#endif

