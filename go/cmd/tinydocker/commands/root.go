package commands

import (
	"github.com/narayan/tinydocker/pkg/util"
	"github.com/sirupsen/logrus"
	"github.com/spf13/cobra"
)

var (
	verbose bool
	debug   bool
)

var rootCmd = &cobra.Command{
	Use:   "tinydocker",
	Short: "TinyDocker - A lightweight container runtime",
	Long: `TinyDocker is a lightweight container runtime built with Go,
demonstrating Linux namespaces, cgroups, and container orchestration.`,
	PersistentPreRun: func(cmd *cobra.Command, args []string) {
		if debug {
			util.SetLogLevel(logrus.DebugLevel)
		} else if verbose {
			util.SetLogLevel(logrus.InfoLevel)
		}
	},
}

func init() {
	rootCmd.PersistentFlags().BoolVarP(&verbose, "verbose", "v", false, "Verbose output")
	rootCmd.PersistentFlags().BoolVarP(&debug, "debug", "d", false, "Debug output")
}

// Execute runs the CLI
func Execute() error {
	return rootCmd.Execute()
}

