package storage

import (
	"encoding/json"
	"os"
	"path/filepath"
	"time"
	
	"github.com/narayan/tinydocker/pkg/util"
)

const (
	// VolumesDir is the directory for storing volumes
	VolumesDir = "/var/lib/tinydocker/volumes"
)

// VolumeType represents the type of volume
type VolumeType string

const (
	// VolumeTypeBind is a bind mount
	VolumeTypeBind VolumeType = "bind"
	// VolumeTypeNamed is a named volume
	VolumeTypeNamed VolumeType = "named"
	// VolumeTypeTmpfs is a tmpfs volume
	VolumeTypeTmpfs VolumeType = "tmpfs"
)

// Volume represents a storage volume
type Volume struct {
	Name       string      `json:"name"`
	Type       VolumeType  `json:"type"`
	Source     string      `json:"source"`
	Mountpoint string      `json:"mountpoint"`
	ReadOnly   bool        `json:"readonly"`
	Created    time.Time   `json:"created"`
}

// Manager manages volumes
type Manager struct {
	store string
}

// NewManager creates a new volume manager
func NewManager() *Manager {
	return &Manager{store: VolumesDir}
}

// Init initializes the volume system
func (m *Manager) Init() error {
	if err := util.MkdirAll(m.store, 0755); err != nil {
		return err
	}
	
	util.Info("Volume system initialized")
	return nil
}

// Create creates a named volume
func (m *Manager) Create(name string) error {
	volumePath := filepath.Join(m.store, name)
	
	if util.FileExists(volumePath) {
		util.Warnf("Volume %s already exists", name)
		return nil
	}
	
	if err := util.MkdirAll(volumePath, 0755); err != nil {
		return err
	}
	
	// Create metadata
	meta := &Volume{
		Name:    name,
		Type:    VolumeTypeNamed,
		Source:  volumePath,
		Created: time.Now(),
	}
	
	metaPath := filepath.Join(volumePath, ".metadata")
	data, _ := json.MarshalIndent(meta, "", "  ")
	util.WriteFile(metaPath, string(data))
	
	util.Infof("Created volume: %s", name)
	return nil
}

// Remove removes a volume
func (m *Manager) Remove(name string) error {
	volumePath := filepath.Join(m.store, name)
	
	if err := os.RemoveAll(volumePath); err != nil {
		return util.WrapError(err, "remove_volume", name)
	}
	
	util.Infof("Removed volume: %s", name)
	return nil
}

// Get returns a volume by name
func (m *Manager) Get(name string) (*Volume, error) {
	volumePath := filepath.Join(m.store, name)
	if !util.FileExists(volumePath) {
		return nil, util.NewError(util.ErrTypeNotFound, "get_volume", name, nil)
	}
	
	return &Volume{
		Name:   name,
		Type:   VolumeTypeNamed,
		Source: volumePath,
	}, nil
}

// List returns all volumes
func (m *Manager) List() ([]*Volume, error) {
	entries, err := os.ReadDir(m.store)
	if err != nil {
		return nil, util.WrapError(err, "list_volumes", "")
	}
	
	var volumes []*Volume
	for _, entry := range entries {
		if entry.IsDir() {
			vol, _ := m.Get(entry.Name())
			if vol != nil {
				volumes = append(volumes, vol)
			}
		}
	}
	
	return volumes, nil
}

// Exists checks if a volume exists
func (m *Manager) Exists(name string) bool {
	volumePath := filepath.Join(m.store, name)
	return util.FileExists(volumePath)
}

// GetPath returns the path to a volume
func (m *Manager) GetPath(name string) string {
	return filepath.Join(m.store, name)
}

