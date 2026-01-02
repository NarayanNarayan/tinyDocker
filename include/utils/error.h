#ifndef ERROR_H
#define ERROR_H

#include <errno.h>
#include <string.h>

/* Error codes */
typedef enum {
    ERR_OK = 0,
    ERR_GENERIC = 1,
    ERR_NO_MEMORY = 2,
    ERR_INVALID_ARG = 3,
    ERR_NOT_FOUND = 4,
    ERR_ALREADY_EXISTS = 5,
    ERR_PERMISSION = 6,
    ERR_NAMESPACE = 7,
    ERR_CGROUP = 8,
    ERR_MOUNT = 9,
    ERR_NETWORK = 10,
    ERR_IMAGE = 11,
    ERR_CONTAINER = 12,
    ERR_SYSCALL = 13
} error_code_t;

/* Error handling functions */
const char *error_string(error_code_t code);
void error_print(error_code_t code, const char *msg);
void error_print_errno(const char *msg);

/* Error macros */
#define CHECK_NULL(ptr, msg) \
    do { \
        if ((ptr) == NULL) { \
            LOG_ERROR("%s: %s", msg, strerror(errno)); \
            return ERR_NO_MEMORY; \
        } \
    } while(0)

#define CHECK_SYSCALL(call, msg) \
    do { \
        if ((call) == -1) { \
            LOG_ERROR("%s: %s", msg, strerror(errno)); \
            return ERR_SYSCALL; \
        } \
    } while(0)

#define CHECK_ERROR(call, msg) \
    do { \
        error_code_t _err = (call); \
        if (_err != ERR_OK) { \
            LOG_ERROR("%s: %s", msg, error_string(_err)); \
            return _err; \
        } \
    } while(0)

#endif /* ERROR_H */

