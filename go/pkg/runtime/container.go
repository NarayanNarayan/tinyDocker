package runtime

import (
	"context"
	"crypto/sha256"
	"fmt"
	"os"
	"os/exec"
	"path/filepath"
	"syscall"
	"time"
	
	"github.com/narayan/tinydocker/pkg/cgroups"
	"github.com/narayan/tinydocker/pkg/image"
	"github.com/narayan/tinydocker/pkg/namespaces"
	"github.com/narayan/tinydocker/pkg/network"
	"github.com/narayan/tinydocker/pkg/storage"
	"github.com/narayan/tinydocker/pkg/util"
)

// Container represents a running container
type Container struct {
	Name    string
	ID      string
	Image   string
	PID     int
	State   State
	Created time.Time
	Started time.Time
	
	Config      *Config
	Overlay     *image.OverlayConfig
	RootFS      string
	LogPath     string
	IPAddress   string
	
	// Channels for events and control
	eventCh chan Event
	stopCh  chan struct{}
}

// Event represents a container event
type Event struct {
	Type      EventType
	Container *Container
	Timestamp time.Time
	Message   string
}

// EventType represents the type of event
type EventType string

const (
	// EventCreate is fired when container is created
	EventCreate EventType = "create"
	// EventStart is fired when container starts
	EventStart EventType = "start"
	// EventStop is fired when container stops
	EventStop EventType = "stop"
	// EventDie is fired when container dies
	EventDie EventType = "die"
)

// Create creates a new container
func Create(ctx context.Context, config *Config) (*Container, error) {
	util.Infof("Creating container: %s", config.Name)
	
	container := &Container{
		Name:    config.Name,
		ID:      generateID(config.Name),
		Image:   config.Image,
		State:   StateCreated,
		Created: time.Now(),
		Config:  config,
		eventCh: make(chan Event, 10),
		stopCh:  make(chan struct{}),
	}
	
	// Create container directory
	containerDir := filepath.Join("/var/lib/tinydocker/containers", config.Name)
	if err := util.MkdirAll(containerDir, 0755); err != nil {
		return nil, err
	}
	
	// Setup log path
	container.LogPath = filepath.Join(containerDir, "container.log")
	
	// Get image
	imgMgr := image.NewManager()
	img, err := imgMgr.Get(config.Image)
	if err != nil {
		return nil, util.NewError(util.ErrTypeImage, "get_image", config.Image, err)
	}
	
	// Setup overlay filesystem
	overlay, err := image.CreateOverlay(config.Name, img.RootFSPath)
	if err != nil {
		return nil, err
	}
	container.Overlay = overlay
	
	if err := image.MountOverlay(overlay); err != nil {
		return nil, err
	}
	
	container.RootFS = overlay.Merged
	
	// Apply mounts
	if config.Mounts != nil {
		if err := storage.ApplyMounts(config.Mounts, container.RootFS); err != nil {
			util.Warn("Failed to apply some mounts:", err)
		}
	}
	
	// Create cgroup
	cgroupMgr := cgroups.NewManager()
	if err := cgroupMgr.Create(config.Name, config.CgroupLimits); err != nil {
		util.Warn("Failed to create cgroup:", err)
	}
	
	// Allocate IP if network enabled
	if config.NetworkEnabled {
		ip, err := network.AllocateIP(config.BridgeName)
		if err == nil {
			container.IPAddress = ip
			config.IPAddress = ip
		}
	}
	
	// Save state
	state := &ContainerState{
		Name:      container.Name,
		ID:        container.ID,
		Image:     container.Image,
		State:     container.State,
		Created:   container.Created,
		RootFS:    container.RootFS,
		IPAddress: container.IPAddress,
	}
	SaveState(config.Name, state)
	
	// Send create event
	container.sendEvent(EventCreate, "Container created")
	
	util.Infof("Container created: %s", config.Name)
	return container, nil
}

