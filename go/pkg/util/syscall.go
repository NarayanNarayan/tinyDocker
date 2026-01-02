package util

import (
	"golang.org/x/sys/unix"
)

// Unshare calls the unshare(2) syscall with the given flags
func Unshare(flags uintptr) error {
	return unix.Unshare(int(flags))
}

// SetHostname calls the sethostname(2) syscall
func SetHostname(hostname string) error {
	return unix.Sethostname([]byte(hostname))
}

// Mount calls the mount(2) syscall
func Mount(source string, target string, fstype string, flags uintptr, data string) error {
	return unix.Mount(source, target, fstype, flags, data)
}

// Unmount calls the umount(2) syscall
func Unmount(target string, flags int) error {
	return unix.Unmount(target, flags)
}

// PivotRoot calls the pivot_root(2) syscall
func PivotRoot(newRoot, putOld string) error {
	return unix.PivotRoot(newRoot, putOld)
}

// Chroot calls the chroot(2) syscall
func Chroot(path string) error {
	return unix.Chroot(path)
}

// Setgroups calls the setgroups(2) syscall
func Setgroups(gids []int) error {
	return unix.Setgroups(gids)
}

// Setresuid calls the setresuid(2) syscall
func Setresuid(ruid, euid, suid int) error {
	return unix.Setresuid(ruid, euid, suid)
}

// Setresgid calls the setresgid(2) syscall
func Setresgid(rgid, egid, sgid int) error {
	return unix.Setresgid(rgid, egid, sgid)
}

// Clone calls the clone(2) syscall
func Clone(flags int) (int, error) {
	pid, _, errno := unix.RawSyscall(unix.SYS_CLONE, uintptr(flags), 0, 0)
	if errno != 0 {
		return 0, errno
	}
	return int(pid), nil
}

// Setns calls the setns(2) syscall
func Setns(fd int, nstype int) error {
	return unix.Setns(fd, nstype)
}

// Unshare calls unshare(2) with specific flags
func UnshareNamespace(flags int) error {
	return unix.Unshare(flags)
}
