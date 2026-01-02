// +build integration

package integration

import (
	"os"
	"testing"
	
	"github.com/narayan/tinydocker/pkg/network"
	"github.com/stretchr/testify/assert"
	"github.com/stretchr/testify/require"
)

func TestBridgeCreation(t *testing.T) {
	if !isRoot() {
		t.Skip("Integration tests require root")
	}
	
	bridgeName := "test_br0"
	
	// Create bridge
	err := network.CreateBridge(bridgeName)
	require.NoError(t, err)
	
	// Set IP
	err = network.SetBridgeIP(bridgeName, "10.0.0.1/24")
	require.NoError(t, err)
	
	// Bring up
	err = network.BringBridgeUp(bridgeName)
	require.NoError(t, err)
	
	// Cleanup
	network.DeleteBridge(bridgeName)
}

func TestVethPair(t *testing.T) {
	if !isRoot() {
		t.Skip("Integration tests require root")
	}
	
	hostVeth := "veth_test0"
	contVeth := "veth_test1"
	
	// Create veth pair
	err := network.CreateVethPair(hostVeth, contVeth)
	require.NoError(t, err)
	
	// Cleanup
	network.DeleteVethPair(hostVeth)
}

