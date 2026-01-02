package commands

import (
	"context"
	"fmt"
	"strings"
	"time"
	
	"github.com/narayan/tinydocker/pkg/cgroups"
	"github.com/narayan/tinydocker/pkg/runtime"
	"github.com/narayan/tinydocker/pkg/storage"
	"github.com/narayan/tinydocker/pkg/util"
	"github.com/spf13/cobra"
)

var runCmd = &cobra.Command{
	Use:   "run [OPTIONS] IMAGE [COMMAND] [ARGS...]",
	Short: "Run a container from an image",
	Long:  `Creates and starts a new container from the specified image.`,
	Args:  cobra.MinimumNArgs(1),
	RunE:  runContainer,
}

var (
	runName       string
	runHostname   string
	runDetached   bool
	runInteractive bool
	runTTY        bool
	runEnv        []string
	runMount      []string
	runCPULimit   int64
	runMemLimit   int64
	runPIDsLimit  int64
	runPublish    []string
	runWorkDir    string
)

func init() {
	runCmd.Flags().StringVar(&runName, "name", "", "Container name")
	runCmd.Flags().StringVar(&runHostname, "hostname", "", "Container hostname")
	runCmd.Flags().BoolVarP(&runDetached, "detach", "d", false, "Run in detached mode")
	runCmd.Flags().BoolVarP(&runInteractive, "interactive", "i", false, "Keep STDIN open")
	runCmd.Flags().BoolVarP(&runTTY, "tty", "t", false, "Allocate a pseudo-TTY")
	runCmd.Flags().StringSliceVarP(&runEnv, "env", "e", nil, "Set environment variables")
	runCmd.Flags().StringSliceVarP(&runMount, "mount", "m", nil, "Mount volumes (source:target[:ro])")
	runCmd.Flags().Int64Var(&runCPULimit, "cpu", 0, "CPU limit (shares)")
	runCmd.Flags().Int64Var(&runMemLimit, "memory", 0, "Memory limit (bytes)")
	runCmd.Flags().Int64Var(&runPIDsLimit, "pids", 0, "PIDs limit")
	runCmd.Flags().StringSliceVarP(&runPublish, "publish", "p", nil, "Publish ports (hostPort:containerPort/protocol)")
	runCmd.Flags().StringVarP(&runWorkDir, "workdir", "w", "/", "Working directory")
	
	rootCmd.AddCommand(runCmd)
}

func runContainer(cmd *cobra.Command, args []string) error {
	image := args[0]
	command := "/bin/sh"
	commandArgs := []string{}
	
	if len(args) > 1 {
		command = args[1]
		if len(args) > 2 {
			commandArgs = args[2:]
		}
	}
	
	// Generate container name if not specified
	if runName == "" {
		runName = fmt.Sprintf("container_%d", time.Now().Unix())
	}
	
	// Create config
	config := runtime.DefaultConfig()
	config.Name = runName
	config.Image = image
	config.Hostname = runHostname
	if config.Hostname == "" {
		config.Hostname = runName
	}
	config.Command = command
	config.Args = commandArgs
	config.Detached = runDetached
	config.Interactive = runInteractive
	config.TTY = runTTY
	config.WorkingDir = runWorkDir
	
	// Environment
	config.Env = append([]string{
		"PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin",
		"HOME=/root",
	}, runEnv...)
	
	// Cgroup limits
	if runCPULimit > 0 || runMemLimit > 0 || runPIDsLimit > 0 {
		config.CgroupLimits = &cgroups.Limits{
			CPUShares:   runCPULimit,
			MemoryLimit: runMemLimit,
			PidsMax:     runPIDsLimit,
		}
	}
	
	// Mounts
	var mountList *storage.MountSpec
	for _, mount := range runMount {
		spec := storage.ParseMountSpec(mount)
		if spec != nil {
			mountList = storage.AddMount(mountList, spec.Source, spec.Target, 
				spec.Type, spec.ReadOnly)
		}
	}
	config.Mounts = mountList
	
	// Port mappings
	for _, publish := range runPublish {
		parts := strings.Split(publish, ":")
		if len(parts) >= 2 {
			var hostPort, containerPort int
			var protocol string = "tcp"
			
			fmt.Sscanf(parts[0], "%d", &hostPort)
			
			portProto := strings.Split(parts[1], "/")
			fmt.Sscanf(portProto[0], "%d", &containerPort)
			if len(portProto) > 1 {
				protocol = portProto[1]
			}
			
			config.AddPortMapping(hostPort, containerPort, protocol)
		}
	}
	
	// Create and start container
	ctx := context.Background()
	mgr := runtime.NewManager()
	
	util.Infof("Creating container %s from image %s", runName, image)
	
	container, err := mgr.Create(ctx, config)
	if err != nil {
		return err
	}
	
	util.Infof("Starting container %s", runName)
	
	if err := container.Start(ctx); err != nil {
		return err
	}
	
	if runDetached {
		fmt.Println(container.ID)
	}
	
	return nil
}

