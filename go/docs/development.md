# TinyDocker Development Guide

## Development Setup

### Prerequisites
- Go 1.21 or later
- Linux development environment
- Root access for testing
- Git

### Getting Started

```bash
# Clone repository
git clone https://github.com/narayan/tinydocker.git
cd tinydocker/go

# Install dependencies
go mod download

# Build
make build

# Run tests (unit tests don't require root)
make test

# Integration tests (require root)
sudo make test-integration
```

## Project Structure

```
go/
├── cmd/
│   └── tinydocker/
│       ├── main.go              # Entry point
│       └── commands/            # CLI commands
│           ├── root.go          # Root command
│           ├── run.go           # Run command
│           ├── ps.go            # List command
│           ├── stop.go          # Stop command
│           ├── rm.go            # Remove command
│           ├── images.go        # Images command
│           ├── pull.go          # Pull command
│           ├── init.go          # Init command
│           └── daemon.go        # Daemon command
├── pkg/
│   ├── util/                    # Utilities
│   │   ├── log.go              # Logging
│   │   ├── errors.go           # Error handling
│   │   └── syscall.go          # Syscall wrappers
│   ├── namespaces/             # Namespace management
│   │   ├── manager.go          # Orchestration
│   │   ├── pid.go              # PID namespace
│   │   ├── mount.go            # Mount namespace
│   │   ├── network.go          # Network namespace
│   │   ├── uts.go              # UTS namespace
│   │   ├── ipc.go              # IPC namespace
│   │   └── user.go             # User namespace
│   ├── cgroups/                # Cgroup v2 control
│   │   ├── manager.go          # Orchestration
│   │   ├── cpu.go              # CPU controller
│   │   ├── memory.go           # Memory controller
│   │   ├── io.go               # I/O controller
│   │   └── pids.go             # PIDs controller
│   ├── image/                  # Image management
│   │   ├── manager.go          # Image operations
│   │   ├── overlay.go          # OverlayFS
│   │   └── registry.go         # Pull/import
│   ├── network/                # Networking
│   │   ├── bridge.go           # Bridge network
│   │   ├── veth.go             # Veth pairs
│   │   └── iptables.go         # NAT/forwarding
│   ├── storage/                # Storage/volumes
│   │   ├── volume.go           # Volume management
│   │   └── mount.go            # Mount operations
│   ├── runtime/                # Container runtime
│   │   ├── manager.go          # Runtime orchestration
│   │   ├── container.go        # Container lifecycle
│   │   ├── config.go           # Configuration
│   │   ├── state.go            # State management
│   │   └── process.go          # Process management
│   └── api/                    # REST API
│       ├── server.go           # HTTP server
│       └── handlers.go         # API handlers
├── test/
│   ├── unit/                   # Unit tests
│   │   ├── namespaces_test.go
│   │   ├── cgroups_test.go
│   │   └── runtime_test.go
│   └── integration/            # Integration tests
│       ├── container_test.go
│       └── network_test.go
├── docs/                       # Documentation
│   ├── architecture.md
│   ├── api.md
│   ├── user_guide.md
│   └── development.md
├── go.mod                      # Go module definition
├── go.sum                      # Dependency checksums
├── Makefile                    # Build system
└── README.md                   # Project README
```

## Coding Standards

