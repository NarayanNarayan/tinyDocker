#include "tinydocker.h"

void ns_config_init(ns_config_t *config) {
    memset(config, 0, sizeof(ns_config_t));
    config->use_pid_ns = true;
    config->use_mount_ns = true;
    config->use_net_ns = true;
    config->use_uts_ns = true;
    config->use_ipc_ns = true;
    config->use_user_ns = false;  /* Disabled by default - requires special setup */
    
    snprintf(config->hostname, sizeof(config->hostname), "container");
    snprintf(config->domainname, sizeof(config->domainname), "local");
    
    /* Default UID/GID mappings */
    config->uid_map_inside = 0;
    config->uid_map_outside = getuid();
    config->gid_map_inside = 0;
    config->gid_map_outside = getgid();
}

int ns_get_clone_flags(const ns_config_t *config) {
    int flags = SIGCHLD;
    
    if (config->use_pid_ns) flags |= CLONE_NEWPID;
    if (config->use_mount_ns) flags |= CLONE_NEWNS;
    if (config->use_net_ns) flags |= CLONE_NEWNET;
    if (config->use_uts_ns) flags |= CLONE_NEWUTS;
    if (config->use_ipc_ns) flags |= CLONE_NEWIPC;
    if (config->use_user_ns) flags |= CLONE_NEWUSER;
    
    return flags;
}

int ns_setup_all(const ns_config_t *config, const char *rootfs) {
    /* Setup UTS namespace (hostname) */
    if (config->use_uts_ns) {
        if (uts_setup(config->hostname, config->domainname) < 0) {
            LOG_ERROR("Failed to setup UTS namespace");
            return -1;
        }
    }
    
    /* Setup mount namespace and pivot root */
    if (config->use_mount_ns && rootfs) {
        if (mount_setup(rootfs) < 0) {
            LOG_ERROR("Failed to setup mount namespace");
            return -1;
        }
    }
    
    /* Setup IPC namespace */
    if (config->use_ipc_ns) {
        if (ipc_setup() < 0) {
            LOG_ERROR("Failed to setup IPC namespace");
            return -1;
        }
    }
    
    /* PID namespace is automatically set up by clone() with CLONE_NEWPID */
    if (config->use_pid_ns) {
        LOG_DEBUG("PID namespace active (PID: %d)", getpid());
    }
    
    /* Network namespace will be configured later by network manager */
    if (config->use_net_ns) {
        LOG_DEBUG("Network namespace active");
    }
    
    return 0;
}

int ns_enter(pid_t pid, int nstype) {
    char ns_path[256];
    const char *ns_name;
    
    switch (nstype) {
        case CLONE_NEWPID: ns_name = "pid"; break;
        case CLONE_NEWNS:  ns_name = "mnt"; break;
        case CLONE_NEWNET: ns_name = "net"; break;
        case CLONE_NEWUTS: ns_name = "uts"; break;
        case CLONE_NEWIPC: ns_name = "ipc"; break;
        case CLONE_NEWUSER: ns_name = "user"; break;
        default:
            LOG_ERROR("Unknown namespace type: %d", nstype);
            return -1;
    }
    
    snprintf(ns_path, sizeof(ns_path), "/proc/%d/ns/%s", pid, ns_name);
    
    int fd = open(ns_path, O_RDONLY);
    if (fd < 0) {
        LOG_ERROR("Failed to open namespace %s: %s", ns_path, strerror(errno));
        return -1;
    }
    
    if (setns_wrapper(fd, nstype) < 0) {
        LOG_ERROR("Failed to enter namespace %s: %s", ns_name, strerror(errno));
        close(fd);
        return -1;
    }
    
    close(fd);
    LOG_DEBUG("Entered %s namespace of PID %d", ns_name, pid);
    return 0;
}

