#ifndef STORAGE_H
#define STORAGE_H

#include "errors.h"

typedef struct RecordingList RecordingList;

Error storage_list_create(RecordingList **list);
int storage_list_count(const RecordingList *list);
const char* storage_list_json(const RecordingList *list);
void storage_list_free(RecordingList *list);
Error storage_delete(const char *session_id);

#endif

