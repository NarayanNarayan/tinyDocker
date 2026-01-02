---
name: TinyDocker Go Implementation
overview: Create an enhanced Go implementation of TinyDocker in a separate directory, leveraging Go's concurrency, error handling, and standard library while maintaining full feature parity with the C version plus additional enhancements.
todos:
  - id: go-project-setup
    content: Setup Go project structure, go.mod, and Makefile
    status: completed
  - id: go-utils
    content: Implement utility packages (logging, errors, syscalls)
    status: completed
    dependencies:
      - go-project-setup
  - id: go-namespaces
    content: Implement all 6 namespace packages with Go syscalls
    status: completed
    dependencies:
      - go-utils
  - id: go-cgroups
    content: Implement cgroup v2 controllers in Go
    status: completed
    dependencies:
      - go-utils
  - id: go-image
    content: Build image management with OCI support
    status: completed
    dependencies:
      - go-utils
  - id: go-network
    content: Implement networking with netlink and CNI
    status: completed
    dependencies:
      - go-namespaces
  - id: go-storage
    content: Create storage and volume management
    status: completed
    dependencies:
      - go-namespaces
  - id: go-runtime
    content: Build container runtime with goroutines and channels
    status: completed
    dependencies:
      - go-namespaces
      - go-cgroups
      - go-image
      - go-network
      - go-storage
  - id: go-cli
    content: Implement CLI using cobra framework
    status: completed
    dependencies:
      - go-runtime
  - id: go-api
    content: Create REST API server with gorilla/mux
    status: completed
    dependencies:
      - go-runtime
  - id: go-tests
    content: Add unit and integration tests
    status: completed
    dependencies:
      - go-cli
      - go-api
  - id: go-docs
    content: Write Go-specific documentation and API spec
    status: completed
    dependencies:
      - go-tests
---

# TinyDocker Go Implementation Plan

## Overview

Build a production-grade container runtime in Go with enhanced features, better error handling, and Go-idiomatic patterns. This implementation will be in a separate `go/` directory and leverage Go's strengths:

- **Goroutines & Channels**: Concurrent container operations, event streaming
- **Better Error Handling**: Rich error types with context
- **Standard Library**: JSON for state, HTTP for registry, context for cancellation
- **Testing**: Built-in testing framework with table-driven tests
- **Interfaces**: Clean abstractions for pluggable components

## Project Structure

```javascript
tinyDocker/
├── [existing C implementation]
└── go/
    ├── cmd/
    │   └── tinydocker/
    │       └── main.go              # CLI entry point
    ├── pkg/
    │   ├── namespaces/
    │   │   ├── manager.go           # Namespace orchestration
    │   │   ├── pid.go
    │   │   ├── mount.go
    │   │   ├── network.go
    │   │   ├── uts.go
    │   │   ├── ipc.go
    │   │   └── user.go
    │   ├── cgroups/
    │   │   ├── manager.go           # Cgroup v2 manager
    │   │   ├── cpu.go
    │   │   ├── memory.go
    │   │   ├── io.go
    │   │   └── pids.go
    │   ├── image/
    │   │   ├── manager.go           # Image operations
    │   │   ├── layer.go
    │   │   ├── overlay.go
    │   │   ├── registry.go
    │   │   └── oci.go               # OCI image support
    │   ├── network/
    │   │   ├── bridge.go
    │   │   ├── veth.go
    │   │   ├── iptables.go
    │   │   ├── dns.go
    │   │   └── cni.go               # CNI plugin support
    │   ├── storage/
    │   │   ├── volume.go
    │   │   ├── mount.go
    │   │   └── driver.go            # Storage driver interface
    │   ├── runtime/
    │   │   ├── container.go         # Container lifecycle
    │   │   ├── config.go
    │   │   ├── process.go
    │   │   ├── exec.go
    │   │   └── state.go             # State management
    │   ├── api/
    │   │   ├── server.go            # REST API server
    │   │   ├── handlers.go
    │   │   └── types.go
    │   └── util/
    │       ├── log.go               # Structured logging
    │       ├── errors.go            # Custom error types
    │       └── syscall.go           # Syscall wrappers
    ├── internal/
    │   └── cli/
    │       ├── run.go               # Command implementations
    │       ├── ps.go
    │       ├── stop.go
    │       ├── rm.go
    │       ├── exec.go
    │       ├── logs.go
    │       └── images.go
    ├── test/
    │   ├── integration/
    │   │   └── container_test.go
    │   └── fixtures/
    │       └── alpine-rootfs.tar.gz
    ├── docs/
    │   ├── go-architecture.md
    │   └── api-spec.yaml            # OpenAPI spec
    ├── go.mod
    ├── go.sum
    ├── Makefile
    └── README.md
```



## Go-Specific Enhancements

### 1. Goroutines for Concurrency

**Container Lifecycle Events**:

