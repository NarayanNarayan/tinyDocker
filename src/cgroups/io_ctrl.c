#include "tinydocker.h"

int io_set_limits(const char *container_name, const cgroup_limits_t *limits) {
    int ret = 0;
    
    if (limits->io_weight > 0) {
        if (io_set_weight(container_name, limits->io_weight) < 0) {
            ret = -1;
        }
    }
    
    /* Note: For bandwidth/IOPS limits, we'd need device major:minor numbers
     * This is a simplified implementation */
    
    return ret;
}

int io_set_weight(const char *container_name, int64_t weight) {
    char cgroup_path[PATH_MAX];
    char io_weight_path[PATH_MAX];
    char value[64];
    
    cgroup_get_path(container_name, cgroup_path, sizeof(cgroup_path));
    snprintf(io_weight_path, sizeof(io_weight_path), "%s/io.weight", cgroup_path);
    
    /* Weight range: 1-10000 */
    if (weight < 1) weight = 1;
    if (weight > 10000) weight = 10000;
    
    snprintf(value, sizeof(value), "%ld", weight);
    
    if (write_file(io_weight_path, value) < 0) {
        LOG_ERROR("Failed to set I/O weight: %s", strerror(errno));
        return -1;
    }
    
    LOG_DEBUG("Set I/O weight to %ld for %s", weight, container_name);
    return 0;
}

int io_set_bandwidth(const char *container_name, const char *device,
                     int64_t read_bps, int64_t write_bps) {
    char cgroup_path[PATH_MAX];
    char io_max_path[PATH_MAX];
    char value[256];
    
    cgroup_get_path(container_name, cgroup_path, sizeof(cgroup_path));
    snprintf(io_max_path, sizeof(io_max_path), "%s/io.max", cgroup_path);
    
    /* Format: "MAJ:MIN rbps=VALUE wbps=VALUE" */
    snprintf(value, sizeof(value), "%s rbps=%ld wbps=%ld", 
             device, read_bps, write_bps);
    
    if (write_file(io_max_path, value) < 0) {
        LOG_ERROR("Failed to set I/O bandwidth: %s", strerror(errno));
        return -1;
    }
    
    LOG_DEBUG("Set I/O bandwidth for %s: read=%ld write=%ld", 
              container_name, read_bps, write_bps);
    return 0;
}

int io_set_iops(const char *container_name, const char *device,
                int64_t read_iops, int64_t write_iops) {
    char cgroup_path[PATH_MAX];
    char io_max_path[PATH_MAX];
    char value[256];
    
    cgroup_get_path(container_name, cgroup_path, sizeof(cgroup_path));
    snprintf(io_max_path, sizeof(io_max_path), "%s/io.max", cgroup_path);
    
    /* Format: "MAJ:MIN riops=VALUE wiops=VALUE" */
    snprintf(value, sizeof(value), "%s riops=%ld wiops=%ld", 
             device, read_iops, write_iops);
    
    if (write_file(io_max_path, value) < 0) {
        LOG_ERROR("Failed to set I/O IOPS: %s", strerror(errno));
        return -1;
    }
    
    LOG_DEBUG("Set I/O IOPS for %s: read=%ld write=%ld", 
              container_name, read_iops, write_iops);
    return 0;
}

