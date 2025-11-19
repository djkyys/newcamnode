#ifndef CONFIG_H
#define CONFIG_H

typedef struct {
    char node_id[64];
    int port;
    int width, height, fps, bitrate;
    int min_space_mb;
    int stop_timeout;
} Config;

const Config* cfg(void);
void cfg_init(void);

#endif

