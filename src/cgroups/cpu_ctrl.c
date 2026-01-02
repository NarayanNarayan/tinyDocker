#include "tinydocker.h"

int cpu_set_limits(const char *container_name, const cgroup_limits_t *limits) {
    int ret = 0;
    
    if (limits->cpu_shares > 0) {
        if (cpu_set_shares(container_name, limits->cpu_shares) < 0) {
            ret = -1;
        }
    }
    
    if (limits->cpu_quota > 0 || limits->cpu_period > 0) {
        int64_t quota = limits->cpu_quota > 0 ? limits->cpu_quota : -1;
        int64_t period = limits->cpu_period > 0 ? limits->cpu_period : 100000;
        if (cpu_set_quota(container_name, quota, period) < 0) {
            ret = -1;
        }
    }
    
    if (limits->cpuset_cpus[0] != '\0') {
        if (cpu_set_cpuset(container_name, limits->cpuset_cpus) < 0) {
            ret = -1;
        }
    }
    
    return ret;
}

int cpu_set_shares(const char *container_name, int64_t shares) {
    char cgroup_path[PATH_MAX];
    char cpu_weight_path[PATH_MAX];
    char value[64];
    
    cgroup_get_path(container_name, cgroup_path, sizeof(cgroup_path));
    snprintf(cpu_weight_path, sizeof(cpu_weight_path), "%s/cpu.weight", cgroup_path);
    
    /* Convert shares to weight (cgroup v2 uses weight instead of shares) */
    /* shares range: 2-262144, weight range: 1-10000 */
    int64_t weight = (shares * 10000) / 262144;
    if (weight < 1) weight = 1;
    if (weight > 10000) weight = 10000;
    
    snprintf(value, sizeof(value), "%ld", weight);
    
    if (write_file(cpu_weight_path, value) < 0) {
        LOG_ERROR("Failed to set CPU weight: %s", strerror(errno));
        return -1;
    }
    
    LOG_DEBUG("Set CPU weight to %ld for %s", weight, container_name);
    return 0;
}

int cpu_set_quota(const char *container_name, int64_t quota, int64_t period) {
    char cgroup_path[PATH_MAX];
    char cpu_max_path[PATH_MAX];
    char value[128];
    
    cgroup_get_path(container_name, cgroup_path, sizeof(cgroup_path));
    snprintf(cpu_max_path, sizeof(cpu_max_path), "%s/cpu.max", cgroup_path);
    
    if (quota < 0) {
        snprintf(value, sizeof(value), "max %ld", period);
    } else {
        snprintf(value, sizeof(value), "%ld %ld", quota, period);
    }
    
    if (write_file(cpu_max_path, value) < 0) {
        LOG_ERROR("Failed to set CPU quota: %s", strerror(errno));
        return -1;
    }
    
    LOG_DEBUG("Set CPU quota %ld/%ld for %s", quota, period, container_name);
    return 0;
}

int cpu_set_cpuset(const char *container_name, const char *cpuset) {
    char cgroup_path[PATH_MAX];
    char cpuset_path[PATH_MAX];
    
    cgroup_get_path(container_name, cgroup_path, sizeof(cgroup_path));
    snprintf(cpuset_path, sizeof(cpuset_path), "%s/cpuset.cpus", cgroup_path);
    
    if (write_file(cpuset_path, cpuset) < 0) {
        LOG_ERROR("Failed to set CPU set: %s", strerror(errno));
        return -1;
    }
    
    LOG_DEBUG("Set CPU set to %s for %s", cpuset, container_name);
    return 0;
}

int64_t cpu_get_usage(const char *container_name) {
    char cgroup_path[PATH_MAX];
    char cpu_stat_path[PATH_MAX];
    char buffer[1024];
    
    cgroup_get_path(container_name, cgroup_path, sizeof(cgroup_path));
    snprintf(cpu_stat_path, sizeof(cpu_stat_path), "%s/cpu.stat", cgroup_path);
    
    if (read_file(cpu_stat_path, buffer, sizeof(buffer)) < 0) {
        return -1;
    }
    
    /* Parse usage_usec from cpu.stat */
    char *line = strstr(buffer, "usage_usec");
    if (line) {
        int64_t usage;
        if (sscanf(line, "usage_usec %ld", &usage) == 1) {
            return usage;
        }
    }
    
    return -1;
}