```go
type ContainerEvent struct {
    Type      EventType
    Container *Container
    Timestamp time.Time
}

// Event stream for monitoring
events := make(chan ContainerEvent, 100)
go container.Start(ctx, events)
```

**Concurrent Operations**:

- Parallel container startup
- Background log streaming
- Async cleanup operations
- Health check monitoring

### 2. Context for Cancellation

```go
func (c *Container) Start(ctx context.Context) error {
    // Respect context cancellation
    select {
    case <-ctx.Done():
        return ctx.Err()
    case <-time.After(30 * time.Second):
        return errors.New("startup timeout")
    }
}
```



### 3. Rich Error Handling

```go
type ContainerError struct {
    Container string
    Op        string
    Err       error
}

func (e *ContainerError) Error() string {
    return fmt.Sprintf("container %s: %s: %v", e.Container, e.Op, e.Err)
}

func (e *ContainerError) Unwrap() error { return e.Err }
```



### 4. Interface-Based Design

```go
type StorageDriver interface {
    Create(name string) error
    Mount(name string) (string, error)
    Unmount(name string) error
    Remove(name string) error
}

type overlayDriver struct{}
type btrfsDriver struct{}
type zfsDriver struct{}
```



### 5. Structured Logging

```go
import "github.com/sirupsen/logrus"

log.WithFields(logrus.Fields{
    "container": name,
    "pid":       pid,
    "image":     image,
}).Info("Container started")
```



### 6. REST API Server

```go
// HTTP API for programmatic access
type Server struct {
    runtime *runtime.Runtime
}

func (s *Server) ServeHTTP() {
    r := mux.NewRouter()
    r.HandleFunc("/containers", s.ListContainers).Methods("GET")
    r.HandleFunc("/containers", s.CreateContainer).Methods("POST")
    r.HandleFunc("/containers/{id}/start", s.StartContainer).Methods("POST")
    // ...
}
```



### 7. OCI Compatibility

- Support OCI image format
- OCI runtime spec compatibility
- Export/import OCI images

### 8. CNI Plugin Support

- Standard CNI interface
- Pluggable network drivers
- Better network isolation

## Key Implementation Details

### Container Runtime with Goroutines

```go
type Runtime struct {
    containers map[string]*Container
    mu         sync.RWMutex
    eventCh    chan ContainerEvent
}

func (r *Runtime) Start(ctx context.Context) {
    // Event loop in goroutine
    go func() {
        for event := range r.eventCh {
            r.handleEvent(event)
        }
    }()
}
```



### Namespace Management

```go
type NamespaceConfig struct {
    PID     bool
    Mount   bool
    Network bool
    UTS     bool
    IPC     bool
    User    bool
}

func (c *Container) setupNamespaces(config NamespaceConfig) error {
    // Use unix.SYS_CLONE with proper flags
    flags := uintptr(0)
    if config.PID {
        flags |= unix.CLONE_NEWPID
    }
    // ...
    return unix.Unshare(int(flags))
}
```



### Cgroup v2 with Go

```go
type CgroupManager struct {
    root string
}

func (m *CgroupManager) SetCPULimit(container string, quota, period int64) error {
    path := filepath.Join(m.root, container, "cpu.max")
    value := fmt.Sprintf("%d %d", quota, period)
    return os.WriteFile(path, []byte(value), 0644)
}
```



### Image Management with OCI

```go
import "github.com/opencontainers/image-spec/specs-go/v1"

type ImageManager struct {
    store string
}

func (m *ImageManager) Pull(ctx context.Context, ref string) (*v1.Image, error) {
    // Download OCI image
    // Extract layers
    // Setup overlay
}
```



### Network with Netlink

```go
import "github.com/vishvananda/netlink"

func createVethPair(name1, name2 string) error {
    veth := &netlink.Veth{
        LinkAttrs: netlink.LinkAttrs{Name: name1},
        PeerName:  name2,
    }
    return netlink.LinkAdd(veth)
}
```



## CLI with cobra

```go
import "github.com/spf13/cobra"

var runCmd = &cobra.Command{
    Use:   "run [OPTIONS] IMAGE [COMMAND]",
    Short: "Run a container",
    RunE: func(cmd *cobra.Command, args []string) error {
        // Implementation
    },
}

func init() {
    runCmd.Flags().BoolP("detach", "d", false, "Detached mode")
    runCmd.Flags().StringP("name", "n", "", "Container name")
    // ...
}
```



## Testing Strategy

### Unit Tests

```go
func TestContainerCreate(t *testing.T) {
    tests := []struct {
        name    string
        config  ContainerConfig
        wantErr bool
    }{
        {
            name: "valid config",
            config: ContainerConfig{
                Name:  "test",
                Image: "alpine",
            },
            wantErr: false,
        },
        // More test cases...
    }
    
    for _, tt := range tests {
        t.Run(tt.name, func(t *testing.T) {
            err := CreateContainer(tt.config)
            if (err != nil) != tt.wantErr {
                t.Errorf("CreateContainer() error = %v, wantErr %v", err, tt.wantErr)
            }
        })
    }
}
```



