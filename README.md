# TinyDocker

A lightweight, educational container runtime implementation in C using Linux namespaces and cgroups v2.

## Features

### Namespace Isolation
- **PID Namespace**: Process isolation with independent PID numbering
- **Mount Namespace**: Private filesystem view with pivot_root
- **Network Namespace**: Isolated network stack with veth pairs
- **UTS Namespace**: Custom hostname/domainname
- **IPC Namespace**: Isolated System V IPC and POSIX message queues
- **User Namespace**: UID/GID mapping for rootless containers (optional)

### Resource Management (cgroups v2)
- **CPU**: CPU shares, quotas, periods, and cpuset
- **Memory**: Hard/soft limits, swap limits, OOM control
- **I/O**: Bandwidth and IOPS limits
- **PIDs**: Maximum process count limits

### Image Management
- **OverlayFS**: Layered filesystem with copy-on-write
- **Layer Storage**: Content-addressable storage with SHA256
- **Import/Export**: Tar-based image format
- **Registry**: Simple HTTP download and local import

### Networking
- **Bridge Network**: Default `tinydocker0` bridge
- **Veth Pairs**: Virtual ethernet pairs for container connectivity
- **NAT**: iptables-based NAT for external connectivity
- **Port Mapping**: Host-to-container port forwarding
- **DNS**: Automatic DNS configuration

### Volume Management
- **Named Volumes**: Persistent data storage
- **Bind Mounts**: Mount host directories
- **tmpfs**: Temporary in-memory filesystems

## Architecture

```
tinydocker (CLI)
    ↓
Container Runtime Engine
    ├── Namespace Manager (PID, Mount, Net, UTS, IPC, User)
    ├── Cgroup Controller (CPU, Memory, I/O, PIDs)
    ├── Image Manager (OverlayFS, Layers)
    ├── Network Manager (Bridge, Veth, iptables)
    └── Volume Manager (Bind mounts, Named volumes)
```

## Requirements

- Linux kernel 4.15+ (cgroup v2 support)
- Root privileges (for namespace/cgroup operations)
- Required packages:
  - `libcap-dev` - Capability management
  - `libseccomp-dev` - Seccomp filtering
  - `iptables` - Network address translation
  - `iproute2` - Network configuration (`ip` command)
  - `gcc` - C compiler
  - `make` - Build system

## Installation

### Install Dependencies

**Ubuntu/Debian:**
```bash
sudo apt-get update
sudo apt-get install -y build-essential libcap-dev libseccomp-dev \
                        iptables iproute2 wget curl
```

**RHEL/CentOS/Fedora:**
```bash
sudo dnf install -y gcc make libcap-devel libseccomp-devel \
                    iptables iproute wget curl
```

### Build from Source

```bash
cd tinyDocker
make
sudo make install
```

This will:
1. Compile all source files
2. Link the `tinydocker` binary
3. Install to `/usr/local/bin/`
4. Create necessary directories in `/var/lib/tinydocker/`

## Quick Start

### 1. Prepare a Root Filesystem

Download an Alpine Linux rootfs:
```bash
# Download Alpine minirootfs
wget https://dl-cdn.alpinelinux.org/alpine/v3.19/releases/x86_64/alpine-minirootfs-3.19.0-x86_64.tar.gz

# Import as an image
sudo tinydocker pull alpine-minirootfs-3.19.0-x86_64.tar.gz alpine
```

### 2. Run a Container

```bash
# Run interactive shell
sudo tinydocker run -it --name mycontainer alpine /bin/sh

# Run detached
sudo tinydocker run -d --name webserver alpine /bin/sleep 3600

# With resource limits
sudo tinydocker run -d --name limited \
  --memory 512M \
  --cpu-shares 512 \
  alpine /bin/sleep 3600
```

### 3. Manage Containers

```bash
# List containers
sudo tinydocker ps

# Stop a container
sudo tinydocker stop mycontainer

# Remove a container
sudo tinydocker rm mycontainer

# View logs
sudo tinydocker logs mycontainer
```

### 4. Manage Images

```bash
# List images
sudo tinydocker images

# Pull/import an image
sudo tinydocker pull /path/to/rootfs.tar myimage
```

## Usage

