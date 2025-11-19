#include <stdio.h>
#include <signal.h>
#include <unistd.h>
#include "config.h"
#include "paths.h"
#include "log.h"
#include "recording.h"
#include "server.h"

static volatile int running = 1;

static void sighand(int s) {
    running = 0;
    srv_stop();
}

int main(void) {
    printf("Camera Node Starting...\n");
    
    cfg_init();
    paths_init(NULL);
    log_init(path_node_log());
    
    logger("=== Node Started: %s ===", cfg()->node_id);
    printf("✓ Node: %s\n", cfg()->node_id);
    printf("✓ Data: %s\n", path_base());
    
    signal(SIGINT, sighand);
    signal(SIGTERM, sighand);
    
    if (srv_start(cfg()->port)) {
        fprintf(stderr, "Failed to start server\n");
        return 1;
    }
    printf("✓ API: http://localhost:%d\n", cfg()->port);
    
    while (running) {
        recording_check_scheduled();
        sleep(1);
    }
    
    logger("=== Node Stopped ===");
    return 0;
}

