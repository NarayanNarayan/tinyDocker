package commands

import (
	"context"
	
	"github.com/narayan/tinydocker/pkg/image"
	"github.com/narayan/tinydocker/pkg/util"
	"github.com/spf13/cobra"
)

var pullCmd = &cobra.Command{
	Use:   "pull IMAGE [NAME]",
	Short: "Pull or import an image",
	Long:  `Pulls an image from a URL or imports from a local tar file.`,
	Args:  cobra.MinimumNArgs(1),
	RunE:  pullImage,
}

func init() {
	rootCmd.AddCommand(pullCmd)
}

func pullImage(cmd *cobra.Command, args []string) error {
	imageRef := args[0]
	name := imageRef
	
	if len(args) > 1 {
		name = args[1]
	}
	
	ctx := context.Background()
	
	util.Infof("Pulling image: %s as %s", imageRef, name)
	
	if err := image.Pull(ctx, imageRef, name); err != nil {
		return err
	}
	
	util.Infof("Successfully imported image: %s", name)
	return nil
}

