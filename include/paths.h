#ifndef PATHS_H
#define PATHS_H

#include <stddef.h>

void paths_init(const char *base_dir);
const char* path_base(void);
const char* path_logs(void);
const char* path_node_log(void);
const char* path_video_log(void);
const char* path_recordings(void);
const char* path_active(void);
const char* path_completed(void);

void path_session(char *buf, size_t sz, const char *sid, int done);
void path_video(char *buf, size_t sz, const char *sid, int done, const char *ext);
void path_meta(char *buf, size_t sz, const char *sid, int done);

#endif

