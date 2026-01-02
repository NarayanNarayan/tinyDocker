package cgroups

import (
	"fmt"
	"path/filepath"
	"strconv"
	"strings"
	
	"github.com/narayan/tinydocker/pkg/util"
)

// SetMemoryLimits sets memory limits for a cgroup
func SetMemoryLimits(name string, limits *Limits) error {
	cgroupPath := filepath.Join(CgroupRoot, name)
	
	if limits.MemoryLimit > 0 {
		if err := SetMemoryLimit(cgroupPath, limits.MemoryLimit); err != nil {
			return err
		}
	}
	
	if limits.MemorySoftLimit > 0 {
		if err := SetMemorySoftLimit(cgroupPath, limits.MemorySoftLimit); err != nil {
			return err
		}
	}
	
	if limits.MemorySwapLimit > 0 {
		if err := SetMemorySwapLimit(cgroupPath, limits.MemorySwapLimit); err != nil {
			return err
		}
	}
	
	if limits.OOMKillDisable {
		if err := SetOOMControl(cgroupPath, true); err != nil {
			return err
		}
	}
	
	return nil
}

// SetMemoryLimit sets the hard memory limit
func SetMemoryLimit(cgroupPath string, limit int64) error {
	path := filepath.Join(cgroupPath, "memory.max")
	
	var value string
	if limit < 0 {
		value = "max"
	} else {
		value = fmt.Sprintf("%d", limit)
	}
	
	if err := util.WriteFile(path, value); err != nil {
		return err
	}
	
	util.Debugf("Set memory limit to %d for %s", limit, cgroupPath)
	return nil
}

// SetMemorySoftLimit sets the soft memory limit (high water mark)
func SetMemorySoftLimit(cgroupPath string, limit int64) error {
	path := filepath.Join(cgroupPath, "memory.high")
	
	var value string
	if limit < 0 {
		value = "max"
	} else {
		value = fmt.Sprintf("%d", limit)
	}
	
	if err := util.WriteFile(path, value); err != nil {
		return err
	}
	
	util.Debugf("Set memory soft limit to %d for %s", limit, cgroupPath)
	return nil
}

// SetMemorySwapLimit sets the swap limit
func SetMemorySwapLimit(cgroupPath string, limit int64) error {
	path := filepath.Join(cgroupPath, "memory.swap.max")
	
	var value string
	if limit < 0 {
		value = "max"
	} else {
		value = fmt.Sprintf("%d", limit)
	}
	
	if err := util.WriteFile(path, value); err != nil {
		return err
	}
	
	util.Debugf("Set swap limit to %d for %s", limit, cgroupPath)
	return nil
}

// SetOOMControl sets OOM control
func SetOOMControl(cgroupPath string, disable bool) error {
	path := filepath.Join(cgroupPath, "memory.oom.group")
	
	value := "0"
	if disable {
		value = "1"
	}
	
	if err := util.WriteFile(path, value); err != nil {
		util.Warn("Failed to set OOM control:", err)
		return err
	}
	
	util.Debugf("Set OOM control to %s for %s", value, cgroupPath)
	return nil
}

// GetMemoryUsage returns current memory usage
func GetMemoryUsage(name string) (int64, error) {
	cgroupPath := filepath.Join(CgroupRoot, name)
	path := filepath.Join(cgroupPath, "memory.current")
	
	content, err := util.ReadFile(path)
	if err != nil {
		return -1, err
	}
	
	return strconv.ParseInt(strings.TrimSpace(content), 10, 64)
}

// GetMemoryLimit returns the memory limit
func GetMemoryLimit(name string) (int64, error) {
	cgroupPath := filepath.Join(CgroupRoot, name)
	path := filepath.Join(cgroupPath, "memory.max")
	
	content, err := util.ReadFile(path)
	if err != nil {
		return -1, err
	}
	
	content = strings.TrimSpace(content)
	if content == "max" {
		return -1, nil // No limit
	}
	
	return strconv.ParseInt(content, 10, 64)
}

