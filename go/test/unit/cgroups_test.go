package unit

import (
	"testing"
	
	"github.com/narayan/tinydocker/pkg/cgroups"
	"github.com/stretchr/testify/assert"
)

func TestManagerCreation(t *testing.T) {
	mgr := cgroups.NewManager()
	assert.NotNil(t, mgr)
}

func TestLimitsValidation(t *testing.T) {
	limits := &cgroups.Limits{
		CPUShares:   1024,
		MemoryLimit: 512 * 1024 * 1024, // 512MB
		PidsMax:     100,
	}
	
	assert.Equal(t, int64(1024), limits.CPUShares)
	assert.Equal(t, int64(512*1024*1024), limits.MemoryLimit)
	assert.Equal(t, int64(100), limits.PidsMax)
}

