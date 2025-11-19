#include "log.h"
#include <stdio.h>
#include <stdarg.h>
#include <time.h>

static char g_path[256];

void log_init(const char *path) {
    snprintf(g_path, sizeof(g_path), "%s", path);
}

void logger(const char *fmt, ...) {
    FILE *f = fopen(g_path, "a");
    if (!f) return;
    
    time_t t = time(NULL);
    char ts[32];
    strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", localtime(&t));
    
    fprintf(f, "[%s] ", ts);
    va_list args;
    va_start(args, fmt);
    vfprintf(f, fmt, args);
    va_end(args);
    fprintf(f, "\n");
    fclose(f);
}

