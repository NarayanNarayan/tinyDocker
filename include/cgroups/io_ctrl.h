#ifndef IO_CTRL_H
#define IO_CTRL_H

#include <stdint.h>

/* Set I/O limits for a cgroup */
int io_set_limits(const char *container_name, const cgroup_limits_t *limits);

/* Set I/O weight */
int io_set_weight(const char *container_name, int64_t weight);

/* Set I/O bandwidth limits */
int io_set_bandwidth(const char *container_name, const char *device,
                     int64_t read_bps, int64_t write_bps);

/* Set I/O IOPS limits */
int io_set_iops(const char *container_name, const char *device,
                int64_t read_iops, int64_t write_iops);

#endif /* IO_CTRL_H */

