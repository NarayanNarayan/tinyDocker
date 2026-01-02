package cgroups

import (
	"fmt"
	"path/filepath"
	"strconv"
	"strings"
	
	"github.com/narayan/tinydocker/pkg/util"
)

// SetPIDsLimit sets the maximum number of PIDs
func SetPIDsLimit(name string, maxPIDs int64) error {
	if maxPIDs <= 0 {
		return nil
	}
	
	cgroupPath := filepath.Join(CgroupRoot, name)
	path := filepath.Join(cgroupPath, "pids.max")
	
	var value string
	if maxPIDs < 0 {
		value = "max"
	} else {
		value = fmt.Sprintf("%d", maxPIDs)
	}
	
	if err := util.WriteFile(path, value); err != nil {
		return err
	}
	
	util.Debugf("Set PIDs limit to %d for %s", maxPIDs, name)
	return nil
}

// GetPIDsCurrent returns the current number of PIDs
func GetPIDsCurrent(name string) (int64, error) {
	cgroupPath := filepath.Join(CgroupRoot, name)
	path := filepath.Join(cgroupPath, "pids.current")
	
	content, err := util.ReadFile(path)
	if err != nil {
		return -1, err
	}
	
	return strconv.ParseInt(strings.TrimSpace(content), 10, 64)
}

// GetPIDsLimit returns the PIDs limit
func GetPIDsLimit(name string) (int64, error) {
	cgroupPath := filepath.Join(CgroupRoot, name)
	path := filepath.Join(cgroupPath, "pids.max")
	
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

