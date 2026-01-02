#ifndef TINYDOCKER_H
#define TINYDOCKER_H

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sched.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/mount.h>
#include <sys/wait.h>
#include <sys/syscall.h>
#include <sys/capability.h>
#include <sys/prctl.h>
#include <linux/limits.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <time.h>

/* Version */
#define TINYDOCKER_VERSION "0.1.0"

/* Constants */
#define MAX_CONTAINER_NAME 256
#define MAX_IMAGE_NAME 256
#define MAX_PATH_LEN 4096
#define MAX_CMD_LEN 1024
#define MAX_ENV_VARS 128
#define MAX_MOUNTS 64
#define MAX_PORTS 64
#define STACK_SIZE (1024 * 1024)  /* 1MB stack for clone() */

/* Paths */
#define TINYDOCKER_ROOT "/var/lib/tinydocker"
#define CONTAINERS_DIR TINYDOCKER_ROOT "/containers"
#define IMAGES_DIR TINYDOCKER_ROOT "/images"
#define VOLUMES_DIR TINYDOCKER_ROOT "/volumes"
#define NETWORKS_DIR TINYDOCKER_ROOT "/networks"
#define CGROUP_ROOT "/sys/fs/cgroup/tinydocker"

/* Container states */
typedef enum {
    CONTAINER_CREATED,
    CONTAINER_RUNNING,
    CONTAINER_PAUSED,
    CONTAINER_STOPPED,
    CONTAINER_EXITED
} container_state_t;

/* Forward declarations */
typedef struct container_config container_config_t;
typedef struct container container_t;
typedef struct image image_t;
typedef struct network_config network_config_t;
typedef struct cgroup_limits cgroup_limits_t;

/* Include sub-headers */
#include "utils/logger.h"
#include "utils/error.h"
#include "utils/syscall_wrappers.h"
#include "namespaces/ns_manager.h"
#include "namespaces/pid_ns.h"
#include "namespaces/mount_ns.h"
#include "namespaces/net_ns.h"
#include "namespaces/uts_ns.h"
#include "namespaces/ipc_ns.h"
#include "namespaces/user_ns.h"
#include "cgroups/cgroup_manager.h"
#include "cgroups/cpu_ctrl.h"
#include "cgroups/memory_ctrl.h"
#include "cgroups/io_ctrl.h"
#include "cgroups/pids_ctrl.h"
#include "image/image_manager.h"
#include "image/layer.h"
#include "image/overlay.h"
#include "image/registry.h"
#include "network/bridge.h"
#include "network/veth.h"
#include "network/iptables.h"
#include "network/dns.h"
#include "storage/volume.h"
#include "storage/mount.h"
#include "runtime/container.h"
#include "runtime/process.h"
#include "runtime/config.h"
#include "cli/commands.h"
#include "cli/parser.h"

#endif /* TINYDOCKER_H */

