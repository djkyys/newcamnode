#include "errors.h"

const char* error_string(Error err) {
    switch (err) {
        case ERR_OK: return "Success";
        case ERR_BUSY: return "System is busy";
        case ERR_NOT_RECORDING: return "Not currently recording";
        case ERR_NOT_SCHEDULED: return "No scheduled recording";
        case ERR_INVALID_PARAM: return "Invalid parameter";
        case ERR_INVALID_TIME: return "Scheduled time is in the past";
        case ERR_NO_SPACE: return "Insufficient disk space";
        case ERR_SPAWN_FAILED: return "Failed to start recording process";
        case ERR_IO: return "File I/O error";
        case ERR_NOT_FOUND: return "Recording not found";
        default: return "Unknown error";
    }
}

