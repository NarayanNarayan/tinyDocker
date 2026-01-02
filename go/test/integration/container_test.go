// +build integration

package integration

import (
	"context"
	"fmt"
	"os"
	"strings"
	"testing"
	"time"
	
	"github.com/narayan/tinydocker/pkg/runtime"
	"github.com/stretchr/testify/assert"
	"github.com/stretchr/testify/require"
)

func TestContainerLifecycle(t *testing.T) {
	if !isRoot() {
		t.Skip("Integration tests require root")
	}
	
	ctx := context.Background()
	mgr := runtime.NewManager()
	require.NoError(t, mgr.Init())
	
	// Create container
	config := runtime.DefaultConfig()
	config.Name = "test_container"
	config.Image = "alpine"
	config.Command = "/bin/sleep"
	config.Args = []string{"10"}
	config.Detached = true
	
	container, err := mgr.Create(ctx, config)
	require.NoError(t, err)
	assert.NotNil(t, container)
	assert.Equal(t, "test_container", container.Name)
	
	// Start container
	err = container.Start(ctx)
	require.NoError(t, err)
	assert.Equal(t, runtime.StateRunning, container.State)
	assert.NotZero(t, container.PID)
	
	// Wait a bit
	time.Sleep(2 * time.Second)
	
	// Stop container
	err = container.Stop(ctx, 5*time.Second)
	require.NoError(t, err)
	
	// Remove container
	err = container.Remove(ctx, true)
	require.NoError(t, err)
}

func TestMultipleContainers(t *testing.T) {
	if !isRoot() {
		t.Skip("Integration tests require root")
	}
	
	ctx := context.Background()
	mgr := runtime.NewManager()
	require.NoError(t, mgr.Init())
	
	// Create multiple containers
	for i := 0; i < 3; i++ {
		config := runtime.DefaultConfig()
		config.Name = fmt.Sprintf("test_container_%d", i)
		config.Image = "alpine"
		config.Command = "/bin/sleep"
		config.Args = []string{"5"}
		config.Detached = true
		
		_, err := mgr.Create(ctx, config)
		require.NoError(t, err)
	}
	
	// List containers
	containers := mgr.List()
	assert.GreaterOrEqual(t, len(containers), 3)
	
	// Cleanup
	for _, container := range containers {
		if strings.HasPrefix(container.Name, "test_container_") {
			container.Remove(ctx, true)
		}
	}
}

func isRoot() bool {
	return os.Geteuid() == 0
}

