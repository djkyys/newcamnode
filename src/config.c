#include "config.h"
#include <stdlib.h>
#include <string.h>

static Config g_cfg;

const Config* cfg(void) { return &g_cfg; }

static int getenv_int(const char *name, int def) {
    const char *v = getenv(name);
    return v ? atoi(v) : def;
}

void cfg_init(void) {
    const char *id = getenv("NODE_ID");
    strncpy(g_cfg.node_id, id ? id : "camera_node", sizeof(g_cfg.node_id)-1);
    
    g_cfg.port = getenv_int("API_PORT", 8080);
    g_cfg.width = getenv_int("VIDEO_WIDTH", 1296);
    g_cfg.height = getenv_int("VIDEO_HEIGHT", 972);
    g_cfg.fps = getenv_int("VIDEO_FPS", 25);
    g_cfg.bitrate = getenv_int("VIDEO_BITRATE", 3000000);
    g_cfg.min_space_mb = getenv_int("MIN_SPACE_MB", 500);
    g_cfg.stop_timeout = getenv_int("STOP_TIMEOUT", 5);
}

