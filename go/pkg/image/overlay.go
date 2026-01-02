package image

import (
	"path/filepath"
	
	"github.com/narayan/tinydocker/pkg/util"
	"golang.org/x/sys/unix"
)

// OverlayConfig holds overlay filesystem configuration
type OverlayConfig struct {
	LowerDir string // Image layers (read-only)
	UpperDir string // Container writable layer
	WorkDir  string // Overlay work directory
	Merged   string // Merged mount point
}

// CreateOverlay creates overlay directories for a container
func CreateOverlay(containerName, imageRootFS string) (*OverlayConfig, error) {
	containerPath := filepath.Join("/var/lib/tinydocker/containers", containerName)
	
	config := &OverlayConfig{
		LowerDir: imageRootFS,
		UpperDir: filepath.Join(containerPath, "upper"),
		WorkDir:  filepath.Join(containerPath, "work"),
		Merged:   filepath.Join(containerPath, "merged"),
	}
	
	// Create directories
	dirs := []string{config.UpperDir, config.WorkDir, config.Merged}
	for _, dir := range dirs {
		if err := util.MkdirAll(dir, 0755); err != nil {
			return nil, err
		}
	}
	
	util.Debugf("Created overlay directories for %s", containerName)
	return config, nil
}

// MountOverlay mounts the overlay filesystem
func MountOverlay(config *OverlayConfig) error {
	options := "lowerdir=" + config.LowerDir +
		",upperdir=" + config.UpperDir +
		",workdir=" + config.WorkDir
	
	if err := util.Mount("overlay", config.Merged, "overlay", 0, options); err != nil {
		util.Errorf("Failed to mount overlay: %v", err)
		util.Errorf("Options: %s", options)
		return err
	}
	
	util.Debugf("Mounted overlay at %s", config.Merged)
	return nil
}

// UnmountOverlay unmounts the overlay filesystem
func UnmountOverlay(mergedPath string) error {
	if err := util.Unmount(mergedPath, unix.MNT_DETACH); err != nil {
		// Ignore EINVAL and ENOENT
		return nil
	}
	
	util.Debugf("Unmounted overlay from %s", mergedPath)
	return nil
}

// CleanupOverlay cleans up overlay directories
func CleanupOverlay(config *OverlayConfig) error {
	UnmountOverlay(config.Merged)
	// Directories will be removed with container directory
	return nil
}

