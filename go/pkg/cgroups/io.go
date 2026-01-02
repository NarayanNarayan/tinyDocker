package cgroups

import (
	"fmt"
	"path/filepath"
	
	"github.com/narayan/tinydocker/pkg/util"
)

// SetIOLimits sets I/O limits for a cgroup
func SetIOLimits(name string, limits *Limits) error {
	cgroupPath := filepath.Join(CgroupRoot, name)
	
	if limits.IOWeight > 0 {
		if err := SetIOWeight(cgroupPath, limits.IOWeight); err != nil {
			return err
		}
	}
	
	// Note: Bandwidth/IOPS limits require device major:minor
	// This is a simplified implementation
	
	return nil
}

// SetIOWeight sets the I/O weight
func SetIOWeight(cgroupPath string, weight int64) error {
	// Weight range: 1-10000
	if weight < 1 {
		weight = 1
	}
	if weight > 10000 {
		weight = 10000
	}
	
	path := filepath.Join(cgroupPath, "io.weight")
	value := fmt.Sprintf("%d", weight)
	
	if err := util.WriteFile(path, value); err != nil {
		return err
	}
	
	util.Debugf("Set I/O weight to %d for %s", weight, cgroupPath)
	return nil
}

// SetIOBandwidth sets I/O bandwidth limits
func SetIOBandwidth(cgroupPath, device string, readBPS, writeBPS int64) error {
	path := filepath.Join(cgroupPath, "io.max")
	value := fmt.Sprintf("%s rbps=%d wbps=%d", device, readBPS, writeBPS)
	
	if err := util.WriteFile(path, value); err != nil {
		return err
	}
	
	util.Debugf("Set I/O bandwidth for %s: read=%d write=%d", cgroupPath, readBPS, writeBPS)
	return nil
}

// SetIOIOPS sets I/O IOPS limits
func SetIOIOPS(cgroupPath, device string, readIOPS, writeIOPS int64) error {
	path := filepath.Join(cgroupPath, "io.max")
	value := fmt.Sprintf("%s riops=%d wiops=%d", device, readIOPS, writeIOPS)
	
	if err := util.WriteFile(path, value); err != nil {
		return err
	}
	
	util.Debugf("Set I/O IOPS for %s: read=%d write=%d", cgroupPath, readIOPS, writeIOPS)
	return nil
}

