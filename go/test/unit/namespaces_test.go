package unit

import (
	"testing"
	
	"github.com/narayan/tinydocker/pkg/namespaces"
	"github.com/stretchr/testify/assert"
)

func TestDefaultConfig(t *testing.T) {
	config := namespaces.DefaultConfig()
	
	assert.NotNil(t, config)
	assert.True(t, config.PID)
	assert.True(t, config.Mount)
	assert.True(t, config.Network)
	assert.True(t, config.UTS)
	assert.True(t, config.IPC)
}

func TestGetCloneFlags(t *testing.T) {
	config := namespaces.DefaultConfig()
	flags := config.GetCloneFlags()
	
	assert.NotZero(t, flags)
}

func TestConfigString(t *testing.T) {
	config := namespaces.DefaultConfig()
	str := config.String()
	
	assert.Contains(t, str, "PID")
	assert.Contains(t, str, "Mount")
	assert.Contains(t, str, "Network")
}

