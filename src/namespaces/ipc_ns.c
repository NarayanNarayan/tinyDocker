#include "tinydocker.h"
#include <sys/ipc.h>
#include <sys/sem.h>

int ipc_setup(void) {
    /* IPC namespace is automatically isolated by CLONE_NEWIPC */
    /* No additional setup required */
    LOG_DEBUG("IPC namespace initialized");
    return 0;
}

int ipc_check_isolation(void) {
    /* Try to access System V IPC resources to verify isolation */
    key_t key = ftok("/tmp", 'T');
    if (key == -1) {
        return 0;  /* Can't check, assume OK */
    }
    
    /* Try to get semaphore set - should fail in new namespace */
    int semid = semget(key, 1, 0666);
    if (semid == -1) {
        LOG_DEBUG("IPC namespace is isolated");
        return 0;
    }
    
    LOG_WARN("IPC namespace may not be properly isolated");
    return -1;
}

