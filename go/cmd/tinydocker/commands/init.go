package commands

import (
	"github.com/narayan/tinydocker/pkg/cgroups"
	"github.com/narayan/tinydocker/pkg/image"
	"github.com/narayan/tinydocker/pkg/network"
	"github.com/narayan/tinydocker/pkg/runtime"
	"github.com/narayan/tinydocker/pkg/storage"
	"github.com/narayan/tinydocker/pkg/util"
	"github.com/spf13/cobra"
)

var initCmd = &cobra.Command{
	Use:   "init",
	Short: "Initialize TinyDocker system",
	Long:  `Initializes the TinyDocker runtime system, creating necessary directories and networks.`,
	RunE:  initSystem,
}

func init() {
	rootCmd.AddCommand(initCmd)
}

func initSystem(cmd *cobra.Command, args []string) error {
	util.Info("Initializing TinyDocker system...")
	
	// Initialize components
	imageMgr := image.NewManager()
	if err := imageMgr.Init(); err != nil {
		return err
	}
	
	volumeMgr := storage.NewManager()
	if err := volumeMgr.Init(); err != nil {
		return err
	}
	
	runtimeMgr := runtime.NewManager()
	if err := runtimeMgr.Init(); err != nil {
		return err
	}
	
	cgroupMgr := cgroups.NewManager()
	if err := cgroupMgr.Init(); err != nil {
		return err
	}
	
	// Initialize network
	if err := network.InitDefaultBridge(); err != nil {
		util.Warn("Failed to initialize network:", err)
	}
	
	if err := network.Init(); err != nil {
		util.Warn("Failed to setup iptables:", err)
	}
	
	util.Info("TinyDocker system initialized successfully!")
	return nil
}

// ContainerInitCommand is the entry point for container initialization
func ContainerInitCommand() {
	util.Error("Container init not yet fully implemented")
	// This would call runtime.ContainerInit with proper config
}