### Run Command

```bash
tinydocker run [OPTIONS] IMAGE [COMMAND] [ARG...]
```

**Options:**
- `-i, --interactive` - Keep STDIN open
- `-t, --tty` - Allocate a pseudo-TTY
- `-d, --detach` - Run container in background
- `-n, --name NAME` - Assign a name to the container
- `-h, --hostname HOSTNAME` - Set container hostname
- `-m, --memory SIZE` - Memory limit (e.g., "512M", "1G")
- `-c, --cpu-shares SHARES` - CPU shares (relative weight)
- `-v, --volume SRC:DEST[:ro]` - Bind mount a volume
- `-p, --port HOST:CONTAINER` - Publish a port
- `-e, --env KEY=VALUE` - Set environment variable

**Examples:**
```bash
# Interactive shell
sudo tinydocker run -it alpine /bin/sh

# Detached with resource limits
sudo tinydocker run -d --name web --memory 1G --cpu-shares 1024 alpine nginx

# With volumes and ports
sudo tinydocker run -d --name web \
  -v /host/data:/container/data \
  -p 8080:80 \
  alpine nginx

# With environment variables
sudo tinydocker run -d -e DB_HOST=localhost -e DB_PORT=5432 alpine app
```

### Other Commands

```bash
# List all containers
tinydocker ps

# Stop a container (sends SIGTERM, then SIGKILL after timeout)
tinydocker stop CONTAINER

# Remove containers
tinydocker rm CONTAINER [CONTAINER...]
tinydocker rm -f running_container  # Force remove

# Execute command in running container
tinydocker exec CONTAINER COMMAND [ARG...]

# View container logs
tinydocker logs CONTAINER
tinydocker logs -f CONTAINER  # Follow log output

# List images
tinydocker images

# Pull/import image
tinydocker pull IMAGE_URL|IMAGE_TAR

# Show version
tinydocker version

# Show help
tinydocker help
```

## Project Structure

```
tinyDocker/
├── src/
│   ├── main.c                    # Entry point
│   ├── utils/                    # Utility functions
│   │   ├── logger.c/h           # Logging system
│   │   ├── error.c/h            # Error handling
│   │   └── syscall_wrappers.c/h # Syscall wrappers
│   ├── namespaces/              # Namespace implementations
│   │   ├── ns_manager.c/h       # Namespace orchestration
│   │   ├── pid_ns.c/h           # PID namespace
│   │   ├── mount_ns.c/h         # Mount namespace
│   │   ├── net_ns.c/h           # Network namespace
│   │   ├── uts_ns.c/h           # UTS namespace
│   │   ├── ipc_ns.c/h           # IPC namespace
│   │   └── user_ns.c/h          # User namespace
│   ├── cgroups/                 # Cgroup controllers
│   │   ├── cgroup_manager.c/h   # Cgroup orchestration
│   │   ├── cpu_ctrl.c/h         # CPU controller
│   │   ├── memory_ctrl.c/h      # Memory controller
│   │   ├── io_ctrl.c/h          # I/O controller
│   │   └── pids_ctrl.c/h        # PIDs controller
│   ├── image/                   # Image management
│   │   ├── image_manager.c/h    # Image operations
│   │   ├── layer.c/h            # Layer handling
│   │   ├── overlay.c/h          # OverlayFS integration
│   │   └── registry.c/h         # Image registry
│   ├── network/                 # Networking
│   │   ├── bridge.c/h           # Bridge network
│   │   ├── veth.c/h             # Veth pair creation
│   │   ├── iptables.c/h         # NAT/forwarding
│   │   └── dns.c/h              # DNS configuration
│   ├── storage/                 # Storage management
│   │   ├── volume.c/h           # Volume operations
│   │   └── mount.c/h            # Mount operations
│   ├── runtime/                 # Container runtime
│   │   ├── container.c/h        # Container lifecycle
│   │   ├── process.c/h          # Process management
│   │   └── config.c/h           # Configuration
│   └── cli/                     # Command-line interface
│       ├── commands.c/h         # Command handlers
│       └── parser.c/h           # Argument parsing
├── include/
│   └── tinydocker.h            # Main header
├── tests/                       # Test files
├── docs/                        # Documentation
├── Makefile                     # Build system
└── README.md                    # This file
```

