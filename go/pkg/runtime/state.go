package runtime

import (
	"encoding/json"
	"path/filepath"
	"time"
	
	"github.com/narayan/tinydocker/pkg/util"
)

// State represents container state
type State string

const (
	// StateCreated means container is created but not started
	StateCreated State = "created"
	// StateRunning means container is running
	StateRunning State = "running"
	// StatePaused means container is paused
	StatePaused State = "paused"
	// StateStopped means container is stopped
	StateStopped State = "stopped"
	// StateExited means container has exited
	StateExited State = "exited"
)

// ContainerState holds the persisted state of a container
type ContainerState struct {
	Name      string    `json:"name"`
	ID        string    `json:"id"`
	Image     string    `json:"image"`
	PID       int       `json:"pid"`
	State     State     `json:"state"`
	Created   time.Time `json:"created"`
	Started   time.Time `json:"started"`
	ExitCode  int       `json:"exit_code"`
	RootFS    string    `json:"rootfs"`
	IPAddress string    `json:"ip_address"`
}

// SaveState saves container state to disk
func SaveState(containerName string, state *ContainerState) error {
	statePath := filepath.Join("/var/lib/tinydocker/containers", containerName, "state.json")
	
	data, err := json.MarshalIndent(state, "", "  ")
	if err != nil {
		return util.WrapError(err, "marshal_state", containerName)
	}
	
	return util.WriteFile(statePath, string(data))
}

// LoadState loads container state from disk
func LoadState(containerName string) (*ContainerState, error) {
	statePath := filepath.Join("/var/lib/tinydocker/containers", containerName, "state.json")
	
	data, err := util.ReadFile(statePath)
	if err != nil {
		return nil, err
	}
	
	var state ContainerState
	if err := json.Unmarshal([]byte(data), &state); err != nil {
		return nil, util.WrapError(err, "unmarshal_state", containerName)
	}
	
	return &state, nil
}

