# TinyDocker Go - Build Instructions

## Prerequisites

### System Requirements
- **OS**: Linux (Ubuntu 20.04+, Debian 11+, or similar)
- **Kernel**: 4.0+ with required features:
  - Namespaces (PID, Mount, Network, UTS, IPC, User)
  - Cgroups v2
  - OverlayFS support
- **Go**: 1.21 or later
- **Root Access**: Required for container operations

### Install Go on Linux

```bash
# Ubuntu/Debian
wget https://go.dev/dl/go1.21.0.linux-amd64.tar.gz
sudo tar -C /usr/local -xzf go1.21.0.linux-amd64.tar.gz
export PATH=$PATH:/usr/local/go/bin

# Verify installation
go version
```

### Check Kernel Features

```bash
# Check namespaces
ls /proc/self/ns/

# Check cgroup v2
mount | grep cgroup2

# Check overlay support
modprobe overlay
lsmod | grep overlay
```

## Build Steps

### 1. Clone/Navigate to Project

```bash
cd /path/to/tinyDocker/go
```

### 2. Download Dependencies

```bash
go mod download
# or
go mod tidy
```

### 3. Build the Binary

```bash
# Using Makefile
make build

# Or directly with go
mkdir -p ../bin
cd cmd/tinydocker
go build -o ../../bin/tinydocker .
cd ../..
```

### 4. Verify Build

```bash
ls -lh ../bin/tinydocker
../bin/tinydocker --help
```

Expected output:
```
TinyDocker - A lightweight container runtime

Usage:
  tinydocker [command]

Available Commands:
  daemon      Run TinyDocker daemon with API server
  images      List images
  init        Initialize TinyDocker system
  ps          List containers
  pull        Pull or import an image
  rm          Remove one or more containers
  run         Run a container from an image
  stop        Stop one or more running containers
  ...
```

## Initialize System

```bash
sudo ../bin/tinydocker init
```

This will:
- Create `/var/lib/tinydocker` directories
- Setup bridge network (`tinydocker0`)
- Configure iptables NAT rules
- Initialize cgroup hierarchy

## Test Build

### Unit Tests (No Root Required)

```bash
make test
# or
go test -v ./test/unit/...
```

### Integration Tests (Requires Root)

```bash
sudo make test-integration
# or
sudo go test -v -tags=integration ./test/integration/...
```

## Quick Start

### 1. Prepare a Rootfs Image

```bash
# Option A: Export from Docker
docker export $(docker create alpine) | gzip > alpine.tar.gz

# Option B: Download minimal rootfs
wget https://dl-cdn.alpinelinux.org/alpine/v3.18/releases/x86_64/alpine-minirootfs-3.18.0-x86_64.tar.gz
mv alpine-minirootfs-3.18.0-x86_64.tar.gz alpine.tar.gz
```

### 2. Import Image

```bash
sudo ../bin/tinydocker pull alpine.tar.gz alpine
```

### 3. Run a Container

```bash
# Interactive
sudo ../bin/tinydocker run --name test alpine /bin/sh

# Detached
sudo ../bin/tinydocker run -d --name background alpine /bin/sleep 300

# With resource limits
sudo ../bin/tinydocker run -d \
  --name limited \
  --cpu 512 \
  --memory 536870912 \
  --pids 100 \
  alpine /bin/sleep 300
```

### 4. Manage Containers

```bash
# List containers
sudo ../bin/tinydocker ps -a

# Stop container
sudo ../bin/tinydocker stop test

# Remove container
sudo ../bin/tinydocker rm test
```

### 5. Run API Daemon

```bash
# Start daemon
sudo ../bin/tinydocker daemon --listen 127.0.0.1:8080

# In another terminal, test API
curl http://localhost:8080/containers
curl http://localhost:8080/images
```

## Troubleshooting

### Build Errors

**Issue**: `package X is not in GOROOT`
```bash
# Solution: Run go mod tidy
go mod tidy
go mod download
```