### Go Style
- Follow [Effective Go](https://golang.org/doc/effective_go.html)
- Use `gofmt` for formatting
- Use `golint` for linting
- Keep functions small and focused
- Document exported functions and types

### Error Handling
```go
// Use custom error types for context
err := util.NewError(util.ErrTypeContainer, "operation", "resource", cause)

// Wrap errors to preserve stack trace
return util.WrapError(err, "higher_level_operation", "resource")

// Log and return errors
if err != nil {
    util.Errorf("Operation failed: %v", err)
    return err
}
```

### Logging
```go
// Use structured logging
util.Info("Operation started")
util.Infof("Processing container: %s", name)
util.Debugf("Details: %+v", config)
util.Error("Operation failed")
util.Errorf("Failed to start container %s: %v", name, err)
```

### Concurrency
```go
// Use goroutines for concurrent operations
go func() {
    // Background work
}()

// Use channels for communication
eventCh := make(chan Event, 10)
go producer(eventCh)
go consumer(eventCh)

// Use context for cancellation
ctx, cancel := context.WithTimeout(context.Background(), 30*time.Second)
defer cancel()
operation(ctx)
```

## Testing

### Unit Tests
```go
// test/unit/example_test.go
func TestFunctionName(t *testing.T) {
    // Arrange
    input := "test"
    expected := "result"
    
    // Act
    result := FunctionName(input)
    
    // Assert
    assert.Equal(t, expected, result)
}
```

### Integration Tests
```go
// +build integration

func TestContainerLifecycle(t *testing.T) {
    if !isRoot() {
        t.Skip("Integration tests require root")
    }
    
    // Test code
}
```

### Running Tests
```bash
# Unit tests
go test ./test/unit/

# Integration tests (requires root)
sudo go test -tags=integration ./test/integration/

# With coverage
go test -cover ./...

# Verbose
go test -v ./...
```

## Adding New Features

### 1. Adding a New CLI Command

```go
// cmd/tinydocker/commands/mycommand.go
var myCmd = &cobra.Command{
    Use:   "mycommand [ARGS]",
    Short: "Short description",
    Long:  "Long description",
    RunE:  myCommandFunc,
}

func init() {
    // Add flags
    myCmd.Flags().StringVar(&myFlag, "flag", "", "Description")
    
    // Register command
    rootCmd.AddCommand(myCmd)
}

func myCommandFunc(cmd *cobra.Command, args []string) error {
    // Implementation
    return nil
}
```

### 2. Adding a New API Endpoint

```go
// pkg/api/handlers.go
func (s *Server) myHandler(w http.ResponseWriter, r *http.Request) {
    // Parse request
    var req MyRequest
    json.NewDecoder(r.Body).Decode(&req)
    
    // Process
    result, err := s.manager.MyOperation(req)
    if err != nil {
        errorResponse(w, err.Error(), http.StatusInternalServerError)
        return
    }
    
    // Respond
    jsonResponse(w, result, http.StatusOK)
}

// pkg/api/server.go (in setupRoutes)
s.router.HandleFunc("/my-endpoint", s.myHandler).Methods("POST")
```

### 3. Adding a New Package

```go
// pkg/mypackage/mypackage.go
package mypackage

import (
    "github.com/narayan/tinydocker/pkg/util"
)

// Manager manages my resources
type Manager struct {
    config Config
}

// NewManager creates a new manager
func NewManager() *Manager {
    return &Manager{}
}

// Init initializes the package
func (m *Manager) Init() error {
    util.Info("MyPackage initialized")
    return nil
}
```

## Debugging

### Enable Debug Logging
```bash
sudo tinydocker -d run alpine /bin/sh
```

### Using Delve Debugger
```bash
# Install delve
go install github.com/go-delve/delve/cmd/dlv@latest

# Debug
sudo dlv exec ./bin/tinydocker -- run alpine /bin/sh
```

### Tracing System Calls
```bash
# Run with strace
sudo strace -f ./bin/tinydocker run alpine /bin/sh
```

### Inspecting Container State
```bash
# Check container state file
sudo cat /var/lib/tinydocker/containers/mycontainer/state.json

# Check overlay mounts
sudo mount | grep tinydocker

# Check cgroups
cat /sys/fs/cgroup/tinydocker/mycontainer/cgroup.procs
```

## Performance Profiling

### CPU Profiling
```go
import "runtime/pprof"

f, _ := os.Create("cpu.prof")
pprof.StartCPUProfile(f)
defer pprof.StopCPUProfile()
```

### Memory Profiling
```go
import "runtime/pprof"

f, _ := os.Create("mem.prof")
pprof.WriteHeapProfile(f)
f.Close()
```

### Analysis
```bash
go tool pprof cpu.prof
```

## Contributing

### Workflow
1. Fork the repository
2. Create a feature branch: `git checkout -b feature/my-feature`
3. Make changes
4. Write tests
5. Run tests: `make test`
6. Commit: `git commit -am 'Add my feature'`
7. Push: `git push origin feature/my-feature`
8. Create Pull Request

### Commit Messages
```
Short summary (50 chars or less)

Detailed explanation if needed. Wrap at 72 characters.
Explain what and why, not how.

- Bullet points are okay
- Use present tense: "Add feature" not "Added feature"
```

### Code Review
- All code must be reviewed before merging
- Tests must pass
- Code must be formatted (`gofmt`)
- Documentation must be updated

## Common Development Tasks

### Adding a New Namespace Type
1. Create `pkg/namespaces/myns.go`
2. Add flag to `Config` struct in `manager.go`
3. Implement setup function
4. Add to `GetCloneFlags()` method
5. Test with unit tests

### Adding a New Cgroup Controller
1. Create `pkg/cgroups/mycontroller.go`
2. Add fields to `Limits` struct
3. Implement `SetMyController()` in manager
4. Test with integration tests

### Modifying Container Lifecycle
- Edit `pkg/runtime/container.go`
- Update state machine in `state.go`
- Add tests in `test/integration/container_test.go`

## Resources

- [Linux Namespaces](https://man7.org/linux/man-pages/man7/namespaces.7.html)
- [Control Groups v2](https://www.kernel.org/doc/html/latest/admin-guide/cgroup-v2.html)
- [OCI Runtime Spec](https://github.com/opencontainers/runtime-spec)
- [Go Documentation](https://golang.org/doc/)
- [Cobra CLI Framework](https://github.com/spf13/cobra)
- [Gorilla Mux](https://github.com/gorilla/mux)

## Getting Help

- Read the documentation in `docs/`
- Check existing issues on GitHub
- Review test files for examples
- Ask in discussions or create an issue

