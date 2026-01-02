#ifndef CPU_CTRL_H
#define CPU_CTRL_H

#include <stdint.h>

/* Set CPU limits for a cgroup */
int cpu_set_limits(const char *container_name, const cgroup_limits_t *limits);

/* Set CPU shares (weight) */
int cpu_set_shares(const char *container_name, int64_t shares);

/* Set CPU quota and period */
int cpu_set_quota(const char *container_name, int64_t quota, int64_t period);

/* Set CPU set (which CPUs can be used) */
int cpu_set_cpuset(const char *container_name, const char *cpuset);

/* Get current CPU usage */
int64_t cpu_get_usage(const char *container_name);

#endif /* CPU_CTRL_H */