**Issue**: `cannot find package`
```bash
# Solution: Ensure Go version is 1.21+
go version

# Update if needed
sudo rm -rf /usr/local/go
# Download and install Go 1.21+
```

### Runtime Errors

**Issue**: "Operation not permitted"
```bash
# Solution: Run with sudo
sudo ../bin/tinydocker ...
```

**Issue**: "cgroup v2 not available"
```bash
# Check cgroup mount
mount | grep cgroup

# For systems using cgroup v1, you may need to enable v2
# Add to kernel boot params: systemd.unified_cgroup_hierarchy=1
```

**Issue**: "Network bridge already exists"
```bash
# This is normal - bridge is reused
# To reset network:
sudo ip link delete tinydocker0
sudo ../bin/tinydocker init
```

### Performance Issues

**Issue**: Slow startup
```bash
# Check system resources
free -h
df -h

# Ensure overlay filesystem is supported
cat /proc/filesystems | grep overlay
```

## Development Workflow

### Format Code

```bash
make fmt
# or
go fmt ./...
```

### Lint Code

```bash
make lint
# or
go vet ./...
golint ./...
```

### Add New Features

1. Edit source files in `pkg/` or `cmd/`
2. Add tests in `test/unit/` or `test/integration/`
3. Run tests: `make test`
4. Build: `make build`
5. Test manually: `sudo ../bin/tinydocker ...`

### Debug

```bash
# Enable debug logging
sudo ../bin/tinydocker -d run alpine /bin/sh

# Use delve debugger
go install github.com/go-delve/delve/cmd/dlv@latest
sudo dlv exec ../bin/tinydocker -- run alpine /bin/sh
```

## Installation (Optional)

```bash
# Install to system
sudo make install

# Now you can use:
sudo tinydocker run alpine /bin/sh
```

## Uninstallation

```bash
# Remove binary
sudo rm /usr/local/bin/tinydocker

# Remove data (WARNING: Deletes all containers and images)
sudo rm -rf /var/lib/tinydocker

# Remove bridge network
sudo ip link delete tinydocker0

# Remove iptables rules (manual cleanup may be needed)
sudo iptables -t nat -L -n -v
```

## Platform Notes

### Ubuntu 22.04+
- Cgroup v2 enabled by default ✅
- All features should work out of the box

### Ubuntu 20.04
- May need to enable cgroup v2:
  ```bash
  # Edit /etc/default/grub
  GRUB_CMDLINE_LINUX="systemd.unified_cgroup_hierarchy=1"
  sudo update-grub
  sudo reboot
  ```

### Debian 11+
- Works with default configuration ✅

### Other Distributions
- Ensure kernel 4.0+ with namespace and cgroup v2 support
- Verify OverlayFS is available

## Cross-Compilation (Not Recommended)

TinyDocker is Linux-specific and cannot run on Windows/macOS. However, you can build on these platforms:

```bash
# Build Linux binary on Windows/macOS
GOOS=linux GOARCH=amd64 go build -o tinydocker-linux ./cmd/tinydocker

# Transfer to Linux system and run
```

## CI/CD Integration

### GitHub Actions Example

```yaml
name: Build and Test

on: [push, pull_request]

jobs:
  build:
    runs-on: ubuntu-latest
    
    steps:
    - uses: actions/checkout@v2
    - uses: actions/setup-go@v2
      with:
        go-version: 1.21
    
    - name: Build
      run: cd go && make build
    
    - name: Unit Tests
      run: cd go && make test
    
    - name: Integration Tests
      run: cd go && sudo make test-integration
```

## Getting Help

- Check documentation in `docs/`
- Review examples in this file
- Run with `-d` flag for debug output
- Check logs in `/var/lib/tinydocker/containers/{name}/container.log`

## Next Steps

- Read [User Guide](docs/user_guide.md) for detailed usage
- Check [API Reference](docs/api.md) for REST API
- See [Architecture](docs/architecture.md) for design details
- Review [Development Guide](docs/development.md) for contributing


