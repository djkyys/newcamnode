#ifndef ERRORS_H
#define ERRORS_H

typedef enum {
    ERR_OK = 0,
    ERR_BUSY,
    ERR_NOT_RECORDING,
    ERR_NOT_SCHEDULED,
    ERR_INVALID_PARAM,
    ERR_INVALID_TIME,
    ERR_NO_SPACE,
    ERR_SPAWN_FAILED,
    ERR_IO,
    ERR_NOT_FOUND
} Error;

const char* error_string(Error err);

#endif

