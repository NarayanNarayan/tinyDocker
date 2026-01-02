package commands

import (
	"context"
	"os"
	"os/signal"
	"syscall"
	
	"github.com/narayan/tinydocker/pkg/api"
	"github.com/narayan/tinydocker/pkg/runtime"
	"github.com/narayan/tinydocker/pkg/util"
	"github.com/spf13/cobra"
)

var daemonCmd = &cobra.Command{
	Use:   "daemon",
	Short: "Run TinyDocker daemon with API server",
	Long:  `Starts the TinyDocker daemon with REST API server.`,
	RunE:  runDaemon,
}

var (
	daemonAddr string
)

func init() {
	daemonCmd.Flags().StringVar(&daemonAddr, "listen", "127.0.0.1:8080", "API server address")
	rootCmd.AddCommand(daemonCmd)
}

func runDaemon(cmd *cobra.Command, args []string) error {
	util.Info("Starting TinyDocker daemon...")
	
	// Initialize system
	if err := initSystem(cmd, args); err != nil {
		return err
	}
	
	// Create runtime manager
	mgr := runtime.NewManager()
	if err := mgr.Init(); err != nil {
		return err
	}
	
	// Create API server
	server := api.NewServer(daemonAddr, mgr)
	
	// Start server in goroutine
	go func() {
		if err := server.Start(); err != nil {
			util.Errorf("API server error: %v", err)
		}
	}()
	
	util.Info("TinyDocker daemon started successfully")
	
	// Wait for interrupt
	sigCh := make(chan os.Signal, 1)
	signal.Notify(sigCh, os.Interrupt, syscall.SIGTERM)
	
	<-sigCh
	
	util.Info("Shutting down...")
	
	// Graceful shutdown
	ctx := context.Background()
	server.Shutdown(ctx)
	mgr.Cleanup(ctx)
	
	util.Info("Daemon stopped")
	return nil
}

