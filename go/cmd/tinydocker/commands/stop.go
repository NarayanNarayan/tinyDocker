package commands

import (
	"context"
	
	"github.com/narayan/tinydocker/pkg/runtime"
	"github.com/narayan/tinydocker/pkg/util"
	"github.com/spf13/cobra"
)

var stopCmd = &cobra.Command{
	Use:   "stop CONTAINER [CONTAINER...]",
	Short: "Stop one or more running containers",
	Args:  cobra.MinimumNArgs(1),
	RunE:  stopContainer,
}

func init() {
	rootCmd.AddCommand(stopCmd)
}

func stopContainer(cmd *cobra.Command, args []string) error {
	ctx := context.Background()
	mgr := runtime.NewManager()
	mgr.Init()
	
	for _, name := range args {
		util.Infof("Stopping container: %s", name)
		if err := mgr.Stop(ctx, name); err != nil {
			util.Errorf("Failed to stop %s: %v", name, err)
			continue
		}
		util.Infof("Stopped: %s", name)
	}
	
	return nil
}

