package cgroups

import (
	"fmt"
	"os"
	"path/filepath"
	"syscall"
	
	"github.com/narayan/tinydocker/pkg/util"
)

const (
	// CgroupRoot is the root path for tinydocker cgroups
	CgroupRoot = "/sys/fs/cgroup/tinydocker"
	// Cgroup2SuperMagic is the magic number for cgroup v2
	Cgroup2SuperMagic = 0x63677270
)

// Limits holds cgroup resource limits
type Limits struct {
	// CPU
	CPUShares  int64
	CPUQuota   int64
	CPUPeriod  int64
	CPUSetCPUs string
	
	// Memory
	MemoryLimit     int64
	MemorySoftLimit int64
	MemorySwapLimit int64
	OOMKillDisable  bool
	
	// I/O
	IOWeight    int64
	IOReadBPS   int64
	IOWriteBPS  int64
	IOReadIOPS  int64
	IOWriteIOPS int64
	
	// PIDs
	PIDsMax int64
}

// Manager manages cgroups for containers
type Manager struct {
	root string
}

// NewManager creates a new cgroup manager
func NewManager() *Manager {
	return &Manager{root: CgroupRoot}
}

// Init initializes the cgroup subsystem
func (m *Manager) Init() error {
	// Check if cgroup v2 is available
	if !IsV2Available() {
		util.Warn("Cgroup v2 not available, resource limits may not work")
		return nil
	}
	
	// Create tinydocker cgroup root
	if err := util.MkdirAll(m.root, 0755); err != nil && !os.IsExist(err) {
		return util.WrapError(err, "create_cgroup_root", m.root)
	}
	
	// Enable controllers
	controllersPath := "/sys/fs/cgroup/cgroup.subtree_control"
	controllers := "+cpu +memory +io +pids"
	if err := util.WriteFile(controllersPath, controllers); err != nil {
		util.Warn("Failed to enable some cgroup controllers (may need root)")
	}
	
	util.Info("Cgroup v2 initialized")
	return nil
}

// IsV2Available checks if cgroup v2 is available
func IsV2Available() bool {
	var fs syscall.Statfs_t
	if err := syscall.Statfs("/sys/fs/cgroup", &fs); err != nil {
		return false
	}
	return fs.Type == Cgroup2SuperMagic
}

// Create creates a cgroup for a container
func (m *Manager) Create(name string, limits *Limits) error {
	cgroupPath := m.GetPath(name)
	
	// Create cgroup directory
	if err := os.Mkdir(cgroupPath, 0755); err != nil && !os.IsExist(err) {
		return util.WrapError(err, "create_cgroup", name)
	}
	
	util.Infof("Created cgroup: %s", cgroupPath)
	
	// Apply resource limits
	if limits != nil {
		if err := m.Update(name, limits); err != nil {
			util.Warn("Failed to apply some cgroup limits")
		}
	}
	
	return nil
}

// AddProcess adds a process to the cgroup
func (m *Manager) AddProcess(name string, pid int) error {
	procsPath := filepath.Join(m.GetPath(name), "cgroup.procs")
	pidStr := fmt.Sprintf("%d", pid)
	
	if err := util.WriteFile(procsPath, pidStr); err != nil {
		return util.WrapError(err, "add_to_cgroup", name)
	}
	
	util.Debugf("Added PID %d to cgroup %s", pid, name)
	return nil
}

// Update updates cgroup limits
func (m *Manager) Update(name string, limits *Limits) error {
	if limits == nil {
		return nil
	}
	
	// Apply CPU limits
	if err := SetCPULimits(name, limits); err != nil {
		util.Warn("Failed to set CPU limits:", err)
	}
	
	// Apply memory limits
	if err := SetMemoryLimits(name, limits); err != nil {
		util.Warn("Failed to set memory limits:", err)
	}
	
	// Apply I/O limits
	if err := SetIOLimits(name, limits); err != nil {
		util.Warn("Failed to set I/O limits:", err)
	}
	
	// Apply PIDs limit
	if limits.PIDsMax > 0 {
		if err := SetPIDsLimit(name, limits.PIDsMax); err != nil {
			util.Warn("Failed to set PIDs limit:", err)
		}
	}
	
	return nil
}

// Remove removes a cgroup
func (m *Manager) Remove(name string) error {
	cgroupPath := m.GetPath(name)
	
	if err := os.Remove(cgroupPath); err != nil && !os.IsNotExist(err) {
		return util.WrapError(err, "remove_cgroup", name)
	}
	
	util.Debugf("Removed cgroup: %s", name)
	return nil
}

// GetPath returns the full path to a container's cgroup
func (m *Manager) GetPath(name string) string {
	return filepath.Join(m.root, name)
}

