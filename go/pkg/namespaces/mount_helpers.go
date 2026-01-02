package namespaces

import (
	"os"
	
	"github.com/narayan/tinydocker/pkg/util"
	"golang.org/x/sys/unix"
)

// MountProc mounts the /proc filesystem
func MountProc() error {
	if err := util.MkdirAll("/proc", 0755); err != nil {
		return err
	}
	
	if err := util.Mount("proc", "/proc", "proc", unix.MS_NOSUID|unix.MS_NOEXEC|unix.MS_NODEV, ""); err != nil {
		// Ignore if already mounted
		util.Debug("Proc mount result:", err)
	}
	
	util.Debug("Mounted /proc")
	return nil
}

// MountSys mounts the /sys filesystem
func MountSys() error {
	if err := util.MkdirAll("/sys", 0755); err != nil {
		return err
	}
	
	if err := util.Mount("sysfs", "/sys", "sysfs", unix.MS_NOSUID|unix.MS_NOEXEC|unix.MS_NODEV, ""); err != nil {
		util.Debug("Sysfs mount result:", err)
	}
	
	util.Debug("Mounted /sys")
	return nil
}

// MountDev mounts the /dev filesystem
func MountDev() error {
	if err := util.MkdirAll("/dev", 0755); err != nil {
		return err
	}
	
	if err := util.Mount("tmpfs", "/dev", "tmpfs", unix.MS_NOSUID|unix.MS_STRICTATIME, "mode=755,size=65536k"); err != nil {
		util.Debug("Dev mount result:", err)
	}
	
	// Create /dev/pts
	if err := util.MkdirAll("/dev/pts", 0755); err == nil {
		util.Mount("devpts", "/dev/pts", "devpts", unix.MS_NOSUID|unix.MS_NOEXEC, "newinstance,ptmxmode=0666")
	}
	
	// Create /dev/shm
	if err := util.MkdirAll("/dev/shm", 01777); err == nil {
		util.Mount("tmpfs", "/dev/shm", "tmpfs", unix.MS_NOSUID|unix.MS_NODEV, "mode=1777,size=65536k")
	}
	
	// Create essential device nodes
	createDeviceNodes()
	
	util.Debug("Mounted /dev")
	return nil
}

func createDeviceNodes() {
	devices := []struct {
		path  string
		mode  uint32
		major uint32
		minor uint32
	}{
		{"/dev/null", unix.S_IFCHR | 0666, 1, 3},
		{"/dev/zero", unix.S_IFCHR | 0666, 1, 5},
		{"/dev/full", unix.S_IFCHR | 0666, 1, 7},
		{"/dev/random", unix.S_IFCHR | 0666, 1, 8},
		{"/dev/urandom", unix.S_IFCHR | 0666, 1, 9},
		{"/dev/tty", unix.S_IFCHR | 0666, 5, 0},
	}
	
	for _, dev := range devices {
		unix.Mknod(dev.path, dev.mode, int(unix.Mkdev(dev.major, dev.minor)))
	}
	
	// Create symlinks
	os.Symlink("/proc/self/fd", "/dev/fd")
	os.Symlink("/proc/self/fd/0", "/dev/stdin")
	os.Symlink("/proc/self/fd/1", "/dev/stdout")
	os.Symlink("/proc/self/fd/2", "/dev/stderr")
	os.Symlink("/dev/pts/ptmx", "/dev/ptmx")
}


