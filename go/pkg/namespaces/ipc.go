package namespaces

import (
	"github.com/narayan/tinydocker/pkg/util"
)

// SetupIPC sets up the IPC namespace
func SetupIPC() error {

	// IPC namespace is setup automatically by clone()
	// This provides isolated System V IPC and POSIX message queues
	util.Debug("IPC namespace initialized")
	return nil
}
