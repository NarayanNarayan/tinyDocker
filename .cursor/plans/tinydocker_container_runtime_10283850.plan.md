---
name: TinyDocker Container Runtime
overview: Build a comprehensive Docker-like container runtime in C using Linux namespaces (PID, Mount, Network, UTS, IPC, User) and cgroups v2 for resource isolation, with image management, networking, volumes, and a full CLI interface.
todos:
  - id: project-structure
    content: Create project directory structure and build system (Makefile)
    status: completed
  - id: utils-logger
    content: "Implement utility modules: logger, error handling, syscall wrappers"
    status: completed
  - id: namespaces-core
    content: Implement all 6 namespace modules (PID, Mount, Net, UTS, IPC, User)
    status: completed
    dependencies:
      - utils-logger
  - id: cgroups-controllers
    content: Implement cgroup v2 controllers (CPU, Memory, I/O, PIDs)
    status: completed
    dependencies:
      - utils-logger
  - id: image-management
    content: Build image management with OverlayFS and layer storage
    status: completed
    dependencies:
      - utils-logger
  - id: networking
    content: Implement bridge networking, veth pairs, and iptables NAT
    status: completed
    dependencies:
      - namespaces-core
  - id: volume-storage
    content: Create volume management and bind mount system
    status: completed
    dependencies:
      - namespaces-core
  - id: runtime-engine
    content: Build container runtime engine integrating all components
    status: completed
    dependencies:
      - namespaces-core
      - cgroups-controllers
      - image-management
      - networking
      - volume-storage
  - id: cli-interface
    content: Implement CLI commands (run, ps, stop, rm, exec, logs, images)
    status: completed
    dependencies:
      - runtime-engine
  - id: tests-docs
    content: Add comprehensive tests and documentation
    status: completed
    dependencies:
      - cli-interface
---

# TinyDocker: Container Runtime Implementation Plan

## Architecture Overview

```mermaid
graph TB
    CLI[CLI Interface tinydocker] --> Runtime[Container Runtime Engine]
    Runtime --> Namespaces[Namespace Manager]
    Runtime --> Cgroups[Cgroup Controller]
    Runtime --> ImageMgr[Image Manager]
    Runtime --> NetMgr[Network Manager]
    Runtime --> VolMgr[Volume Manager]
    
    Namespaces --> PID[PID Namespace]
    Namespaces --> Mount[Mount Namespace]
    Namespaces --> Network[Network Namespace]
    Namespaces --> UTS[UTS Hostname]
    Namespaces --> IPC[IPC Namespace]
    Namespaces --> User[User Namespace]
    
    Cgroups --> CPU[CPU Controller]
    Cgroups --> Memory[Memory Controller]
    Cgroups --> IO[IO Controller]
    Cgroups --> PIDs[PIDs Controller]
    
    ImageMgr --> Layers[Layer Storage]
    ImageMgr --> OverlayFS[OverlayFS Mount]
    
    NetMgr --> Bridge[Bridge Network]
    NetMgr --> Veth[Veth Pairs]
```



## Project Structure

```javascript
tinyDocker/
├── src/
│   ├── main.c                    # CLI entry point
│   ├── runtime/
│   │   ├── container.c/h         # Core container runtime
│   │   ├── process.c/h           # Process management
│   │   └── config.c/h            # Container configuration
│   ├── namespaces/
│   │   ├── ns_manager.c/h        # Namespace orchestration
│   │   ├── pid_ns.c/h            # PID namespace
│   │   ├── mount_ns.c/h          # Mount namespace
│   │   ├── net_ns.c/h            # Network namespace
│   │   ├── uts_ns.c/h            # UTS namespace
│   │   ├── ipc_ns.c/h            # IPC namespace
│   │   └── user_ns.c/h           # User namespace
│   ├── cgroups/
│   │   ├── cgroup_manager.c/h    # Cgroup orchestration
│   │   ├── cpu_ctrl.c/h          # CPU controller
│   │   ├── memory_ctrl.c/h       # Memory controller
│   │   ├── io_ctrl.c/h           # I/O controller
│   │   └── pids_ctrl.c/h         # PIDs controller
│   ├── image/
│   │   ├── image_manager.c/h     # Image management
│   │   ├── layer.c/h             # Layer handling
│   │   ├── overlay.c/h           # OverlayFS integration
│   │   └── registry.c/h          # Image registry (simple)
│   ├── network/
│   │   ├── bridge.c/h            # Bridge network
│   │   ├── veth.c/h              # Veth pair creation
│   │   ├── iptables.c/h          # NAT/forwarding rules
│   │   └── dns.c/h               # DNS configuration
│   ├── storage/
│   │   ├── volume.c/h            # Volume management
│   │   └── mount.c/h             # Mount operations
│   ├── cli/
│   │   ├── commands.c/h          # CLI command handlers
│   │   └── parser.c/h            # Argument parsing
│   └── utils/
│       ├── logger.c/h            # Logging utilities
│       ├── error.c/h             # Error handling
│       └── syscall_wrappers.c/h  # Syscall wrappers
├── include/
│   └── tinydocker.h              # Main header
├── tests/
│   ├── test_namespaces.c
│   ├── test_cgroups.c
│   ├── test_containers.c
│   └── integration_tests.sh
├── _debug/
│   └── debug_helpers.c/h         # Debugging utilities
├── _experiments/
│   └── prototype.c               # Experimental features
├── docs/
│   ├── architecture.md
│   ├── namespaces.md
│   ├── cgroups.md
│   └── api.md
├── Makefile
└── README.md
```



## Implementation Details

### 1. Namespace Isolation (All 6 Namespaces)

**Core syscalls**: `clone()`, `unshare()`, `setns()`

