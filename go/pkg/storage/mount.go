package storage

import (
	"path/filepath"
	"strings"
	
	"github.com/narayan/tinydocker/pkg/namespaces"
	"github.com/narayan/tinydocker/pkg/util"
)

// MountSpec represents a mount specification
type MountSpec struct {
	Source   string
	Target   string
	Type     VolumeType
	ReadOnly bool
	Next     *MountSpec
}

// ParseMountSpec parses a mount specification string
// Format: source:target[:ro]
func ParseMountSpec(spec string) *MountSpec {
	parts := strings.Split(spec, ":")
	
	mount := &MountSpec{
		ReadOnly: false,
	}
	
	if len(parts) >= 2 {
		mount.Source = parts[0]
		mount.Target = parts[1]
		
		if len(parts) >= 3 && parts[2] == "ro" {
			mount.ReadOnly = true
		}
	} else {
		mount.Source = spec
		mount.Target = spec
	}
	
	// Determine type
	if mount.Source[0] == '/' {
		mount.Type = VolumeTypeBind
	} else {
		mount.Type = VolumeTypeNamed
	}
	
	return mount
}

// ApplyMounts applies all mounts to a container rootfs
func ApplyMounts(head *MountSpec, rootfs string) error {
	mgr := NewManager()
	current := head
	
	for current != nil {
		targetPath := filepath.Join(rootfs, current.Target)
		
		// Create target directory
		util.MkdirAll(targetPath, 0755)
		
		switch current.Type {
		case VolumeTypeBind:
			if err := namespaces.BindMount(current.Source, targetPath, current.ReadOnly); err != nil {
				util.Errorf("Failed to bind mount %s to %s: %v", 
					current.Source, targetPath, err)
				return err
			}
			
		case VolumeTypeNamed:
			// Ensure volume exists
			if !mgr.Exists(current.Source) {
				util.Infof("Creating volume: %s", current.Source)
				mgr.Create(current.Source)
			}
			
			volumePath := mgr.GetPath(current.Source)
			if err := namespaces.BindMount(volumePath, targetPath, current.ReadOnly); err != nil {
				util.Errorf("Failed to mount volume %s: %v", current.Source, err)
				return err
			}
			
		case VolumeTypeTmpfs:
			if err := util.Mount("tmpfs", targetPath, "tmpfs", 0, "size=64M"); err != nil {
				util.Errorf("Failed to mount tmpfs at %s: %v", targetPath, err)
				return err
			}
		}
		
		util.Debugf("Mounted %s to %s (%s, readonly=%v)", 
			current.Source, targetPath, current.Type, current.ReadOnly)
		
		current = current.Next
	}
	
	return nil
}

// AddMount adds a mount to the list
func AddMount(head *MountSpec, source, target string, volType VolumeType, readonly bool) *MountSpec {
	newMount := &MountSpec{
		Source:   source,
		Target:   target,
		Type:     volType,
		ReadOnly: readonly,
		Next:     head,
	}
	return newMount
}

// FreeMounts frees a mount list
func FreeMounts(head *MountSpec) {
	// Go has garbage collection, but we keep this for API compatibility
}

