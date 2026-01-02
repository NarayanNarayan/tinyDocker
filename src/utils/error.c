#include "tinydocker.h"

static const char *error_messages[] = {
    [ERR_OK] = "Success",
    [ERR_GENERIC] = "Generic error",
    [ERR_NO_MEMORY] = "Out of memory",
    [ERR_INVALID_ARG] = "Invalid argument",
    [ERR_NOT_FOUND] = "Not found",
    [ERR_ALREADY_EXISTS] = "Already exists",
    [ERR_PERMISSION] = "Permission denied",
    [ERR_NAMESPACE] = "Namespace error",
    [ERR_CGROUP] = "Cgroup error",
    [ERR_MOUNT] = "Mount error",
    [ERR_NETWORK] = "Network error",
    [ERR_IMAGE] = "Image error",
    [ERR_CONTAINER] = "Container error",
    [ERR_SYSCALL] = "System call failed"
};

const char *error_string(error_code_t code) {
    if (code >= 0 && code < sizeof(error_messages) / sizeof(error_messages[0])) {
        return error_messages[code];
    }
    return "Unknown error";
}

void error_print(error_code_t code, const char *msg) {
    fprintf(stderr, "Error: %s: %s\n", msg, error_string(code));
}

void error_print_errno(const char *msg) {
    fprintf(stderr, "Error: %s: %s\n", msg, strerror(errno));
}

