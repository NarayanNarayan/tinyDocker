package namespaces

import (
	"fmt"
	
	"github.com/narayan/tinydocker/pkg/util"
	"golang.org/x/sys/unix"
)

// Config holds namespace configuration
type Config struct {
	PID     bool
	Mount   bool
	Network bool
	UTS     bool
	IPC     bool
	User    bool
	
	Hostname   string
	Domainname string
	
	// User namespace mappings
	UIDMappings []IDMapping
	GIDMappings []IDMapping
}

// IDMapping represents a UID/GID mapping
type IDMapping struct {
	ContainerID int
	HostID      int
	Size        int
}

// DefaultConfig returns a default namespace configuration
func DefaultConfig() *Config {
	return &Config{
		PID:        true,
		Mount:      true,
		Network:    true,
		UTS:        true,
		IPC:        true,
		User:       false,
		Hostname:   "container",
		Domainname: "local",
	}
}

// GetCloneFlags returns the clone flags for the configuration
func (c *Config) GetCloneFlags() int {
	flags := unix.SIGCHLD
	
	if c.PID {
		flags |= unix.CLONE_NEWPID
	}
	if c.Mount {
		flags |= unix.CLONE_NEWNS
	}
	if c.Network {
		flags |= unix.CLONE_NEWNET
	}
	if c.UTS {
		flags |= unix.CLONE_NEWUTS
	}
	if c.IPC {
		flags |= unix.CLONE_NEWIPC
	}
	if c.User {
		flags |= unix.CLONE_NEWUSER
	}
	
	return flags
}

// SetupAll sets up all configured namespaces
func SetupAll(config *Config, rootfs string) error {
	util.Debug("Setting up namespaces")
	
	// Setup UTS namespace (hostname/domainname)
	if config.UTS {
		if err := SetupUTS(config.Hostname, config.Domainname); err != nil {
			return err
		}
	}
	
	// Setup mount namespace and rootfs
	if config.Mount && rootfs != "" {
		if err := SetupMount(rootfs); err != nil {
			return err
		}
	}
	
	// Setup IPC namespace
	if config.IPC {
		if err := SetupIPC(); err != nil {
			return err
		}
	}
	
	// Setup network namespace (loopback)
	if config.Network {
		if err := SetupNetwork(); err != nil {
			return err
		}
	}
	
	// PID namespace is set automatically by clone()
	if config.PID {
		util.Debug("PID namespace active")
	}
	
	return nil
}

// Enter enters an existing namespace
func Enter(pid int, nsType string) error {
	nsPath := fmt.Sprintf("/proc/%d/ns/%s", pid, nsType)
	
	fd, err := unix.Open(nsPath, unix.O_RDONLY, 0)
	if err != nil {
		return util.WrapError(err, "open_namespace", nsPath)
	}
	defer unix.Close(fd)
	
	var nsFlag int
	switch nsType {
	case "pid":
		nsFlag = unix.CLONE_NEWPID
	case "mnt":
		nsFlag = unix.CLONE_NEWNS
	case "net":
		nsFlag = unix.CLONE_NEWNET
	case "uts":
		nsFlag = unix.CLONE_NEWUTS
	case "ipc":
		nsFlag = unix.CLONE_NEWIPC
	case "user":
		nsFlag = unix.CLONE_NEWUSER
	default:
		return util.NewError(util.ErrTypeNamespace, "enter_namespace", nsType, nil)
	}
	
	return unix.Setns(fd, nsFlag)
}

// String returns a string representation of the config
func (c *Config) String() string {
	return fmt.Sprintf("PID=%v Mount=%v Network=%v UTS=%v IPC=%v User=%v", 
		c.PID, c.Mount, c.Network, c.UTS, c.IPC, c.User)
}

