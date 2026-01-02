package namespaces

import (
	"os"
	"path/filepath"
	
	"github.com/narayan/tinydocker/pkg/util"
	"golang.org/x/sys/unix"
)

// SetupMount sets up the mount namespace and rootfs
func SetupMount(rootfs string) error {
	util.Infof("Setting up mount namespace with rootfs: %s", rootfs)
	
	// Make current mount namespace private
	if err := util.Mount("", "/", "", unix.MS_REC|unix.MS_PRIVATE, ""); err != nil {
		return err
	}
	
	// Setup rootfs
	if err := util.SetupRootfs(rootfs); err != nil {
		return err
	}
	
	// Mount essential filesystems
	if err := MountEssentialFS(); err != nil {
		return err
	}
	
	util.Info("Mount namespace setup complete")
	return nil
}

// MountEssentialFS mounts proc, sys, dev, etc.
func MountEssentialFS() error {
	// Mount /proc
	MountProc()
	
	// Mount /sys
	MountSys()
	
	// Mount /dev
	MountDev()
	
	return nil
}

// BindMount performs a bind mount
func BindMount(source, target string, readonly bool) error {
	if err := util.MkdirAll(target, 0755); err != nil {
		return err
	}
	
	flags := uintptr(unix.MS_BIND | unix.MS_REC)
	if err := util.Mount(source, target, "", flags, ""); err != nil {
		return err
	}
	
	if readonly {
		flags |= unix.MS_REMOUNT | unix.MS_RDONLY
		if err := util.Mount(source, target, "", flags, ""); err != nil {
			return err
		}
	}
	
	util.Debugf("Bind mounted %s to %s (readonly=%v)", source, target, readonly)
	return nil
}

// MakePrivate makes a mount point private
func MakePrivate(path string) error {
	return util.Mount("", path, "", unix.MS_REC|unix.MS_PRIVATE, "")
}

