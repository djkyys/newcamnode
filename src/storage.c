#include "storage.h"
#include "paths.h"
#include "log.h"
#include "utils.h"
#include <sys/stat.h>
#include <dirent.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

struct RecordingList {
    json_t *array;
    char *json_cache;
};

Error storage_list_create(RecordingList **list) {
    if (!list) return ERR_INVALID_PARAM;
    
    *list = calloc(1, sizeof(RecordingList));
    if (!*list) return ERR_IO;
    
    (*list)->array = json_array();
    if (!(*list)->array) {
        free(*list);
        *list = NULL;
        return ERR_IO;
    }
    
    DIR *d = opendir(path_completed());
    if (!d) {
        json_decref((*list)->array);
        free(*list);
        *list = NULL;
        return ERR_IO;
    }
    
    struct dirent *e;
    while ((e = readdir(d))) {
        if (e->d_name[0] == '.') continue;
        
        char mpath[512];
        path_meta(mpath, sizeof(mpath), e->d_name, 1);
        
        json_t *meta = json_load_file(mpath, 0, NULL);
        if (!meta) continue;
        
        char h264[512], mp4[512];
        path_video(h264, sizeof(h264), e->d_name, 1, "h264");
        path_video(mp4, sizeof(mp4), e->d_name, 1, "mp4");
        
        struct stat st;
        if (stat(h264, &st) == 0) {
            json_object_set_new(meta, "h264_size", json_integer(st.st_size));
        }
        if (stat(mp4, &st) == 0) {
            json_object_set_new(meta, "mp4_size", json_integer(st.st_size));
            json_object_set_new(meta, "has_mp4", json_true());
        } else {
            json_object_set_new(meta, "has_mp4", json_false());
        }
        
        json_array_append_new((*list)->array, meta);
    }
    closedir(d);
    
    return ERR_OK;
}

int storage_list_count(const RecordingList *list) {
    if (!list || !list->array) return 0;
    return json_array_size(list->array);
}

const char* storage_list_json(const RecordingList *list) {
    if (!list || !list->array) return "[]";
    
    if (!list->json_cache) {
        ((RecordingList*)list)->json_cache = json_dumps(list->array, JSON_COMPACT);
    }
    
    return list->json_cache ? list->json_cache : "[]";
}

void storage_list_free(RecordingList *list) {
    if (!list) return;
    
    if (list->array) {
        json_decref(list->array);
    }
    if (list->json_cache) {
        free(list->json_cache);
    }
    free(list);
}

Error storage_delete(const char *session_id) {
    if (!session_id || session_id[0] == '\0') {
        return ERR_INVALID_PARAM;
    }
    
    char path[512];
    path_session(path, sizeof(path), session_id, 1);
    
    if (access(path, F_OK) != 0) {
        return ERR_NOT_FOUND;
    }
    
    char cmd[1024];
    snprintf(cmd, sizeof(cmd), "rm -rf %s", path);
    
    if (system(cmd) != 0) {
        return ERR_IO;
    }
    
    logger("Deleted recording: %s", session_id);
    return ERR_OK;
}

