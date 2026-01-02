package runtime

import (
	"github.com/narayan/tinydocker/pkg/cgroups"
	"github.com/narayan/tinydocker/pkg/namespaces"
	"github.com/narayan/tinydocker/pkg/network"
	"github.com/narayan/tinydocker/pkg/storage"
)

// Config holds container configuration
type Config struct {
	Name     string
	Image    string
	Hostname string
	Command  string
	Args     []string
	Env      []string
	
	// Namespaces
	Namespaces *namespaces.Config
	
	// Cgroups
	CgroupLimits *cgroups.Limits
	
	// Network
	NetworkEnabled  bool
	BridgeName      string
	IPAddress       string
	Gateway         string
	PortMappings    []PortMapping
	
	// Mounts
	Mounts *storage.MountSpec
	
	// Options
	Interactive   bool
	TTY           bool
	Detached      bool
	Privileged    bool
	ReadOnlyRootFS bool
	WorkingDir    string
	
	// User
	UID int
	GID int
}

// PortMapping represents a port mapping
type PortMapping struct {
	HostPort      int
	ContainerPort int
	Protocol      string
}

// DefaultConfig returns a default container configuration
func DefaultConfig() *Config {
	return &Config{
		Namespaces:     namespaces.DefaultConfig(),
		CgroupLimits:   &cgroups.Limits{},
		NetworkEnabled: true,
		BridgeName:     network.DefaultBridgeName,
		Gateway:        "172.17.0.1",
		Detached:       false,
		WorkingDir:     "/",
		UID:            0,
		GID:            0,
	}
}

// AddEnv adds an environment variable
func (c *Config) AddEnv(key, value string) {
	c.Env = append(c.Env, key+"="+value)
}

// AddPortMapping adds a port mapping
func (c *Config) AddPortMapping(hostPort, containerPort int, protocol string) {
	c.PortMappings = append(c.PortMappings, PortMapping{
		HostPort:      hostPort,
		ContainerPort: containerPort,
		Protocol:      protocol,
	})
}

