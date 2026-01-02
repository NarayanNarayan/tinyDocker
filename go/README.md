# TinyDocker - Go Implementation

A lightweight container runtime built with Go, demonstrating Linux namespaces, cgroups, and container orchestration using Go-idiomatic patterns.

## Features

### Core Container Runtime
- ✅ **Container Lifecycle**: Create, start, stop, remove
- ✅ **Process Isolation**: PID, Mount, Network, UTS, IPC, User namespaces
- ✅ **Resource Management**: Cgroup v2 (CPU, Memory, I/O, PIDs)
- ✅ **Concurrent Operations**: Goroutines and channels for parallel container management
- ✅ **Event Streaming**: Real-time container events via channels

### Image Management
- ✅ **Image Import**: Tar/tar.gz extraction
- ✅ **OverlayFS**: Layered filesystem with COW
- ✅ **Image Registry**: Local storage and URL pulling
- ✅ **OCI Support**: Basic OCI image format compatibility

### Networking
- ✅ **Bridge Network**: Linux bridge with veth pairs
- ✅ **IP Allocation**: Automatic IP assignment
- ✅ **Port Forwarding**: Host to container port mapping
- ✅ **NAT/Forwarding**: iptables integration
- ✅ **Network Isolation**: Per-container network namespace

### Storage
- ✅ **Volumes**: Named volumes and bind mounts
- ✅ **Mount Management**: Flexible volume mounting
- ✅ **Read-Only Mounts**: Security and data protection

### Go-Specific Features
- ✅ **Cobra CLI**: Rich command-line interface
- ✅ **REST API**: HTTP API with gorilla/mux
- ✅ **Context Support**: Cancellation and timeouts
- ✅ **Structured Logging**: Using logrus
- ✅ **Error Handling**: Custom error types with context
- ✅ **Concurrent Safe**: Thread-safe operations with mutexes

## Quick Start

### Prerequisites
- Linux (kernel 4.0+)
- Go 1.21+
- Root privileges

### Installation

```bash
cd go
make build
sudo ./bin/tinydocker init
```

### Basic Usage

```bash
# Import an image
sudo ./bin/tinydocker pull /path/to/rootfs.tar alpine

# Run a container
sudo ./bin/tinydocker run --name test alpine /bin/sh

# List containers
sudo ./bin/tinydocker ps -a

# Stop container
sudo ./bin/tinydocker stop test

# Remove container
sudo ./bin/tinydocker rm test
```

### Run API Daemon

```bash
# Start daemon
sudo ./bin/tinydocker daemon

# Use API
curl http://localhost:8080/containers
```

## Architecture

```
CLI/API → Runtime Manager → Container Runtime
                        ↓
    ┌──────────────────┴─────────────────┐
    ↓          ↓         ↓        ↓      ↓
Namespaces  Cgroups  Images  Network  Storage
```

See [Architecture Documentation](docs/architecture.md) for details.

## Documentation

- **[User Guide](docs/user_guide.md)** - How to use TinyDocker
- **[API Reference](docs/api.md)** - REST API documentation
- **[Architecture](docs/architecture.md)** - System design and internals
- **[Development Guide](docs/development.md)** - Contributing and development

## Project Structure

```
go/
├── cmd/tinydocker/       # CLI commands
├── pkg/
│   ├── namespaces/       # Namespace management
│   ├── cgroups/          # Cgroup v2 control
│   ├── image/            # Image management
│   ├── network/          # Networking
│   ├── storage/          # Volumes
│   ├── runtime/          # Container runtime
│   ├── api/              # REST API
│   └── util/             # Utilities
├── test/
│   ├── unit/             # Unit tests
│   └── integration/      # Integration tests
└── docs/                 # Documentation
```

## Examples

### Run with Resource Limits
```bash
sudo tinydocker run \
  --name limited \
  --cpu 512 \
  --memory 536870912 \
  --pids 100 \
  alpine /workload
```

### Run with Port Mapping
```bash
sudo tinydocker run -d \
  --name web \
  -p 8080:80/tcp \
  alpine /webserver
```

### Run with Volumes
```bash
sudo tinydocker run -it \
  --name dev \
  -m $(pwd):/workspace \
  -w /workspace \
  alpine /bin/sh
```

## Testing

```bash
# Unit tests
make test

# Integration tests (requires root)
sudo make test-integration

# All tests
sudo go test -v ./...
```

## API Examples

```bash
# Create container
curl -X POST http://localhost:8080/containers/create \
  -H "Content-Type: application/json" \
  -d '{"name":"api_test","image":"alpine","command":"/bin/sleep","args":["300"]}'

# Start container
curl -X POST http://localhost:8080/containers/api_test/start

# Get container info
curl http://localhost:8080/containers/api_test

# Stream events
curl http://localhost:8080/events
```

## Dependencies

- `github.com/spf13/cobra` - CLI framework
- `github.com/sirupsen/logrus` - Structured logging
- `golang.org/x/sys` - System calls
- `github.com/vishvananda/netlink` - Network configuration
- `github.com/gorilla/mux` - HTTP routing
- `github.com/stretchr/testify` - Testing

## Limitations

- Single bridge network
- No OCI registry support
- Basic image management
- No container-to-container DNS
- No exec into running containers
- No log streaming

## Comparison with C Implementation

| Feature | C Implementation | Go Implementation |
|---------|-----------------|-------------------|
| Namespaces | ✅ | ✅ |
| Cgroups | ✅ v2 | ✅ v2 |
| Images | ✅ | ✅ |
| Networking | ✅ | ✅ (netlink) |
| CLI | ✅ | ✅ (cobra) |
| API | ❌ | ✅ (REST) |
| Concurrency | ❌ | ✅ (goroutines) |
| Error Handling | Basic | Rich with context |
| Testing | Basic | Unit + Integration |
| Event System | ❌ | ✅ (channels) |

## Contributing

See [Development Guide](docs/development.md) for details.

## License

Educational project - See LICENSE file

## Acknowledgments

- Linux kernel for namespaces and cgroups
- Open Container Initiative for standards
- Go community for excellent libraries

## References

- [Linux Namespaces](https://man7.org/linux/man-pages/man7/namespaces.7.html)
- [Control Groups v2](https://www.kernel.org/doc/html/latest/admin-guide/cgroup-v2.html)
- [OCI Specifications](https://github.com/opencontainers)
- [Effective Go](https://golang.org/doc/effective_go.html)
