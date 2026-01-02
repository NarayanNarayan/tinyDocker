package util

import (
	"os"
	"path/filepath"
	
	"golang.org/x/sys/unix"
)

// SetupRootfs sets up the rootfs for a container using pivot_root
func SetupRootfs(rootfs string) error {
	// Ensure rootfs exists
	if !FileExists(rootfs) {
		return NewError(ErrTypeGeneric, "setup_rootfs", rootfs, 
			NewError(ErrTypeGeneric, "not_found", "", nil))
	}
	
	// Create .pivot_root directory for old root
	oldRoot := filepath.Join(rootfs, ".pivot_root")
	if err := MkdirAll(oldRoot, 0755); err != nil {
		return err
	}
	
	// Bind mount rootfs to itself (required for pivot_root)
	if err := Mount(rootfs, rootfs, "", unix.MS_BIND|unix.MS_REC, ""); err != nil {
		return WrapError(err, "bind_mount_rootfs", rootfs)
	}
	
	// Change to new root
	if err := os.Chdir(rootfs); err != nil {
		return WrapError(err, "chdir_rootfs", rootfs)
	}
	
	// Pivot root
	if err := PivotRoot(".", ".pivot_root"); err != nil {
		// Fallback to chroot if pivot_root fails
		Warnf("pivot_root failed, falling back to chroot: %v", err)
		
		if err := Chroot(rootfs); err != nil {
			return WrapError(err, "chroot", rootfs)
		}
		
		if err := os.Chdir("/"); err != nil {
			return WrapError(err, "chdir_root", "/")
		}
		
		Debugf("Used chroot for rootfs: %s", rootfs)
		return nil
	}
	
	// Change to new root
	if err := os.Chdir("/"); err != nil {
		return WrapError(err, "chdir_root", "/")
	}
	
	// Unmount old root
	oldRootPath := "/.pivot_root"
	if err := Unmount(oldRootPath, unix.MNT_DETACH); err != nil {
		Warn("Failed to unmount old root:", err)
	}
	
	// Remove old root directory
	os.RemoveAll(oldRootPath)
	
	Debugf("Pivot root complete: %s", rootfs)
	return nil
}

// SetupRootfsSimple sets up rootfs using simple chroot (fallback)
func SetupRootfsSimple(rootfs string) error {
	if err := Chroot(rootfs); err != nil {
		return WrapError(err, "chroot", rootfs)
	}
	
	if err := os.Chdir("/"); err != nil {
		return WrapError(err, "chdir", "/")
	}
	
	return nil
}


