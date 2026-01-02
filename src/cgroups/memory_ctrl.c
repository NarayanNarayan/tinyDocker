#include "tinydocker.h"

int memory_set_limits(const char *container_name, const cgroup_limits_t *limits) {
    int ret = 0;
    
    if (limits->memory_limit > 0) {
        if (memory_set_limit(container_name, limits->memory_limit) < 0) {
            ret = -1;
        }
    }
    
    if (limits->memory_soft_limit > 0) {
        if (memory_set_soft_limit(container_name, limits->memory_soft_limit) < 0) {
            ret = -1;
        }
    }
    
    if (limits->memory_swap_limit > 0) {
        if (memory_set_swap_limit(container_name, limits->memory_swap_limit) < 0) {
            ret = -1;
        }
    }
    
    if (limits->oom_kill_disable) {
        if (memory_set_oom_control(container_name, true) < 0) {
            ret = -1;
        }
    }
    
    return ret;
}

int memory_set_limit(const char *container_name, int64_t limit) {
    char cgroup_path[PATH_MAX];
    char memory_max_path[PATH_MAX];
    char value[64];
    
    cgroup_get_path(container_name, cgroup_path, sizeof(cgroup_path));
    snprintf(memory_max_path, sizeof(memory_max_path), "%s/memory.max", cgroup_path);
    
    if (limit < 0) {
        snprintf(value, sizeof(value), "max");
    } else {
        snprintf(value, sizeof(value), "%ld", limit);
    }
    
    if (write_file(memory_max_path, value) < 0) {
        LOG_ERROR("Failed to set memory limit: %s", strerror(errno));
        return -1;
    }
    
    LOG_DEBUG("Set memory limit to %ld for %s", limit, container_name);
    return 0;
}

int memory_set_soft_limit(const char *container_name, int64_t limit) {
    char cgroup_path[PATH_MAX];
    char memory_high_path[PATH_MAX];
    char value[64];
    
    cgroup_get_path(container_name, cgroup_path, sizeof(cgroup_path));
    snprintf(memory_high_path, sizeof(memory_high_path), "%s/memory.high", cgroup_path);
    
    if (limit < 0) {
        snprintf(value, sizeof(value), "max");
    } else {
        snprintf(value, sizeof(value), "%ld", limit);
    }
    
    if (write_file(memory_high_path, value) < 0) {
        LOG_ERROR("Failed to set memory soft limit: %s", strerror(errno));
        return -1;
    }
    
    LOG_DEBUG("Set memory soft limit to %ld for %s", limit, container_name);
    return 0;
}

int memory_set_swap_limit(const char *container_name, int64_t limit) {
    char cgroup_path[PATH_MAX];
    char swap_max_path[PATH_MAX];
    char value[64];
    
    cgroup_get_path(container_name, cgroup_path, sizeof(cgroup_path));
    snprintf(swap_max_path, sizeof(swap_max_path), "%s/memory.swap.max", cgroup_path);
    
    if (limit < 0) {
        snprintf(value, sizeof(value), "max");
    } else {
        snprintf(value, sizeof(value), "%ld", limit);
    }
    
    if (write_file(swap_max_path, value) < 0) {
        LOG_ERROR("Failed to set swap limit: %s", strerror(errno));
        return -1;
    }
    
    LOG_DEBUG("Set swap limit to %ld for %s", limit, container_name);
    return 0;
}

int memory_set_oom_control(const char *container_name, bool disable) {
    char cgroup_path[PATH_MAX];
    char oom_path[PATH_MAX];
    
    cgroup_get_path(container_name, cgroup_path, sizeof(cgroup_path));
    snprintf(oom_path, sizeof(oom_path), "%s/memory.oom.group", cgroup_path);
    
    const char *value = disable ? "1" : "0";
    
    if (write_file(oom_path, value) < 0) {
        LOG_WARN("Failed to set OOM control: %s", strerror(errno));
        return -1;
    }
    
    LOG_DEBUG("Set OOM control to %s for %s", value, container_name);
    return 0;
}

int64_t memory_get_usage(const char *container_name) {
    char cgroup_path[PATH_MAX];
    char memory_current_path[PATH_MAX];
    char buffer[64];
    
    cgroup_get_path(container_name, cgroup_path, sizeof(cgroup_path));
    snprintf(memory_current_path, sizeof(memory_current_path), 
             "%s/memory.current", cgroup_path);
    
    if (read_file(memory_current_path, buffer, sizeof(buffer)) < 0) {
        return -1;
    }
    
    return atoll(buffer);
}

int64_t memory_get_limit(const char *container_name) {
    char cgroup_path[PATH_MAX];
    char memory_max_path[PATH_MAX];
    char buffer[64];
    
    cgroup_get_path(container_name, cgroup_path, sizeof(cgroup_path));
    snprintf(memory_max_path, sizeof(memory_max_path), "%s/memory.max", cgroup_path);
    
    if (read_file(memory_max_path, buffer, sizeof(buffer)) < 0) {
        return -1;
    }
    
    if (strcmp(buffer, "max\n") == 0) {
        return -1;  /* No limit */
    }
    
    return atoll(buffer);
}

