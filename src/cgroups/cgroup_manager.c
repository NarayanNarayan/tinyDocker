#include "tinydocker.h"
#include <sys/statfs.h>

#define CGROUP2_SUPER_MAGIC 0x63677270

bool cgroup_v2_available(void) {
    struct statfs fs;
    
    if (statfs("/sys/fs/cgroup", &fs) < 0) {
        return false;
    }
    
    return (fs.f_type == CGROUP2_SUPER_MAGIC);
}

int cgroup_init(void) {
    /* Check if cgroup v2 is available */
    if (!cgroup_v2_available()) {
        LOG_WARN("Cgroup v2 not available, resource limits may not work");
        return 0;  /* Non-fatal */
    }
    
    /* Create tinydocker cgroup root */
    if (mkdir_p(CGROUP_ROOT, 0755) < 0 && errno != EEXIST) {
        LOG_ERROR("Failed to create cgroup root: %s", strerror(errno));
        return -1;
    }
    
    /* Enable controllers */
    char controllers_path[PATH_MAX];
    snprintf(controllers_path, sizeof(controllers_path), 
             "/sys/fs/cgroup/cgroup.subtree_control");
    
    /* Try to enable all controllers */
    const char *controllers = "+cpu +memory +io +pids";
    if (write_file(controllers_path, controllers) < 0) {
        LOG_WARN("Failed to enable some cgroup controllers (may need root)");
    }
    
    LOG_INFO("Cgroup v2 initialized");
    return 0;
}

void cgroup_get_path(const char *container_name, char *path, size_t size) {
    snprintf(path, size, "%s/%s", CGROUP_ROOT, container_name);
}

int cgroup_create(const char *container_name, const cgroup_limits_t *limits) {
    char cgroup_path[PATH_MAX];
    
    cgroup_get_path(container_name, cgroup_path, sizeof(cgroup_path));
    
    /* Create cgroup directory */
    if (mkdir(cgroup_path, 0755) < 0 && errno != EEXIST) {
        LOG_ERROR("Failed to create cgroup %s: %s", cgroup_path, strerror(errno));
        return -1;
    }
    
    LOG_INFO("Created cgroup: %s", cgroup_path);
    
    /* Apply resource limits */
    if (limits) {
        if (cgroup_update(container_name, limits) < 0) {
            LOG_WARN("Failed to apply some cgroup limits");
        }
    }
    
    return 0;
}

int cgroup_add_process(const char *container_name, pid_t pid) {
    char cgroup_path[PATH_MAX];
    char procs_path[PATH_MAX];
    char pid_str[32];
    
    cgroup_get_path(container_name, cgroup_path, sizeof(cgroup_path));
    snprintf(procs_path, sizeof(procs_path), "%s/cgroup.procs", cgroup_path);
    snprintf(pid_str, sizeof(pid_str), "%d", pid);
    
    if (write_file(procs_path, pid_str) < 0) {
        LOG_ERROR("Failed to add PID %d to cgroup: %s", pid, strerror(errno));
        return -1;
    }
    
    LOG_DEBUG("Added PID %d to cgroup %s", pid, container_name);
    return 0;
}

int cgroup_update(const char *container_name, const cgroup_limits_t *limits) {
    if (!limits) {
        return 0;
    }
    
    /* Apply CPU limits */
    if (cpu_set_limits(container_name, limits) < 0) {
        LOG_WARN("Failed to set CPU limits");
    }
    
    /* Apply memory limits */
    if (memory_set_limits(container_name, limits) < 0) {
        LOG_WARN("Failed to set memory limits");
    }
    
    /* Apply I/O limits */
    if (io_set_limits(container_name, limits) < 0) {
        LOG_WARN("Failed to set I/O limits");
    }
    
    /* Apply PIDs limit */
    if (pids_set_limit(container_name, limits->pids_max) < 0) {
        LOG_WARN("Failed to set PIDs limit");
    }
    
    return 0;
}

int cgroup_remove(const char *container_name) {
    char cgroup_path[PATH_MAX];
    
    cgroup_get_path(container_name, cgroup_path, sizeof(cgroup_path));
    
    /* Remove cgroup directory */
    if (rmdir(cgroup_path) < 0 && errno != ENOENT) {
        LOG_ERROR("Failed to remove cgroup %s: %s", cgroup_path, strerror(errno));
        return -1;
    }
    
    LOG_DEBUG("Removed cgroup: %s", cgroup_path);
    return 0;
}

