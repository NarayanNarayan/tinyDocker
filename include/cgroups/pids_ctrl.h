#ifndef PIDS_CTRL_H
#define PIDS_CTRL_H

#include <stdint.h>

/* Set maximum number of PIDs */
int pids_set_limit(const char *container_name, int64_t max_pids);

/* Get current number of PIDs */
int64_t pids_get_current(const char *container_name);

/* Get PIDs limit */
int64_t pids_get_limit(const char *container_name);

#endif /* PIDS_CTRL_H */

