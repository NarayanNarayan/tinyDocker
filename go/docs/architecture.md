# TinyDocker Go Implementation - Architecture

## Overview

TinyDocker Go is a lightweight container runtime built with Go, demonstrating Linux namespaces, cgroups, and container orchestration using Go-idiomatic patterns and concurrency features.

## System Architecture

```
┌─────────────────────────────────────────────────────────────┐
│                     CLI / REST API                          │
│              (cobra)        (gorilla/mux)                   │
└──────────────────┬──────────────────────────────────────────┘
                   │
                   v
┌─────────────────────────────────────────────────────────────┐
│                   Runtime Manager                            │
│          (Goroutines, Channels, Context)                    │
└───┬────────┬────────┬────────┬────────┬─────────┬──────────┘
    │        │        │        │        │         │
    v        v        v        v        v         v
┌──────┐ ┌──────┐ ┌──────┐ ┌──────┐ ┌──────┐ ┌──────┐
│ NS   │ │Cgroup│ │Image │ │ Net  │ │ Vol  │ │ Proc │
│ Mgr  │ │  v2  │ │ Mgr  │ │ Mgr  │ │ Mgr  │ │ Mgr  │
└──────┘ └──────┘ └──────┘ └──────┘ └──────┘ └──────┘
```

## Core Components

### 1. Runtime Manager
- **Location**: `pkg/runtime/manager.go`
- **Purpose**: Central orchestrator for all container operations
- **Features**:
  - Concurrent container management using goroutines
  - Event streaming with channels
  - Context-based cancellation and timeouts
  - Thread-safe operations with mutexes

### 2. Container Runtime
- **Location**: `pkg/runtime/container.go`
- **Purpose**: Container lifecycle management
- **Operations**:
  - Create: Setup overlay, cgroup, network
  - Start: Launch process in namespaces
  - Stop: Graceful shutdown with SIGTERM/SIGKILL
  - Remove: Cleanup all resources
- **Concurrency**: Event channels for real-time monitoring

### 3. Namespace Manager
- **Location**: `pkg/namespaces/`
- **Namespaces Implemented**:
  - **PID**: Process isolation
  - **Mount**: Filesystem isolation
  - **Network**: Network stack isolation
  - **UTS**: Hostname isolation
  - **IPC**: Inter-process communication isolation
  - **User**: UID/GID mapping

### 4. Cgroup v2 Controller
- **Location**: `pkg/cgroups/`
- **Controllers**:
  - **CPU**: CPU shares and quotas
  - **Memory**: Memory limits and OOM
  - **I/O**: Block device I/O limits
  - **PIDs**: Process count limits
- **Implementation**: Unified cgroup v2 hierarchy

### 5. Image Manager
- **Location**: `pkg/image/`
- **Features**:
  - Tar/tar.gz extraction
  - OverlayFS for layered filesystems
  - Image registry (local + pull from URL)
  - OCI image format support (basic)

### 6. Network Manager
- **Location**: `pkg/network/`
- **Components**:
  - Bridge networking
  - Veth pair creation
  - IP allocation
  - iptables NAT/forwarding
  - Port forwarding
- **Library**: Uses `vishvananda/netlink` for netlink operations

### 7. Storage/Volume Manager
- **Location**: `pkg/storage/`
- **Volume Types**:
  - Bind mounts
  - Named volumes
  - tmpfs
- **Operations**: Create, list, remove volumes

## Data Flow

### Container Creation Flow

```
1. CLI Command (tinydocker run)
   ↓
2. Runtime Manager.Create()
   ↓
3. Image Manager.Get() → Fetch rootfs
   ↓
4. Image.CreateOverlay() → Setup overlay filesystem
   ↓
5. Storage.ApplyMounts() → Mount volumes
   ↓
6. Cgroup.Create() → Create cgroup hierarchy
   ↓
7. Network.AllocateIP() → Allocate container IP
   ↓
8. Container created, state saved
```

### Container Start Flow

