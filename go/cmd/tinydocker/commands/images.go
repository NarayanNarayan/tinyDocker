package commands

import (
	"fmt"
	"strings"
	
	"github.com/narayan/tinydocker/pkg/image"
	"github.com/spf13/cobra"
)

var imagesCmd = &cobra.Command{
	Use:   "images",
	Short: "List images",
	Long:  `Lists all images managed by TinyDocker.`,
	RunE:  listImages,
}

func init() {
	rootCmd.AddCommand(imagesCmd)
}

func listImages(cmd *cobra.Command, args []string) error {
	mgr := image.NewManager()
	mgr.Init()
	
	images, err := mgr.List()
	if err != nil {
		return err
	}
	
	// Print header
	fmt.Printf("%-20s %-15s %-15s %-10s\n",
		"NAME", "ID", "CREATED", "SIZE")
	fmt.Println(strings.Repeat("-", 65))
	
	// Print images
	for _, img := range images {
		sizeKB := img.Size / 1024
		sizeStr := fmt.Sprintf("%d KB", sizeKB)
		if sizeKB > 1024 {
			sizeMB := sizeKB / 1024
			sizeStr = fmt.Sprintf("%d MB", sizeMB)
		}
		
		fmt.Printf("%-20s %-15s %-15s %-10s\n",
			img.Name,
			img.ID[:12],
			img.Created.Format("2006-01-02"),
			sizeStr,
		)
	}
	
	return nil
}

