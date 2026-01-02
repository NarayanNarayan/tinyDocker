// +build integration

package integration

import (
	"os"
)

// isRoot checks if the current user is root
func isRoot() bool {
	return os.Geteuid() == 0
}


