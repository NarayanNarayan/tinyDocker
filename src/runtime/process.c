#include "tinydocker.h"

int process_get_info(pid_t pid, process_info_t *info) {
    char path[PATH_MAX];
    char buffer[1024];
    
    memset(info, 0, sizeof(process_info_t));
    info->pid = pid;
    
    /* Read /proc/[pid]/stat */
    snprintf(path, sizeof(path), "/proc/%d/stat", pid);
    FILE *f = fopen(path, "r");
    if (!f) {
        return -1;
    }
    
    if (fgets(buffer, sizeof(buffer), f)) {
        sscanf(buffer, "%*d %255s %31s", info->name, info->state);
    }
    fclose(f);
    
    /* Read /proc/[pid]/status for memory info */
    snprintf(path, sizeof(path), "/proc/%d/status", pid);
    f = fopen(path, "r");
    if (f) {
        while (fgets(buffer, sizeof(buffer), f)) {
            if (strncmp(buffer, "VmRSS:", 6) == 0) {
                sscanf(buffer + 6, "%ld", &info->rss);
                break;
            }
        }
        fclose(f);
    }
    
    return 0;
}

bool process_exists(pid_t pid) {
    return (kill(pid, 0) == 0);
}

int process_signal(pid_t pid, int signal) {
    if (kill(pid, signal) < 0) {
        LOG_ERROR("Failed to send signal %d to PID %d: %s", 
                  signal, pid, strerror(errno));
        return -1;
    }
    return 0;
}

int process_get_cgroup_pids(const char *cgroup_name, pid_t **pids, int *count) {
    char cgroup_procs_path[PATH_MAX];
    char cgroup_path[PATH_MAX];
    
    cgroup_get_path(cgroup_name, cgroup_path, sizeof(cgroup_path));
    snprintf(cgroup_procs_path, sizeof(cgroup_procs_path), 
             "%s/cgroup.procs", cgroup_path);
    
    FILE *f = fopen(cgroup_procs_path, "r");
    if (!f) {
        *count = 0;
        return -1;
    }
    
    /* Count PIDs */
    int n = 0;
    char line[32];
    while (fgets(line, sizeof(line), f)) {
        n++;
    }
    
    if (n == 0) {
        fclose(f);
        *count = 0;
        return 0;
    }
    
    /* Allocate array */
    *pids = calloc(n, sizeof(pid_t));
    if (!*pids) {
        fclose(f);
        *count = 0;
        return -1;
    }
    
    /* Read PIDs */
    rewind(f);
    int i = 0;
    while (fgets(line, sizeof(line), f) && i < n) {
        (*pids)[i++] = atoi(line);
    }
    
    fclose(f);
    *count = i;
    return 0;
}

