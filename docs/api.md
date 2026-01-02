# TinyDocker Internal API Reference

## Table of Contents

1. [Utility Functions](#utility-functions)
2. [Namespace API](#namespace-api)
3. [Cgroup API](#cgroup-api)
4. [Image Management API](#image-management-api)
5. [Network API](#network-api)
6. [Storage API](#storage-api)
7. [Runtime API](#runtime-api)
8. [CLI API](#cli-api)

## Utility Functions

### Logger

```c
void logger_init(log_level_t level, FILE *output);
void logger_set_level(log_level_t level);
void logger_log(log_level_t level, const char *file, int line, const char *fmt, ...);

// Convenience macros
LOG_DEBUG(fmt, ...)
LOG_INFO(fmt, ...)
LOG_WARN(fmt, ...)
LOG_ERROR(fmt, ...)
LOG_FATAL(fmt, ...)
```

### Error Handling

```c
const char *error_string(error_code_t code);
void error_print(error_code_t code, const char *msg);
void error_print_errno(const char *msg);

// Helper macros
CHECK_NULL(ptr, msg)
CHECK_SYSCALL(call, msg)
CHECK_ERROR(call, msg)
```

### System Call Wrappers

```c
int pivot_root_wrapper(const char *new_root, const char *put_old);
int setns_wrapper(int fd, int nstype);
int setup_rootfs(const char *rootfs_path, const char *hostname);
int setup_uid_map(pid_t pid, int inside_id, int outside_id, int length);
int setup_gid_map(pid_t pid, int inside_id, int outside_id, int length);
int drop_capabilities(void);
int set_hostname(const char *hostname);
int setup_proc(void);
int mkdir_p(const char *path, mode_t mode);
int write_file(const char *path, const char *content);
ssize_t read_file(const char *path, char *buffer, size_t size);
```

## Namespace API

### Namespace Manager

```c
// Initialize namespace configuration
void ns_config_init(ns_config_t *config);

// Get clone flags from configuration
int ns_get_clone_flags(const ns_config_t *config);

// Setup all namespaces in child process
int ns_setup_all(const ns_config_t *config, const char *rootfs);

// Enter existing namespace
int ns_enter(pid_t pid, int nstype);
```

### PID Namespace

```c
int pid_ns_init(void);
bool pid_ns_is_init(void);
int pid_ns_reap_zombies(void);
```

### Mount Namespace

```c
int mount_setup(const char *rootfs);
int mount_make_private(const char *path);
int mount_essential_fs(void);
int mount_bind(const char *source, const char *target, bool readonly);
int mount_unmount(const char *path, int flags);
```

### Network Namespace

```c
int net_ns_setup(void);
int net_ns_setup_loopback(void);
int net_ns_set_if_up(const char *ifname);
int net_ns_set_if_down(const char *ifname);
```

### UTS Namespace

```c
int uts_setup(const char *hostname, const char *domainname);
int uts_get_hostname(char *buffer, size_t len);
int uts_get_domainname(char *buffer, size_t len);
```

### IPC Namespace

```c
int ipc_setup(void);
int ipc_check_isolation(void);
```

### User Namespace

```c
int user_ns_setup(pid_t pid, uid_t uid_inside, uid_t uid_outside, 
                  gid_t gid_inside, gid_t gid_outside);
int user_ns_map_uid(pid_t pid, uid_t inside_id, uid_t outside_id, size_t length);
int user_ns_map_gid(pid_t pid, gid_t inside_id, gid_t outside_id, size_t length);
bool user_ns_supported(void);
```

## Cgroup API

### Cgroup Manager

```c
// Initialize cgroup subsystem
int cgroup_init(void);

// Check if cgroup v2 is available
bool cgroup_v2_available(void);

// Create cgroup for container
int cgroup_create(const char *container_name, const cgroup_limits_t *limits);

// Add process to cgroup
int cgroup_add_process(const char *container_name, pid_t pid);

// Update cgroup limits
int cgroup_update(const char *container_name, const cgroup_limits_t *limits);

// Remove cgroup
int cgroup_remove(const char *container_name);

// Get cgroup path
void cgroup_get_path(const char *container_name, char *path, size_t size);
```

### CPU Controller

```c
int cpu_set_limits(const char *container_name, const cgroup_limits_t *limits);
int cpu_set_shares(const char *container_name, int64_t shares);
int cpu_set_quota(const char *container_name, int64_t quota, int64_t period);
int cpu_set_cpuset(const char *container_name, const char *cpuset);
int64_t cpu_get_usage(const char *container_name);
```

### Memory Controller

```c
int memory_set_limits(const char *container_name, const cgroup_limits_t *limits);
int memory_set_limit(const char *container_name, int64_t limit);
int memory_set_soft_limit(const char *container_name, int64_t limit);
int memory_set_swap_limit(const char *container_name, int64_t limit);
int memory_set_oom_control(const char *container_name, bool disable);
int64_t memory_get_usage(const char *container_name);
int64_t memory_get_limit(const char *container_name);
```

### I/O Controller

```c
int io_set_limits(const char *container_name, const cgroup_limits_t *limits);
int io_set_weight(const char *container_name, int64_t weight);
int io_set_bandwidth(const char *container_name, const char *device,
                     int64_t read_bps, int64_t write_bps);
int io_set_iops(const char *container_name, const char *device,
                int64_t read_iops, int64_t write_iops);
```

### PIDs Controller

```c
int pids_set_limit(const char *container_name, int64_t max_pids);
int64_t pids_get_current(const char *container_name);
int64_t pids_get_limit(const char *container_name);
```

## Image Management API

### Image Manager

```c
// Initialize image system
int image_init(void);

// Import image from tar archive
int image_import(const char *tar_path, const char *name);

// Create image from rootfs directory
int image_create_from_rootfs(const char *rootfs_path, const char *name);

// Get image by name
image_t *image_get(const char *name);

// List all images
image_t **image_list(int *count);

// Remove image
int image_remove(const char *name);

// Check if image exists
bool image_exists(const char *name);

// Free image structure
void image_free(image_t *img);
```

### Layer Management

```c
int layer_create(const char *layer_id, const char *source_path);
int layer_get_path(const char *layer_id, char *path, size_t size);
bool layer_exists(const char *layer_id);
int layer_remove(const char *layer_id);
```

### OverlayFS

```c
// Create overlay mount for container
int overlay_create(const char *container_name, const char *image_rootfs,
                   overlay_config_t *config);

// Mount overlay filesystem
int overlay_mount(const overlay_config_t *config);

// Unmount overlay filesystem
int overlay_unmount(const char *merged_path);

// Cleanup overlay directories
int overlay_cleanup(const overlay_config_t *config);
```

### Registry

```c
// Pull image from URL or local tar
int registry_pull(const char *image_ref, const char *local_name);

// Download file from URL
int registry_download(const char *url, const char *dest_path);

// Check if reference is a URL
bool registry_is_url(const char *ref);
```

## Network API

### Bridge

```c
// Create bridge network
int bridge_create(const char *name);

// Delete bridge network
int bridge_delete(const char *name);

// Check if bridge exists
bool bridge_exists(const char *name);

// Configure bridge IP address
int bridge_set_ip(const char *name, const char *ip_addr, const char *netmask);

// Bring bridge up/down
int bridge_up(const char *name);
int bridge_down(const char *name);

// Add/remove interface to/from bridge
int bridge_add_interface(const char *bridge_name, const char *if_name);
int bridge_remove_interface(const char *bridge_name, const char *if_name);

// Initialize default bridge
int bridge_init_default(void);
```

### Veth Pairs

```c
// Create veth pair
int veth_create(const char *host_veth, const char *container_veth);

// Delete veth pair
int veth_delete(const char *veth_name);

// Move veth to namespace
int veth_move_to_ns(const char *veth_name, pid_t pid);

// Configure veth in container
int veth_setup_container(const char *veth_name, const char *ip_addr, 
                         const char *gateway);

// Configure veth on host
int veth_setup_host(const char *veth_name, const char *bridge_name);

// Complete veth setup for container
int veth_setup(const veth_config_t *config, pid_t container_pid, 
               const char *bridge_name);
```

### iptables

```c
// Setup NAT for container network
int iptables_setup_nat(const char *bridge_name);

// Setup port forwarding
int iptables_setup_port_forward(const char *host_ip, int host_port,
                                const char *container_ip, int container_port,
                                const char *protocol);

// Remove port forwarding
int iptables_remove_port_forward(const char *host_ip, int host_port,
                                 const char *container_ip, int container_port,
                                 const char *protocol);

// Enable IP forwarding
int iptables_enable_forwarding(void);

// Initialize iptables rules
int iptables_init(void);
```

### DNS

```c
// Setup DNS in container
int dns_setup(const char *rootfs);

// Add DNS nameserver
int dns_add_nameserver(const char *rootfs, const char *nameserver);

// Set hostname in /etc/hosts
int dns_set_hostname(const char *rootfs, const char *hostname, const char *ip);
```

## Storage API

### Volume Management

```c
// Initialize volume system
int volume_init(void);

// Create named volume
int volume_create(const char *name);

// Get volume path
int volume_get_path(const char *name, char *path, size_t size);

// Remove volume
int volume_remove(const char *name);

// List all volumes
volume_t **volume_list(int *count);

// Check if volume exists
bool volume_exists(const char *name);

// Free volume structure
void volume_free(volume_t *vol);
```

### Mount Operations

```c
// Add mount specification
mount_spec_t *mount_spec_add(mount_spec_t *head, const char *source, 
                             const char *target, volume_type_t type, bool readonly);

// Free mount specification list
void mount_spec_free_all(mount_spec_t *head);

// Apply all mounts to container
int mount_apply_all(mount_spec_t *head, const char *rootfs);

// Parse mount specification string
mount_spec_t *mount_parse_spec(const char *spec);
```

## Runtime API

### Container Configuration

```c
// Initialize container configuration with defaults
void config_init(container_config_t *config);

// Free container configuration
void config_free(container_config_t *config);

// Add environment variable
int config_add_env(container_config_t *config, const char *key, const char *value);

// Add port mapping
int config_add_port(container_config_t *config, int host_port, int container_port);
```

### Container Management

```c
// Create and start container
int container_create(const container_config_t *config, container_t **out_container);

// Start an existing container
int container_start(container_t *container);

// Stop container
int container_stop(container_t *container, int timeout);

// Remove container
int container_remove(container_t *container, bool force);

// Get container by name
container_t *container_get(const char *name);

// List all containers
container_t **container_list(int *count);

// Wait for container to exit
int container_wait(container_t *container);

// Execute command in running container
int container_exec(container_t *container, const char *cmd, char **args);

// Get container logs
int container_logs(container_t *container, bool follow);

// Save/load container state
int container_save_state(container_t *container);
container_t *container_load_state(const char *name);

// Free container structure
void container_free(container_t *container);
```

### Process Management

```c
// Get process information
int process_get_info(pid_t pid, process_info_t *info);

// Check if process exists
bool process_exists(pid_t pid);

// Send signal to process
int process_signal(pid_t pid, int signal);

// Get all PIDs in a cgroup
int process_get_cgroup_pids(const char *cgroup_name, pid_t **pids, int *count);
```

## CLI API

### Command Parser

```c
// Parse command line arguments
parsed_command_t *parser_parse(int argc, char **argv);

// Free parsed command
void parser_free(parsed_command_t *cmd);

// Get command name
const char *parser_get_command_name(command_type_t type);
```

### Command Handlers

```c
int cmd_run(int argc, char **argv);
int cmd_ps(int argc, char **argv);
int cmd_stop(int argc, char **argv);
int cmd_rm(int argc, char **argv);
int cmd_images(int argc, char **argv);
int cmd_pull(int argc, char **argv);
int cmd_exec(int argc, char **argv);
int cmd_logs(int argc, char **argv);
int cmd_version(int argc, char **argv);
int cmd_help(int argc, char **argv);

// Execute parsed command
int commands_execute(parsed_command_t *cmd);
```

## Data Structures

### Namespace Configuration

```c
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
```

### Cgroup Limits

```c
typedef struct {
    int64_t cpu_shares;
    int64_t cpu_quota;
    int64_t cpu_period;
    char cpuset_cpus[256];
    
    int64_t memory_limit;
    int64_t memory_soft_limit;
    int64_t memory_swap_limit;
    bool oom_kill_disable;
    
    int64_t io_weight;
    int64_t io_read_bps;
    int64_t io_write_bps;
    int64_t io_read_iops;
    int64_t io_write_iops;
    
    int64_t pids_max;
} cgroup_limits_t;
```

### Container Configuration

```c
typedef struct {
    char name[256];
    char image[256];
    char hostname[256];
    char *command;
    char **args;
    int arg_count;
    char **env;
    int env_count;
    
    ns_config_t ns_config;
    cgroup_limits_t cgroup_limits;
    network_config_t network;
    mount_spec_t *mounts;
    
    bool interactive;
    bool tty;
    bool detached;
    bool privileged;
    bool readonly_rootfs;
    
    char workdir[4096];
    uid_t uid;
    gid_t gid;
} container_config_t;
```

### Container State

```c
typedef struct {
    char name[256];
    char id[65];
    char image[256];
    pid_t pid;
    container_state_t state;
    time_t created;
    time_t started;
    int exit_code;
    
    char rootfs[4096];
    char log_path[4096];
    
    container_config_t *config;
    overlay_config_t overlay;
} container_t;
```

## Error Codes

```c
typedef enum {
    ERR_OK = 0,
    ERR_GENERIC = 1,
    ERR_NO_MEMORY = 2,
    ERR_INVALID_ARG = 3,
    ERR_NOT_FOUND = 4,
    ERR_ALREADY_EXISTS = 5,
    ERR_PERMISSION = 6,
    ERR_NAMESPACE = 7,
    ERR_CGROUP = 8,
    ERR_MOUNT = 9,
    ERR_NETWORK = 10,
    ERR_IMAGE = 11,
    ERR_CONTAINER = 12,
    ERR_SYSCALL = 13
} error_code_t;
```

## Usage Example

```c
#include "tinydocker.h"

int main(void) {
    // Initialize
    logger_init(LOG_INFO, stderr);
    cgroup_init();
    image_init();
    bridge_init_default();
    
    // Create container configuration
    container_config_t config;
    config_init(&config);
    strcpy(config.name, "test");
    strcpy(config.image, "alpine");
    strcpy(config.hostname, "test-container");
    config.command = "/bin/sh";
    config.cgroup_limits.memory_limit = 512 * 1024 * 1024;  // 512MB
    
    // Create and start container
    container_t *container = NULL;
    if (container_create(&config, &container) == ERR_OK) {
        if (container_start(container) == ERR_OK) {
            printf("Container started: %s (PID: %d)\n", 
                   container->name, container->pid);
            
            // Wait for container
            container_wait(container);
            
            // Cleanup
            container_remove(container, false);
        }
        container_free(container);
    }
    
    return 0;
}
```

