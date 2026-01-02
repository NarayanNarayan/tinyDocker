#ifndef MEMORY_CTRL_H
#define MEMORY_CTRL_H

#include <stdint.h>

/* Set memory limits for a cgroup */
int memory_set_limits(const char *container_name, const cgroup_limits_t *limits);

/* Set memory limit */
int memory_set_limit(const char *container_name, int64_t limit);

/* Set memory soft limit */
int memory_set_soft_limit(const char *container_name, int64_t limit);

/* Set swap limit */
int memory_set_swap_limit(const char *container_name, int64_t limit);

/* Disable OOM killer */
int memory_set_oom_control(const char *container_name, bool disable);

/* Get current memory usage */
int64_t memory_get_usage(const char *container_name);

/* Get memory limit */
int64_t memory_get_limit(const char *container_name);

#endif /* MEMORY_CTRL_H */

