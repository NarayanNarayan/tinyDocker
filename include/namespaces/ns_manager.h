#ifndef NS_MANAGER_H
#define NS_MANAGER_H

#include <sched.h>

/* Namespace flags */
#define NS_ALL_FLAGS (CLONE_NEWPID | CLONE_NEWNS | CLONE_NEWNET | \
                      CLONE_NEWUTS | CLONE_NEWIPC | CLONE_NEWUSER)

/* Namespace configuration */
typedef struct {
    bool use_pid_ns;
    bool use_mount_ns;
    bool use_net_ns;
    bool use_uts_ns;
    bool use_ipc_ns;
    bool use_user_ns;
    char hostname[256];
    char domainname[256];
    uid_t uid_map_inside;
    uid_t uid_map_outside;
    gid_t gid_map_inside;
    gid_t gid_map_outside;
} ns_config_t;

/* Initialize namespace configuration with defaults */
void ns_config_init(ns_config_t *config);

/* Get clone flags from namespace configuration */
int ns_get_clone_flags(const ns_config_t *config);

/* Setup all namespaces in child process */
int ns_setup_all(const ns_config_t *config, const char *rootfs);

/* Enter existing namespace */
int ns_enter(pid_t pid, int nstype);

#endif /* NS_MANAGER_H */