### Integration Tests

```go
func TestContainerLifecycle(t *testing.T) {
    if os.Getuid() != 0 {
        t.Skip("Requires root")
    }
    
    ctx := context.Background()
    runtime := NewRuntime()
    
    // Create
    container, err := runtime.Create(ctx, config)
    require.NoError(t, err)
    
    // Start
    err = container.Start(ctx)
    require.NoError(t, err)
    
    // Stop
    err = container.Stop(ctx, 10*time.Second)
    require.NoError(t, err)
    
    // Remove
    err = runtime.Remove(ctx, container.ID)
    require.NoError(t, err)
}
```



## Dependencies

```go
module github.com/narayan/tinydocker

go 1.21

require (
    github.com/spf13/cobra v1.8.0           // CLI framework
    github.com/sirupsen/logrus v1.9.3       // Structured logging
    golang.org/x/sys v0.15.0                // System calls
    github.com/vishvananda/netlink v1.1.0   // Network configuration
    github.com/opencontainers/runtime-spec v1.1.0  // OCI runtime spec
    github.com/opencontainers/image-spec v1.1.0    // OCI image spec
    github.com/gorilla/mux v1.8.1           // HTTP router
    github.com/stretchr/testify v1.8.4      // Testing helpers
    gopkg.in/yaml.v3 v3.0.1                 // YAML parsing
)
```



## Enhanced Features

### 1. Health Checks

```go
type HealthCheck struct {
    Test     []string
    Interval time.Duration
    Timeout  time.Duration
    Retries  int
}

func (c *Container) StartHealthCheck(ctx context.Context) {
    go func() {
        ticker := time.NewTicker(c.HealthCheck.Interval)
        defer ticker.Stop()
        
        for {
            select {
            case <-ctx.Done():
                return
            case <-ticker.C:
                c.runHealthCheck()
            }
        }
    }()
}
```



### 2. Resource Monitoring

```go
type Stats struct {
    CPU     CPUStats
    Memory  MemoryStats
    Network NetworkStats
    BlockIO BlockIOStats
}

func (c *Container) Stats(ctx context.Context) <-chan Stats {
    ch := make(chan Stats)
    go func() {
        ticker := time.NewTicker(time.Second)
        defer ticker.Stop()
        
        for {
            select {
            case <-ctx.Done():
                close(ch)
                return
            case <-ticker.C:
                ch <- c.collectStats()
            }
        }
    }()
    return ch
}
```



### 3. Event Streaming

```go
type EventType string

const (
    EventContainerCreate EventType = "create"
    EventContainerStart  EventType = "start"
    EventContainerStop   EventType = "stop"
    EventContainerDie    EventType = "die"
)

func (r *Runtime) Events(ctx context.Context) <-chan Event {
    ch := make(chan Event, 100)
    // Stream events
    return ch
}
```



### 4. Plugins System

```go
type Plugin interface {
    Name() string
    Init() error
    Close() error
}

type NetworkPlugin interface {
    Plugin
    CreateNetwork(name string) error
    ConnectContainer(containerID string) error
}
```



### 5. Checkpointing (Optional)

```go
import "github.com/checkpoint-restore/go-criu/v5/rpc"

func (c *Container) Checkpoint(dir string) error {
    // CRIU integration for container checkpoint/restore
}
```



## Build & Distribution

### Makefile

```makefile
.PHONY: build test install clean

build:
	cd go && go build -o ../bin/tinydocker ./cmd/tinydocker

test:
	cd go && go test -v ./...

test-integration:
	cd go && go test -v -tags=integration ./test/integration/

install:
	cp bin/tinydocker /usr/local/bin/

clean:
	rm -rf bin/
```



### Cross-compilation

```bash
# Build for multiple platforms
GOOS=linux GOARCH=amd64 go build -o tinydocker-linux-amd64
GOOS=linux GOARCH=arm64 go build -o tinydocker-linux-arm64
```



## API Documentation

OpenAPI/Swagger spec for REST API:

- `/api/v1/containers`
- `/api/v1/images`
- `/api/v1/networks`
- `/api/v1/volumes`
- `/api/v1/events`

## Migration Path

For users of C version:

1. State compatibility layer
2. CLI compatibility mode
3. Gradual migration scripts

## Performance Optimizations

1. **Connection Pooling**: Reuse netlink sockets
2. **Caching**: Cache cgroup/namespace lookups
3. **Batch Operations**: Group cgroup writes
4. **Lazy Loading**: Load container state on-demand
5. **Memory Pooling**: Reuse buffers for I/O