```
1. Container.Start()
   ↓
2. Fork process with namespace flags
   ↓
3. Add PID to cgroup
   ↓
4. Setup veth pair (host side)
   ↓
5. Container init process:
      - Setup mount namespace (pivot_root)
      - Setup network namespace (eth0, routes)
      - Setup UTS namespace (hostname)
      - exec() into command
   ↓
6. Monitor goroutine started
   ↓
7. Events emitted via channels
```

## Go-Specific Features

### Concurrency Patterns

#### 1. Event Streaming
```go
// Container events
eventCh := container.Events()
go func() {
    for event := range eventCh {
        log.Printf("Event: %s - %s", event.Type, event.Message)
    }
}()
```

#### 2. Context for Cancellation
```go
ctx, cancel := context.WithTimeout(context.Background(), 30*time.Second)
defer cancel()
container.Start(ctx)
```

#### 3. Concurrent Operations
```go
// Multiple containers can be managed concurrently
for _, name := range containerNames {
    go func(n string) {
        mgr.Start(ctx, n)
    }(name)
}
```

### Error Handling

Custom error types with context:
```go
type ContainerError struct {
    ContainerID string
    Operation   string
    Err         error
}
```

Wrapping errors for traceability:
```go
return util.WrapError(err, "start_container", containerName)
```

### Structured Logging

Using `logrus`:
```go
util.Infof("Container %s started with PID %d", name, pid)
util.Debugf("Network config: %+v", netConfig)
util.Errorf("Failed to mount: %v", err)
```

## API Architecture

### REST API (gorilla/mux)

Endpoints:
- `GET /containers` - List containers
- `POST /containers/create` - Create container
- `POST /containers/{id}/start` - Start container
- `POST /containers/{id}/stop` - Stop container
- `GET /containers/{id}` - Get container info
- `DELETE /containers/{id}` - Remove container
- `GET /images` - List images
- `POST /images/pull` - Pull image
- `GET /events` - Stream events (SSE)

### CLI (cobra)

Commands:
- `tinydocker run` - Run container
- `tinydocker ps` - List containers
- `tinydocker stop` - Stop containers
- `tinydocker rm` - Remove containers
- `tinydocker images` - List images
- `tinydocker pull` - Pull image
- `tinydocker init` - Initialize system
- `tinydocker daemon` - Run API daemon

## Security Model

### Namespace Isolation
- Each container runs in isolated namespaces
- PID 1 inside container is namespaced
- Separate network stack per container
- Mount isolation with pivot_root

### Resource Limits
- Cgroups enforce resource constraints
- Memory limits prevent OOM on host
- CPU shares for fair scheduling
- PIDs limit prevents fork bombs

### User Mapping
- User namespace support for UID/GID mapping
- Run as non-root inside container
- Capability dropping (planned)

## State Management

### Container State Persistence
- State saved to JSON: `/var/lib/tinydocker/containers/{name}/state.json`
- States: created, running, paused, stopped, exited
- Restored on daemon restart

### File System Layout
```
/var/lib/tinydocker/
├── images/
│   └── {image_name}/
│       ├── rootfs/
│       └── manifest.json
├── containers/
│   └── {container_name}/
│       ├── upper/      # Writable layer
│       ├── work/       # Overlay work dir
│       ├── merged/     # Merged view
│       ├── state.json  # Container state
│       └── container.log
└── volumes/
    └── {volume_name}/
```

## Performance Considerations

- **Goroutines**: Lightweight concurrent container operations
- **Channels**: Non-blocking event streaming
- **Overlay FS**: COW filesystem for efficient storage
- **Direct syscalls**: Using `golang.org/x/sys/unix` for performance

## Future Enhancements

1. **OCI Compliance**: Full OCI runtime spec
2. **CNI Plugins**: Pluggable network drivers
3. **Storage Drivers**: Multiple storage backends
4. **Checkpointing**: CRIU integration
5. **Health Checks**: Container health monitoring
6. **Metrics**: Prometheus integration
7. **Logging Drivers**: Pluggable log backends

## Dependencies

- `github.com/spf13/cobra` - CLI framework
- `github.com/sirupsen/logrus` - Structured logging
- `golang.org/x/sys` - System calls
- `github.com/vishvananda/netlink` - Network configuration
- `github.com/gorilla/mux` - HTTP routing
- `github.com/stretchr/testify` - Testing

