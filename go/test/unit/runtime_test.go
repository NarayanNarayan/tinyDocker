package unit

import (
	"testing"
	
	"github.com/narayan/tinydocker/pkg/runtime"
	"github.com/stretchr/testify/assert"
)

func TestDefaultConfig(t *testing.T) {
	config := runtime.DefaultConfig()
	
	assert.NotNil(t, config)
	assert.NotNil(t, config.Namespaces)
	assert.NotNil(t, config.CgroupLimits)
	assert.True(t, config.NetworkEnabled)
	assert.Equal(t, "/", config.WorkingDir)
}

func TestAddEnv(t *testing.T) {
	config := runtime.DefaultConfig()
	config.AddEnv("KEY", "VALUE")
	
	assert.Contains(t, config.Env, "KEY=VALUE")
}

func TestAddPortMapping(t *testing.T) {
	config := runtime.DefaultConfig()
	config.AddPortMapping(8080, 80, "tcp")
	
	assert.Len(t, config.PortMappings, 1)
	assert.Equal(t, 8080, config.PortMappings[0].HostPort)
	assert.Equal(t, 80, config.PortMappings[0].ContainerPort)
	assert.Equal(t, "tcp", config.PortMappings[0].Protocol)
}

func TestStateTransitions(t *testing.T) {
	states := []runtime.State{
		runtime.StateCreated,
		runtime.StateRunning,
		runtime.StateStopped,
		runtime.StateExited,
	}
	
	for _, state := range states {
		assert.NotEmpty(t, string(state))
	}
}

