#include "tinydocker.h"

int user_ns_setup(pid_t pid, uid_t uid_inside, uid_t uid_outside, 
                  gid_t gid_inside, gid_t gid_outside) {
    LOG_DEBUG("Setting up user namespace mappings");
    
    /* Setup UID mapping */
    if (user_ns_map_uid(pid, uid_inside, uid_outside, 1) < 0) {
        LOG_ERROR("Failed to setup UID mapping");
        return -1;
    }
    
    /* Setup GID mapping */
    if (user_ns_map_gid(pid, gid_inside, gid_outside, 1) < 0) {
        LOG_ERROR("Failed to setup GID mapping");
        return -1;
    }
    
    LOG_DEBUG("User namespace setup complete");
    return 0;
}

int user_ns_map_uid(pid_t pid, uid_t inside_id, uid_t outside_id, size_t length) {
    return setup_uid_map(pid, inside_id, outside_id, length);
}

int user_ns_map_gid(pid_t pid, gid_t inside_id, gid_t outside_id, size_t length) {
    return setup_gid_map(pid, inside_id, outside_id, length);
}

bool user_ns_supported(void) {
    /* Check if user namespaces are enabled */
    if (access("/proc/self/ns/user", F_OK) == 0) {
        return true;
    }
    return false;
}