## How It Works

### Container Creation Flow

1. **Parse CLI arguments** - Extract image, command, resource limits, etc.
2. **Validate image** - Check if the image exists
3. **Create container directory** - Setup working directories
4. **Setup OverlayFS** - Mount image layers with writable layer
5. **Create cgroup** - Setup resource limits
6. **Clone process** - Create child with namespace flags:
   - `CLONE_NEWPID` - New PID namespace
   - `CLONE_NEWNS` - New mount namespace
   - `CLONE_NEWNET` - New network namespace
   - `CLONE_NEWUTS` - New UTS namespace
   - `CLONE_NEWIPC` - New IPC namespace
   - `CLONE_NEWUSER` - New user namespace (optional)
7. **Child process setup**:
   - Setup mount namespace
   - `pivot_root()` to new rootfs
   - Mount /proc, /sys, /dev
   - Setup network (loopback)
   - Drop capabilities
   - Execute command
8. **Parent process setup**:
   - Add child PID to cgroup
   - Setup veth pair and bridge
   - Configure iptables for NAT
   - Setup port forwarding
9. **Wait or detach** - Wait for container or return control

### Key System Calls

- `clone()` - Create child process with namespace flags
- `unshare()` - Disassociate parts of process execution context
- `setns()` - Join existing namespace
- `pivot_root()` - Change root filesystem
- `mount()`, `umount()` - Filesystem operations
- `sethostname()`, `setdomainname()` - UTS namespace
- `prctl()` - Process control (capabilities, etc.)
- `ioctl()` - Network interface control

## Limitations

This is an educational implementation with some limitations:

1. **Security**: Not production-ready, missing many security features
2. **Seccomp**: Syscall filtering not fully implemented
3. **Capabilities**: Simplified capability management
4. **User Namespaces**: Not enabled by default
5. **AppArmor/SELinux**: Not integrated
6. **Image Layers**: Simplified compared to OCI spec
7. **Registry**: Basic implementation, no OCI registry support
8. **Logging**: Simple file-based logging
9. **Storage Drivers**: Only OverlayFS supported
10. **Platform**: Linux x86_64 only

## Troubleshooting

### Permission Denied

```bash
Error: TinyDocker must be run as root
```
**Solution**: Run with `sudo` or as root user.

### Cgroup v2 Not Available

```bash
Cgroup v2 not available
```
**Solution**: Ensure kernel 4.15+ and cgroup v2 is mounted:
```bash
mount -t cgroup2 none /sys/fs/cgroup
```

### Image Not Found

```bash
Error: Image 'alpine' not found
```
**Solution**: Import an image first:
```bash
sudo tinydocker pull /path/to/rootfs.tar alpine
```

### Network Issues

```bash
Failed to setup container networking
```
**Solution**: Check if bridge exists and ip_forward is enabled:
```bash
ip link show tinydocker0
cat /proc/sys/net/ipv4/ip_forward  # Should be 1
```

### OverlayFS Mount Failed

```bash
Failed to mount overlay
```
**Solution**: Ensure OverlayFS is supported:
```bash
modprobe overlay
grep overlay /proc/filesystems
```

## Development

### Building for Debug

```bash
make debug
```

### Running Tests

```bash
make test  # Requires root
```

### Cleaning Build Artifacts

```bash
make clean
```

## Contributing

This is an educational project. Contributions are welcome!

1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Test thoroughly
5. Submit a pull request

## License

This project is provided for educational purposes. Use at your own risk.

## References

- [Linux Namespaces](https://man7.org/linux/man-pages/man7/namespaces.7.html)
- [Control Groups v2](https://www.kernel.org/doc/html/latest/admin-guide/cgroup-v2.html)
- [OverlayFS](https://www.kernel.org/doc/html/latest/filesystems/overlayfs.html)
- [OCI Runtime Specification](https://github.com/opencontainers/runtime-spec)
- [Docker Documentation](https://docs.docker.com/)

## Author

Educational implementation demonstrating container technology fundamentals.

## Acknowledgments

- Docker for inspiration and container concepts
- Linux kernel developers for namespaces and cgroups
- Open Container Initiative for standardization