// Start starts the container
func (c *Container) Start(ctx context.Context) error {
	util.Infof("Starting container: %s", c.Name)
	
	// Create command
	cmd := exec.CommandContext(ctx, "/proc/self/exe", "container-init")
	
	// Setup namespaces
	cmd.SysProcAttr = &syscall.SysProcAttr{
		Cloneflags: uintptr(c.Config.Namespaces.GetCloneFlags()),
	}
	
	// Setup environment
	cmd.Env = c.Config.Env
	cmd.Dir = c.Config.WorkingDir
	
	// Setup stdio
	if c.Config.Interactive {
		cmd.Stdin = os.Stdin
		cmd.Stdout = os.Stdout
		cmd.Stderr = os.Stderr
	}
	
	// Start process
	if err := cmd.Start(); err != nil {
		return util.WrapError(err, "start_container", c.Name)
	}
	
	c.PID = cmd.Process.Pid
	c.State = StateRunning
	c.Started = time.Now()
	
	util.Infof("Container %s started with PID %d", c.Name, c.PID)
	
	// Add to cgroup
	cgroupMgr := cgroups.NewManager()
	if err := cgroupMgr.AddProcess(c.Name, c.PID); err != nil {
		util.Warn("Failed to add process to cgroup:", err)
	}
	
	// Setup networking from host side
	if c.Config.NetworkEnabled && c.IPAddress != "" {
		hostVeth, contVeth := network.GenerateVethName(c.PID)
		vethConfig := &network.VethConfig{
			HostVeth:      hostVeth,
			ContainerVeth: contVeth,
			ContainerIP:   c.IPAddress,
			Gateway:       c.Config.Gateway,
		}
		
		if err := network.SetupVeth(vethConfig, c.PID, c.Config.BridgeName); err != nil {
			util.Warn("Failed to setup container networking:", err)
		}
		
		// Setup port forwarding
		for _, pm := range c.Config.PortMappings {
			network.SetupPortForward(pm.HostPort, c.IPAddress, pm.ContainerPort, pm.Protocol)
		}
	}
	
	// Save state
	state := &ContainerState{
		Name:      c.Name,
		ID:        c.ID,
		Image:     c.Image,
		PID:       c.PID,
		State:     c.State,
		Created:   c.Created,
		Started:   c.Started,
		RootFS:    c.RootFS,
		IPAddress: c.IPAddress,
	}
	SaveState(c.Name, state)
	
	// Send start event
	c.sendEvent(EventStart, "Container started")
	
	// Wait for container if not detached
	if !c.Config.Detached {
		return c.Wait(ctx)
	}
	
	// Monitor container in background
	go c.monitor(ctx, cmd)
	
	return nil
}

// Wait waits for the container to exit
func (c *Container) Wait(ctx context.Context) error {
	// This would wait for the actual process
	// Simplified implementation
	util.Debugf("Waiting for container %s (PID %d)", c.Name, c.PID)
	
	// Wait for process
	process, err := os.FindProcess(c.PID)
	if err != nil {
		return err
	}
	
	state, err := process.Wait()
	if err != nil {
		return err
	}
	
	exitCode := 0
	if !state.Success() {
		exitCode = state.ExitCode()
	}
	
	c.State = StateExited
	
	// Save state
	SaveState(c.Name, &ContainerState{
		Name:     c.Name,
		ID:       c.ID,
		Image:    c.Image,
		State:    c.State,
		Created:  c.Created,
		ExitCode: exitCode,
	})
	
	c.sendEvent(EventDie, fmt.Sprintf("Container exited with code %d", exitCode))
	
	util.Infof("Container %s exited with code %d", c.Name, exitCode)
	return nil
}

// Stop stops the container
func (c *Container) Stop(ctx context.Context, timeout time.Duration) error {
	if c.State != StateRunning {
		util.Warnf("Container %s is not running", c.Name)
		return nil
	}
	
	util.Infof("Stopping container: %s", c.Name)
	
	process, err := os.FindProcess(c.PID)
	if err != nil {
		return err
	}
	
	// Send SIGTERM
	if err := process.Signal(syscall.SIGTERM); err != nil {
		util.Error("Failed to send SIGTERM:", err)
	}
	
	// Wait for timeout
	done := make(chan struct{})
	go func() {
		process.Wait()
		close(done)
	}()
	
	select {
	case <-done:
		// Process exited
	case <-time.After(timeout):
		// Force kill
		util.Warn("Container didn't stop gracefully, sending SIGKILL")
		process.Signal(syscall.SIGKILL)
		<-done
	}
	
	c.State = StateStopped
	SaveState(c.Name, &ContainerState{
		Name:    c.Name,
		ID:      c.ID,
		Image:   c.Image,
		State:   c.State,
		Created: c.Created,
	})
	
	c.sendEvent(EventStop, "Container stopped")
	
	util.Infof("Container stopped: %s", c.Name)
	return nil
}

// Remove removes the container
func (c *Container) Remove(ctx context.Context, force bool) error {
	if c.State == StateRunning {
		if !force {
			return util.NewError(util.ErrTypeContainer, "remove", c.Name, 
				fmt.Errorf("container is running, use force"))
		}
		c.Stop(ctx, 10*time.Second)
	}
	
	util.Infof("Removing container: %s", c.Name)
	
	// Cleanup overlay
	image.CleanupOverlay(c.Overlay)
	
	// Remove cgroup
	cgroupMgr := cgroups.NewManager()
	cgroupMgr.Remove(c.Name)
	
	// Remove container directory
	containerDir := filepath.Join("/var/lib/tinydocker/containers", c.Name)
	os.RemoveAll(containerDir)
	
	util.Infof("Container removed: %s", c.Name)
	return nil
}

func (c *Container) monitor(ctx context.Context, cmd *exec.Cmd) {
	cmd.Wait()
	c.State = StateExited
	c.sendEvent(EventDie, "Container died")
}

func (c *Container) sendEvent(eventType EventType, message string) {
	select {
	case c.eventCh <- Event{
		Type:      eventType,
		Container: c,
		Timestamp: time.Now(),
		Message:   message,
	}:
	default:
		// Channel full, skip event
	}
}

// Events returns the event channel
func (c *Container) Events() <-chan Event {
	return c.eventCh
}

func generateID(name string) string {
	h := sha256.New()
	h.Write([]byte(name + time.Now().String()))
	return fmt.Sprintf("%x", h.Sum(nil))[:12]
}

