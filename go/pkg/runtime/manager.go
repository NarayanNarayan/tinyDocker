package runtime

import (
	"context"
	"os"
	"path/filepath"
	"sync"
	
	"github.com/narayan/tinydocker/pkg/util"
)

// Manager manages containers
type Manager struct {
	containers map[string]*Container
	mu         sync.RWMutex
	
	eventCh chan Event
}

// NewManager creates a new runtime manager
func NewManager() *Manager {
	return &Manager{
		containers: make(map[string]*Container),
		eventCh:    make(chan Event, 100),
	}
}

// Init initializes the runtime system
func (m *Manager) Init() error {
	// Create container directory
	if err := util.MkdirAll("/var/lib/tinydocker/containers", 0755); err != nil {
		return err
	}
	
	// Load existing containers
	if err := m.loadContainers(); err != nil {
		util.Warn("Failed to load existing containers:", err)
	}
	
	util.Info("Runtime system initialized")
	return nil
}

// Create creates a new container
func (m *Manager) Create(ctx context.Context, config *Config) (*Container, error) {
	m.mu.Lock()
	defer m.mu.Unlock()
	
	// Check if container already exists
	if _, exists := m.containers[config.Name]; exists {
		return nil, util.NewError(util.ErrTypeContainer, "create", config.Name, 
			util.NewError(util.ErrTypeGeneric, "exists", "", nil))
	}
	
	// Create container
	container, err := Create(ctx, config)
	if err != nil {
		return nil, err
	}
	
	m.containers[config.Name] = container
	
	// Forward container events
	go m.forwardEvents(container)
	
	return container, nil
}

// Get returns a container by name
func (m *Manager) Get(name string) (*Container, error) {
	m.mu.RLock()
	defer m.mu.RUnlock()
	
	container, exists := m.containers[name]
	if !exists {
		return nil, util.NewError(util.ErrTypeNotFound, "get_container", name, nil)
	}
	
	return container, nil
}

// List returns all containers
func (m *Manager) List() []*Container {
	m.mu.RLock()
	defer m.mu.RUnlock()
	
	containers := make([]*Container, 0, len(m.containers))
	for _, container := range m.containers {
		containers = append(containers, container)
	}
	
	return containers
}

// Start starts a container
func (m *Manager) Start(ctx context.Context, name string) error {
	container, err := m.Get(name)
	if err != nil {
		return err
	}
	
	return container.Start(ctx)
}

// Stop stops a container
func (m *Manager) Stop(ctx context.Context, name string) error {
	container, err := m.Get(name)
	if err != nil {
		return err
	}
	
	return container.Stop(ctx, 10)
}

// Remove removes a container
func (m *Manager) Remove(ctx context.Context, name string, force bool) error {
	container, err := m.Get(name)
	if err != nil {
		return err
	}
	
	if err := container.Remove(ctx, force); err != nil {
		return err
	}
	
	m.mu.Lock()
	delete(m.containers, name)
	m.mu.Unlock()
	
	return nil
}

// Exec executes a command in a running container
func (m *Manager) Exec(ctx context.Context, name string, command []string) error {
	container, err := m.Get(name)
	if err != nil {
		return err
	}
	
	if container.State != StateRunning {
		return util.NewError(util.ErrTypeContainer, "exec", name, 
			util.NewError(util.ErrTypeGeneric, "not_running", "", nil))
	}
	
	// TODO: Implement exec using nsenter or similar
	util.Warnf("Exec not fully implemented yet for container %s", name)
	return nil
}

// Events returns the event channel
func (m *Manager) Events() <-chan Event {
	return m.eventCh
}

func (m *Manager) forwardEvents(container *Container) {
	for event := range container.Events() {
		select {
		case m.eventCh <- event:
		default:
			// Channel full
		}
	}
}

func (m *Manager) loadContainers() error {
	containerDir := "/var/lib/tinydocker/containers"
	
	entries, err := os.ReadDir(containerDir)
	if err != nil {
		return err
	}
	
	for _, entry := range entries {
		if !entry.IsDir() {
			continue
		}
		
		name := entry.Name()
		state, err := LoadState(name)
		if err != nil {
			util.Warnf("Failed to load state for container %s: %v", name, err)
			continue
		}
		
		// Reconstruct container object (simplified)
		container := &Container{
			Name:      state.Name,
			ID:        state.ID,
			Image:     state.Image,
			PID:       state.PID,
			State:     state.State,
			Created:   state.Created,
			Started:   state.Started,
			RootFS:    state.RootFS,
			IPAddress: state.IPAddress,
			LogPath:   filepath.Join(containerDir, name, "container.log"),
			Config:    DefaultConfig(), // Would need to persist this
			eventCh:   make(chan Event, 10),
			stopCh:    make(chan struct{}),
		}
		
		m.containers[name] = container
		
		util.Debugf("Loaded container: %s (state: %s)", name, state.State)
	}
	
	return nil
}

// Cleanup cleans up all containers
func (m *Manager) Cleanup(ctx context.Context) error {
	m.mu.Lock()
	defer m.mu.Unlock()
	
	for name, container := range m.containers {
		if container.State == StateRunning {
			util.Infof("Stopping container: %s", name)
			container.Stop(ctx, 5)
		}
	}
	
	return nil
}

