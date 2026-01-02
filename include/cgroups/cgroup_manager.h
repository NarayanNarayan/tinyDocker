#ifndef CGROUP_MANAGER_H
#define CGROUP_MANAGER_H

#include <stdint.h>
#include <sys/types.h>

/* Cgroup limits structure */
struct cgroup_limits {
    /* CPU */
    int64_t cpu_shares;        /* CPU shares (relative weight) */
    int64_t cpu_quota;         /* CPU quota in microseconds */
    int64_t cpu_period;        /* CPU period in microseconds */
    char cpuset_cpus[256];     /* CPU set (e.g., "0-3") */
    
    /* Memory */
    int64_t memory_limit;      /* Memory limit in bytes */
    int64_t memory_soft_limit; /* Soft memory limit */
    int64_t memory_swap_limit; /* Memory + swap limit */
    bool oom_kill_disable;     /* Disable OOM killer */
    
    /* I/O */
    int64_t io_weight;         /* I/O weight (1-10000) */
    int64_t io_read_bps;       /* Read bytes per second limit */
    int64_t io_write_bps;      /* Write bytes per second limit */
    int64_t io_read_iops;      /* Read IOPS limit */
    int64_t io_write_iops;     /* Write IOPS limit */
    
    /* PIDs */
    int64_t pids_max;          /* Maximum number of PIDs */
};

/* Create cgroup for container */
int cgroup_create(const char *container_name, const cgroup_limits_t *limits);

/* Add process to cgroup */
int cgroup_add_process(const char *container_name, pid_t pid);

/* Update cgroup limits */
int cgroup_update(const char *container_name, const cgroup_limits_t *limits);

/* Remove cgroup */
int cgroup_remove(const char *container_name);

/* Get cgroup path */
void cgroup_get_path(const char *container_name, char *path, size_t size);

/* Initialize cgroup subsystem */
int cgroup_init(void);

/* Check if cgroup v2 is available */
bool cgroup_v2_available(void);

#endif /* CGROUP_MANAGER_H */

