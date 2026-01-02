# TinyDocker Architecture

## Overview

TinyDocker is a lightweight container runtime that demonstrates the core concepts behind containerization using Linux kernel features. It provides process isolation, resource management, and image layering similar to Docker but with a simplified, educational implementation.

## Core Components

### 1. Namespace Manager

**Purpose**: Isolate container processes from the host system

**Namespaces Implemented**:
- **PID**: Isolates process IDs. Container sees its own PID tree starting from PID 1
- **Mount**: Private filesystem view. Container has its own mount table
- **Network**: Isolated network stack with its own interfaces, routing tables, and firewall rules
- **UTS**: Independent hostname and domain name
- **IPC**: Isolated System V IPC and POSIX message queues
- **User**: UID/GID mapping for rootless operation (optional)

**Key Functions**:
- `ns_config_init()`: Initialize namespace configuration
- `ns_get_clone_flags()`: Get flags for `clone()` system call
- `ns_setup_all()`: Setup all enabled namespaces in child process
- `ns_enter()`: Enter existing namespace (for `exec` command)

### 2. Cgroup Controller

**Purpose**: Manage and limit resource usage

**Controllers Implemented**:
- **CPU**: Relative shares, absolute quotas, CPU pinning
- **Memory**: Hard limits, soft limits (high water mark), swap limits, OOM control
- **I/O**: Bandwidth limits (BPS), IOPS limits, weight-based prioritization
- **PIDs**: Maximum number of processes/threads

**Key Functions**:
- `cgroup_create()`: Create cgroup hierarchy for container
- `cgroup_add_process()`: Add process to cgroup
- `cgroup_update()`: Update resource limits
- `cgroup_remove()`: Cleanup cgroup

**Cgroup v2 Hierarchy**:
```
/sys/fs/cgroup/
└── tinydocker/
    ├── container1/
    │   ├── cgroup.procs
    │   ├── cpu.max
    │   ├── cpu.weight
    │   ├── memory.max
    │   ├── memory.high
    │   ├── io.max
    │   └── pids.max
    └── container2/
        └── ...
```

### 3. Image Manager

**Purpose**: Manage container images and filesystem layers

**Components**:
- **Layer Storage**: Content-addressable storage for image layers
- **OverlayFS Integration**: Union filesystem for efficient storage
- **Image Metadata**: JSON-based manifest for image information
- **Registry Client**: Simple HTTP download and local import

**OverlayFS Structure**:
```
Container Filesystem View
        ↓
    [Merged]  ← User sees this
        ↓
   OverlayFS Mount
        ↓
    ┌─────────┬─────────┬─────────┐
    │ Upper   │ Work    │ Lower   │
    │ (R/W)   │ (tmp)   │ (R/O)   │
    └─────────┴─────────┴─────────┘
         ↓                   ↓
    Container Layer    Image Layers
```

**Key Functions**:
- `image_create_from_rootfs()`: Import rootfs directory as image
- `image_import()`: Import from tar archive
- `overlay_create()`: Setup overlay directories
- `overlay_mount()`: Mount overlay filesystem

### 4. Network Manager

**Purpose**: Provide network connectivity to containers

**Components**:
- **Bridge Network**: Virtual bridge (`tinydocker0`) acting as switch
- **Veth Pairs**: Virtual ethernet pairs connecting container to bridge
- **NAT Configuration**: iptables rules for external connectivity
- **Port Forwarding**: DNAT rules for host-to-container port mapping
- **DNS Configuration**: Automatic `/etc/resolv.conf` setup

**Network Topology**:
```
┌─────────────────────────────────────────────┐
│ Host Network (eth0)                         │
│   ↓                                         │
│ ┌─────────┐ iptables NAT (MASQUERADE)      │
│ │Internet │                                 │
│ └─────────┘                                 │
│   ↑                                         │
│ ┌──────────────┐                            │
│ │ tinydocker0  │ (Bridge: 172.17.0.1/16)   │
│ │   (Bridge)   │                            │
│ └──────┬───────┘                            │
│        │                                     │
│   ┌────┴────┬────────┬─────────┐           │
│   │         │        │         │           │
│ veth1    veth2    veth3     veth4          │
│   │         │        │         │           │
└───┼─────────┼────────┼─────────┼───────────┘
    │         │        │         │
┌───┴───┐ ┌───┴──┐ ┌───┴──┐ ┌───┴──┐
│Container│Container│Container│Container│
│  eth0  │  eth0 │  eth0 │  eth0 │
│172.17.0│172.17.│172.17.│172.17.│
│  .2    │  .3  │  .4  │  .5  │
└────────┘ └──────┘ └──────┘ └──────┘
```

**Key Functions**:
- `bridge_create()`: Create virtual bridge
- `veth_create()`: Create veth pair
- `veth_move_to_ns()`: Move veth end to container namespace
- `iptables_setup_nat()`: Configure NAT for outgoing traffic
- `iptables_setup_port_forward()`: Setup port forwarding

### 5. Volume Manager

**Purpose**: Persistent and shared storage for containers

**Volume Types**:
- **Named Volumes**: Managed by TinyDocker in `/var/lib/tinydocker/volumes/`
- **Bind Mounts**: Direct mount of host directories
- **tmpfs**: In-memory temporary filesystems

**Storage Structure**:
```
/var/lib/tinydocker/
├── volumes/
│   ├── data_volume/
│   │   ├── .metadata
│   │   └── [volume contents]
│   └── logs_volume/
│       └── ...
├── images/
│   └── ...
└── containers/
    └── ...
```

