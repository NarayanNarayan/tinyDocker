#ifndef PROCESS_H
#define PROCESS_H

#include <sys/types.h>

/* Process information */
typedef struct {
    pid_t pid;
    char name[256];
    char state[32];
    long rss;  /* Resident set size in KB */
    float cpu_percent;
} process_info_t;

/* Get process information */
int process_get_info(pid_t pid, process_info_t *info);

/* Check if process exists */
bool process_exists(pid_t pid);

/* Send signal to process */
int process_signal(pid_t pid, int signal);

/* Get all PIDs in a cgroup */
int process_get_cgroup_pids(const char *cgroup_name, pid_t **pids, int *count);

#endif /* PROCESS_H */

