package main

import (
	"fmt"
	"os"
	
	"github.com/narayan/tinydocker/cmd/tinydocker/commands"
	"github.com/narayan/tinydocker/pkg/util"
	"github.com/sirupsen/logrus"
)

func main() {
	// Check if this is container-init
	if len(os.Args) > 1 && os.Args[1] == "container-init" {
		// This is the container init process
		commands.ContainerInitCommand()
		return
	}
	
	// Initialize logging
	util.SetLogLevel(logrus.InfoLevel)
	
	// Execute CLI
	if err := commands.Execute(); err != nil {
		fmt.Fprintf(os.Stderr, "Error: %v\n", err)
		os.Exit(1)
	}
}