**Key Functions**:
- `volume_create()`: Create named volume
- `mount_parse_spec()`: Parse mount specification string
- `mount_apply_all()`: Apply all mounts to container

### 6. Container Runtime

**Purpose**: Orchestrate all components for container lifecycle

**Container Lifecycle**:
```
Created → Starting → Running → Stopping → Stopped → Removed
   ↓         ↓          ↓         ↓          ↓         ↓
 Setup    Clone()    Execute   SIGTERM   Cleanup   Delete
 Overlay  Namespaces Process   SIGKILL   Cgroup   Filesys
 Cgroup   Network              Wait      Network  
```

**Key Functions**:
- `container_create()`: Setup container environment
- `container_start()`: Clone and execute container process
- `container_stop()`: Gracefully stop container
- `container_remove()`: Cleanup container resources
- `container_exec()`: Execute command in running container

## System Call Flow

### Container Startup Sequence

```c
// 1. Parent: Setup environment
container_create(config);
  └─> overlay_create() + overlay_mount()
  └─> cgroup_create()

// 2. Parent: Clone with namespace flags
clone(container_child, stack, flags, args);
  flags = CLONE_NEWPID | CLONE_NEWNS | CLONE_NEWNET |
          CLONE_NEWUTS | CLONE_NEWIPC | CLONE_NEWUSER

// 3. Child: Setup namespaces
container_child():
  └─> mount(NULL, "/", NULL, MS_REC | MS_PRIVATE, NULL)
  └─> chdir(rootfs)
  └─> pivot_root(".", ".pivot_root")
  └─> chdir("/")
  └─> umount2("/.pivot_root", MNT_DETACH)
  └─> mount("proc", "/proc", "proc", ...)
  └─> mount("sysfs", "/sys", "sysfs", ...)
  └─> sethostname(hostname, len)
  └─> drop_capabilities()
  └─> execvp(command, args)

// 4. Parent: Post-clone setup
cgroup_add_process(container_name, child_pid);
veth_create() + veth_move_to_ns(child_pid);
bridge_add_interface();
iptables_setup_nat();
```

## Data Structures

### Container Configuration
```c
typedef struct container_config {
    char name[256];
    char image[256];
    char hostname[256];
    char *command;
    char **args;
    char **env;
    
    ns_config_t ns_config;
    cgroup_limits_t cgroup_limits;
    network_config_t network;
    mount_spec_t *mounts;
    
    bool interactive;
    bool tty;
    bool detached;
} container_config_t;
```

### Container State
```c
typedef struct container {
    char name[256];
    char id[65];
    pid_t pid;
    container_state_t state;
    time_t created;
    time_t started;
    
    char rootfs[4096];
    overlay_config_t overlay;
    container_config_t *config;
} container_t;
```

## File System Layout

```
/var/lib/tinydocker/
├── containers/
│   └── mycontainer/
│       ├── merged/           # Container root (OverlayFS mount point)
│       ├── upper/            # Container writable layer
│       ├── work/             # OverlayFS working directory
│       ├── state.json        # Container state
│       └── container.log     # Container logs
├── images/
│   └── alpine/
│       ├── rootfs/           # Image root filesystem
│       └── manifest.json     # Image metadata
├── volumes/
│   └── data/
│       ├── .metadata         # Volume metadata
│       └── [volume data]     # Actual volume contents
└── networks/
    └── tinydocker0/          # Network metadata
```

## Security Model

### Isolation Boundaries

1. **Process Isolation**: PID namespace prevents containers from seeing host processes
2. **Filesystem Isolation**: Mount namespace + pivot_root prevents access to host files
3. **Network Isolation**: Network namespace isolates network stack
4. **IPC Isolation**: IPC namespace prevents shared memory access
5. **Resource Isolation**: Cgroups prevent resource exhaustion

### Capability Management

Containers drop most capabilities:
```c
// Dropped capabilities (not exhaustive):
CAP_SYS_ADMIN
CAP_SYS_MODULE
CAP_SYS_RAWIO
CAP_SYS_PTRACE
CAP_NET_ADMIN
CAP_NET_RAW
...
```

### Limitations

- No seccomp filters (syscall filtering)
- No AppArmor/SELinux integration
- Simplified capability management
- Root inside container has host root UID (unless user namespaces enabled)

## Performance Considerations

### OverlayFS Performance
- **Read Performance**: Near-native (reads from lower layer)
- **Write Performance**: First write incurs copy-up cost
- **Space Efficiency**: Shared lower layers across containers

### Cgroup Overhead
- Minimal CPU overhead (~1-2%)
- Memory accounting overhead negligible
- I/O throttling can impact performance if limits are aggressive

### Network Performance
- Veth pairs: ~2-5% overhead vs host network
- NAT: Additional latency for outgoing connections
- Bridge: Minimal overhead for inter-container communication

## Future Enhancements

1. **Seccomp Filtering**: Restrict system calls
2. **AppArmor/SELinux**: Mandatory access control
3. **OCI Compatibility**: Support OCI image format
4. **Multi-layer Images**: Proper layer management
5. **Container Snapshots**: Checkpoint/restore
6. **Network Plugins**: Custom network drivers
7. **Storage Drivers**: Additional filesystem backends
8. **Container Logs**: Structured logging with rotation
9. **Health Checks**: Container health monitoring
10. **Resource Monitoring**: Real-time resource usage stats

