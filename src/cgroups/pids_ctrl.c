#include "tinydocker.h"

int pids_set_limit(const char *container_name, int64_t max_pids) {
    char cgroup_path[PATH_MAX];
    char pids_max_path[PATH_MAX];
    char value[64];
    
    if (max_pids <= 0) {
        return 0;  /* No limit */
    }
    
    cgroup_get_path(container_name, cgroup_path, sizeof(cgroup_path));
    snprintf(pids_max_path, sizeof(pids_max_path), "%s/pids.max", cgroup_path);
    
    if (max_pids < 0) {
        snprintf(value, sizeof(value), "max");
    } else {
        snprintf(value, sizeof(value), "%ld", max_pids);
    }
    
    if (write_file(pids_max_path, value) < 0) {
        LOG_ERROR("Failed to set PIDs limit: %s", strerror(errno));
        return -1;
    }
    
    LOG_DEBUG("Set PIDs limit to %ld for %s", max_pids, container_name);
    return 0;
}

int64_t pids_get_current(const char *container_name) {
    char cgroup_path[PATH_MAX];
    char pids_current_path[PATH_MAX];
    char buffer[64];
    
    cgroup_get_path(container_name, cgroup_path, sizeof(cgroup_path));
    snprintf(pids_current_path, sizeof(pids_current_path), 
             "%s/pids.current", cgroup_path);
    
    if (read_file(pids_current_path, buffer, sizeof(buffer)) < 0) {
        return -1;
    }
    
    return atoll(buffer);
}

int64_t pids_get_limit(const char *container_name) {
    char cgroup_path[PATH_MAX];
    char pids_max_path[PATH_MAX];
    char buffer[64];
    
    cgroup_get_path(container_name, cgroup_path, sizeof(cgroup_path));
    snprintf(pids_max_path, sizeof(pids_max_path), "%s/pids.max", cgroup_path);
    
    if (read_file(pids_max_path, buffer, sizeof(buffer)) < 0) {
        return -1;
    }
    
    if (strcmp(buffer, "max\n") == 0) {
        return -1;  /* No limit */
    }
    
    return atoll(buffer);
}

