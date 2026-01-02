#include "tinydocker.h"
#include <sys/wait.h>

int pid_ns_init(void) {
    pid_t pid = getpid();
    LOG_DEBUG("PID namespace initialized (PID: %d)", pid);
    
    /* In a PID namespace, init (PID 1) must reap orphaned children */
    if (pid == 1) {
        LOG_DEBUG("Running as PID 1 in namespace - will reap zombies");
    }
    
    return 0;
}

bool pid_ns_is_init(void) {
    return getpid() == 1;
}

int pid_ns_reap_zombies(void) {
    /* Reap zombie processes */
    int status;
    pid_t pid;
    int reaped = 0;
    
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        reaped++;
        LOG_DEBUG("Reaped zombie process PID %d", pid);
    }
    
    return reaped;
}

