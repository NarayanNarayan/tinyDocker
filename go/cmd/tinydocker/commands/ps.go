package commands

import (
	"fmt"
	"strings"
	
	"github.com/narayan/tinydocker/pkg/runtime"
	"github.com/spf13/cobra"
)

var psCmd = &cobra.Command{
	Use:   "ps",
	Short: "List containers",
	Long:  `Lists all containers managed by TinyDocker.`,
	RunE:  listContainers,
}

var (
	psAll bool
)

func init() {
	psCmd.Flags().BoolVarP(&psAll, "all", "a", false, "Show all containers (default shows just running)")
	rootCmd.AddCommand(psCmd)
}

func listContainers(cmd *cobra.Command, args []string) error {
	mgr := runtime.NewManager()
	mgr.Init()
	
	containers := mgr.List()
	
	// Print header
	fmt.Printf("%-12s %-20s %-15s %-10s %-15s %-15s\n",
		"ID", "NAME", "IMAGE", "STATE", "IP", "CREATED")
	fmt.Println(strings.Repeat("-", 90))
	
	// Print containers
	for _, container := range containers {
		// Filter by state if not showing all
		if !psAll && container.State != runtime.StateRunning {
			continue
		}
		
		fmt.Printf("%-12s %-20s %-15s %-10s %-15s %-15s\n",
			container.ID,
			container.Name,
			container.Image,
			container.State,
			container.IPAddress,
			container.Created.Format("2006-01-02 15:04"),
		)
	}
	
	return nil
}

