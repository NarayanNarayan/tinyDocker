package namespaces

import (
	"fmt"
	"os"
	"path/filepath"
	
	"github.com/narayan/tinydocker/pkg/util"
)

// SetupUser sets up the user namespace with UID/GID mappings
func SetupUser(mappings *Config) error {
	pid := os.Getpid()
	
	// Write UID mappings
	if len(mappings.UIDMappings) > 0 {
		if err := writeIDMapping(pid, "uid_map", mappings.UIDMappings); err != nil {
			return err
		}
	}
	
	// Deny setgroups (required before writing gid_map)
	setgroupsPath := filepath.Join("/proc", fmt.Sprintf("%d", pid), "setgroups")
	util.WriteFile(setgroupsPath, "deny")
	
	// Write GID mappings
	if len(mappings.GIDMappings) > 0 {
		if err := writeIDMapping(pid, "gid_map", mappings.GIDMappings); err != nil {
			return err
		}
	}
	
	util.Debug("User namespace initialized")
	return nil
}

// SetupUserMapping sets up user namespace mappings for a specific PID
func SetupUserMapping(pid, uid, gid int) error {
	// Simple 1:1 mapping
	uidMapping := []IDMapping{{ContainerID: 0, HostID: uid, Size: 1}}
	gidMapping := []IDMapping{{ContainerID: 0, HostID: gid, Size: 1}}
	
	// Write UID map
	if err := writeIDMapping(pid, "uid_map", uidMapping); err != nil {
		return err
	}
	
	// Deny setgroups
	setgroupsPath := filepath.Join("/proc", fmt.Sprintf("%d", pid), "setgroups")
	util.WriteFile(setgroupsPath, "deny")
	
	// Write GID map
	if err := writeIDMapping(pid, "gid_map", gidMapping); err != nil {
		return err
	}
	
	util.Debugf("User mapping set for PID %d: uid=%d gid=%d", pid, uid, gid)
	return nil
}

func writeIDMapping(pid int, mapType string, mappings []IDMapping) error {
	mapPath := filepath.Join("/proc", fmt.Sprintf("%d", pid), mapType)
	
	var content string
	for _, m := range mappings {
		content += fmt.Sprintf("%d %d %d\n", m.ContainerID, m.HostID, m.Size)
	}
	
	if err := util.WriteFile(mapPath, content); err != nil {
		return util.WrapError(err, "write_id_mapping", mapType)
	}
	
	return nil
}
