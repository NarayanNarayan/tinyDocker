package runtime

import (
	"os"
	"path/filepath"
	"syscall"
	
	"github.com/narayan/tinydocker/pkg/namespaces"
	"github.com/narayan/tinydocker/pkg/network"
	"github.com/narayan/tinydocker/pkg/util"
	"golang.org/x/sys/unix"
)

// ContainerInit is the entry point for the containerized process
// This runs inside the new namespace
func ContainerInit(config *Config, rootfs string) error {
	util.Info("Container init started")
	
	// Setup mount namespace
	if config.Namespaces.Mount {
		if err := setupMountNamespace(rootfs); err != nil {
			return err
		}
	}
	
	// Setup UTS namespace
	if config.Namespaces.UTS && config.Hostname != "" {
		if err := util.SetHostname(config.Hostname); err != nil {
			util.Warn("Failed to set hostname:", err)
		}
	}
	
	// Setup network namespace
	if config.NetworkEnabled && config.Namespaces.Network {
		if err := setupNetworkNamespace(config); err != nil {
			util.Warn("Failed to setup network namespace:", err)
		}
	}
	
	// Setup user namespace
	if config.Namespaces.User {
		if err := namespaces.SetupUserMapping(os.Getpid(), config.UID, config.GID); err != nil {
			util.Warn("Failed to setup user mapping:", err)
		}
	}
	
	// Setup working directory
	if config.WorkingDir != "" {
		if err := os.Chdir(config.WorkingDir); err != nil {
			util.Warn("Failed to change directory:", err)
		}
	}
	
	// Execute command
	args := []string{config.Command}
	if len(config.Args) > 0 {
		args = append(args, config.Args...)
	}
	
	util.Infof("Executing: %v", args)
	
	// Exec into the command
	if err := syscall.Exec(config.Command, args, config.Env); err != nil {
		return util.WrapError(err, "exec", config.Command)
	}
	
	return nil
}

func setupMountNamespace(rootfs string) error {
	// Ensure private mount propagation
	if err := util.Mount("", "/", "", unix.MS_PRIVATE|unix.MS_REC, ""); err != nil {
		return err
	}
	
	// Create directories needed for pivot_root
	oldRoot := filepath.Join(rootfs, ".pivot_root")
	if err := util.MkdirAll(oldRoot, 0755); err != nil {
		return err
	}
	
	// Pivot root
	if err := util.PivotRoot(rootfs, oldRoot); err != nil {
		util.Warn("pivot_root failed, falling back to chroot:", err)
		if err := util.Chroot(rootfs); err != nil {
			return err
		}
		if err := os.Chdir("/"); err != nil {
			return err
		}
	} else {
		// Change to new root
		if err := os.Chdir("/"); err != nil {
			return err
		}
		
		// Unmount old root
		oldRoot = "/.pivot_root"
		if err := util.Unmount(oldRoot, unix.MNT_DETACH); err != nil {
			util.Warn("Failed to unmount old root:", err)
		}
		os.RemoveAll(oldRoot)
	}
	
	// Mount essential filesystems
	namespaces.MountProc()
	namespaces.MountSys()
	namespaces.MountDev()
	
	util.Debug("Mount namespace setup complete")
	return nil
}

func setupNetworkNamespace(config *Config) error {
	// Setup loopback
	namespaces.SetupLoopback()
	
	// Find container veth (it was moved here by the host)
	_, contVeth := network.GenerateVethName(os.Getpid())
	
	// Configure it
	if err := network.ConfigureVethInContainer(contVeth, config.IPAddress, config.Gateway); err != nil {
		return err
	}
	
	util.Debug("Network namespace setup complete")
	return nil
}

