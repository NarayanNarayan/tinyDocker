package cgroups

import (
	"fmt"
	"path/filepath"
	"strconv"
	"strings"
	
	"github.com/narayan/tinydocker/pkg/util"
)

// SetCPULimits sets CPU limits for a cgroup
func SetCPULimits(name string, limits *Limits) error {
	cgroupPath := filepath.Join(CgroupRoot, name)
	
	if limits.CPUShares > 0 {
		if err := SetCPUWeight(cgroupPath, limits.CPUShares); err != nil {
			return err
		}
	}
	
	if limits.CPUQuota > 0 || limits.CPUPeriod > 0 {
		quota := limits.CPUQuota
		period := limits.CPUPeriod
		if period <= 0 {
			period = 100000 // Default 100ms
		}
		if err := SetCPUQuota(cgroupPath, quota, period); err != nil {
			return err
		}
	}
	
	if limits.CPUSetCPUs != "" {
		if err := SetCPUSet(cgroupPath, limits.CPUSetCPUs); err != nil {
			return err
		}
	}
	
	return nil
}

// SetCPUWeight sets the CPU weight (cgroup v2 equivalent of shares)
func SetCPUWeight(cgroupPath string, shares int64) error {
	// Convert shares (2-262144) to weight (1-10000)
	weight := (shares * 10000) / 262144
	if weight < 1 {
		weight = 1
	}
	if weight > 10000 {
		weight = 10000
	}
	
	path := filepath.Join(cgroupPath, "cpu.weight")
	value := fmt.Sprintf("%d", weight)
	
	if err := util.WriteFile(path, value); err != nil {
		return err
	}
	
	util.Debugf("Set CPU weight to %d for %s", weight, cgroupPath)
	return nil
}

// SetCPUQuota sets the CPU quota and period
func SetCPUQuota(cgroupPath string, quota, period int64) error {
	path := filepath.Join(cgroupPath, "cpu.max")
	
	var value string
	if quota < 0 {
		value = fmt.Sprintf("max %d", period)
	} else {
		value = fmt.Sprintf("%d %d", quota, period)
	}
	
	if err := util.WriteFile(path, value); err != nil {
		return err
	}
	
	util.Debugf("Set CPU quota %d/%d for %s", quota, period, cgroupPath)
	return nil
}

// SetCPUSet sets which CPUs can be used
func SetCPUSet(cgroupPath, cpuset string) error {
	path := filepath.Join(cgroupPath, "cpuset.cpus")
	
	if err := util.WriteFile(path, cpuset); err != nil {
		return err
	}
	
	util.Debugf("Set CPU set to %s for %s", cpuset, cgroupPath)
	return nil
}

// GetCPUUsage returns CPU usage in microseconds
func GetCPUUsage(name string) (int64, error) {
	cgroupPath := filepath.Join(CgroupRoot, name)
	path := filepath.Join(cgroupPath, "cpu.stat")
	
	content, err := util.ReadFile(path)
	if err != nil {
		return -1, err
	}
	
	// Parse usage_usec from cpu.stat
	lines := strings.Split(content, "\n")
	for _, line := range lines {
		if strings.HasPrefix(line, "usage_usec") {
			parts := strings.Fields(line)
			if len(parts) >= 2 {
				return strconv.ParseInt(parts[1], 10, 64)
			}
		}
	}
	
	return -1, fmt.Errorf("usage_usec not found")
}

