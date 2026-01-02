package commands

import (
	"context"
	
	"github.com/narayan/tinydocker/pkg/runtime"
	"github.com/narayan/tinydocker/pkg/util"
	"github.com/spf13/cobra"
)

var rmCmd = &cobra.Command{
	Use:   "rm [OPTIONS] CONTAINER [CONTAINER...]",
	Short: "Remove one or more containers",
	Args:  cobra.MinimumNArgs(1),
	RunE:  removeContainer,
}

var (
	rmForce bool
)

func init() {
	rmCmd.Flags().BoolVarP(&rmForce, "force", "f", false, "Force removal of running containers")
	rootCmd.AddCommand(rmCmd)
}

func removeContainer(cmd *cobra.Command, args []string) error {
	ctx := context.Background()
	mgr := runtime.NewManager()
	mgr.Init()
	
	for _, name := range args {
		util.Infof("Removing container: %s", name)
		if err := mgr.Remove(ctx, name, rmForce); err != nil {
			util.Errorf("Failed to remove %s: %v", name, err)
			continue
		}
		util.Infof("Removed: %s", name)
	}
	
	return nil
}