- **PID Namespace** ([src/namespaces/pid_ns.c](src/namespaces/pid_ns.c)): Isolate process IDs, container gets PID 1
- **Mount Namespace** ([src/namespaces/mount_ns.c](src/namespaces/mount_ns.c)): Private filesystem view, pivot_root for rootfs
- **Network Namespace** ([src/namespaces/net_ns.c](src/namespaces/net_ns.c)): Isolated network stack
- **UTS Namespace** ([src/namespaces/uts_ns.c](src/namespaces/uts_ns.c)): Custom hostname/domain
- **IPC Namespace** ([src/namespaces/ipc_ns.c](src/namespaces/ipc_ns.c)): Isolated System V IPC, POSIX queues
- **User Namespace** ([src/namespaces/user_ns.c](src/namespaces/user_ns.c)): UID/GID mapping for rootless containers

### 2. Cgroup v2 Resource Management

**Unified hierarchy**: `/sys/fs/cgroup/`Controllers in [src/cgroups/](src/cgroups/):

- **CPU**: CPU shares, CFS quotas/periods, cpuset
- **Memory**: Hard/soft limits, OOM control, swap limits
- **I/O**: Read/write bandwidth limits, IOPS
- **PIDs**: Maximum process count

### 3. Image Management System

**OverlayFS-based layering** ([src/image/](src/image/)):

- Layer storage with content-addressable storage (SHA256)
- Image manifest (JSON metadata)
- Overlay mount: lowerdir (image layers) + upperdir (container layer) + workdir
- Simple tar-based image format

### 4. Networking

**Bridge + Veth Architecture** ([src/network/](src/network/)):

```mermaid
graph LR
    Container[Container eth0] --> Veth1[veth pair]
    Veth1 --> Bridge[tinydocker0 bridge]
    Bridge --> Host[Host network]
    Host --> Internet[Internet via NAT]
```



- Create bridge network (`tinydocker0`)
- Veth pairs: one end in container netns, one on bridge
- IP assignment (simple DHCP or static)
- iptables NAT for external connectivity
- Port mapping support

### 5. Volume Management

**Bind mounts and volumes** ([src/storage/volume.c](src/storage/volume.c)):

- Named volumes stored in `/var/lib/tinydocker/volumes/`
- Bind mount host directories
- Mount propagation control

### 6. CLI Interface

**Commands** ([src/cli/commands.c](src/cli/commands.c)):

```bash
tinydocker run [OPTIONS] IMAGE [COMMAND]
  -it              # Interactive + TTY
  -d               # Detached
  --name NAME      # Container name
  --cpu-shares N   # CPU shares
  --memory SIZE    # Memory limit
  -p HOST:CONT     # Port mapping
  -v HOST:CONT     # Volume mount

tinydocker ps              # List containers
tinydocker stop NAME       # Stop container
tinydocker rm NAME         # Remove container
tinydocker images          # List images
tinydocker pull IMAGE      # Pull image (simple)
tinydocker exec NAME CMD   # Execute in running container
tinydocker logs NAME       # View logs
```



### 7. Container Lifecycle

```mermaid
sequenceDiagram
    participant User
    participant CLI
    participant Runtime
    participant Namespaces
    participant Cgroups
    participant Container
    
    User->>CLI: tinydocker run ubuntu /bin/bash
    CLI->>Runtime: create_container config
    Runtime->>Cgroups: setup_cgroups cpu memory io
    Runtime->>Namespaces: "clone CLONE_NEWPID|NEWNS|NEWNET..."
    Namespaces->>Container: fork with namespaces
    Container->>Container: setup_mount pivot_root
    Container->>Container: setup_network configure_veth
    Container->>Container: "execve /bin/bash"
    Container-->>User: Interactive shell
```



## Key Technical Components

### Container Creation Flow

1. Parse CLI args, validate image exists
2. Create container config (resources, mounts, network)
3. Setup cgroup hierarchy for container
4. Clone with namespace flags: `CLONE_NEWPID | CLONE_NEWNS | CLONE_NEWNET | CLONE_NEWUTS | CLONE_NEWIPC | CLONE_NEWUSER`
5. Child process: setup rootfs with OverlayFS
6. Execute `pivot_root()` to change root
7. Setup network (create veth pair, attach to bridge)
8. Drop capabilities for security
9. Apply UID/GID mapping
10. `execve()` container entrypoint

### Critical Syscalls Used

- `clone()`, `unshare()`, `setns()` - namespaces
- `pivot_root()`, `mount()`, `umount()` - filesystem
- `sethostname()` - UTS namespace
- `prctl()` - capability management
- `ioctl()` with `NETLINK_ROUTE` - networking
- Write to `/sys/fs/cgroup/*` - cgroup configuration

### Security Considerations

- Drop unnecessary capabilities
- Seccomp filters (whitelist syscalls)
- AppArmor/SELinux profiles (optional)
- Read-only root filesystem option
- No-new-privileges flag

## Build System

**Makefile targets**:

- `make` - Build tinydocker binary
- `make install` - Install to `/usr/local/bin/`
- `make test` - Run tests (requires root)
- `make clean` - Clean build artifacts

**Dependencies**:

- libcap (capability management)
- libseccomp (syscall filtering)
- Standard C library (glibc)

## Testing Strategy

1. **Unit tests** ([tests/](tests/)): Test individual namespace/cgroup components
2. **Integration tests**: Full container lifecycle tests
3. **Rootfs preparation**: Simple Alpine/Ubuntu rootfs tarballs for testing
4. **Requires root/sudo**: Most tests need elevated privileges

## Documentation

- [docs/architecture.md](docs/architecture.md): System design, data structures
- [docs/namespaces.md](docs/namespaces.md): Namespace implementation details, syscalls