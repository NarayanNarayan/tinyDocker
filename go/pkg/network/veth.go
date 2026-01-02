package network

import (
	"fmt"
	"net"
	
	"github.com/narayan/tinydocker/pkg/util"
	"github.com/vishvananda/netlink"
)

// VethConfig holds veth pair configuration
type VethConfig struct {
	HostVeth      string
	ContainerVeth string
	ContainerIP   string
	Gateway       string
	MTU           int
}

// CreateVethPair creates a veth pair
func CreateVethPair(hostVeth, containerVeth string) error {
	veth := &netlink.Veth{
		LinkAttrs: netlink.LinkAttrs{
			Name: hostVeth,
		},
		PeerName: containerVeth,
	}
	
	if err := netlink.LinkAdd(veth); err != nil {
		return util.WrapError(err, "create_veth", hostVeth)
	}
	
	util.Debugf("Created veth pair: %s <-> %s", hostVeth, containerVeth)
	return nil
}

// DeleteVethPair deletes a veth pair
func DeleteVethPair(vethName string) error {
	link, err := netlink.LinkByName(vethName)
	if err != nil {
		return nil // Already deleted
	}
	
	if err := netlink.LinkDel(link); err != nil {
		return util.WrapError(err, "delete_veth", vethName)
	}
	
	util.Debugf("Deleted veth: %s", vethName)
	return nil
}

// MoveVethToNamespace moves a veth end to a namespace
func MoveVethToNamespace(vethName string, pid int) error {
	link, err := netlink.LinkByName(vethName)
	if err != nil {
		return util.WrapError(err, "get_veth", vethName)
	}
	
	if err := netlink.LinkSetNsPid(link, pid); err != nil {
		return util.WrapError(err, "move_to_ns", vethName)
	}
	
	util.Debugf("Moved %s to namespace of PID %d", vethName, pid)
	return nil
}

// SetupVethHost sets up the host side of veth
func SetupVethHost(vethName, bridgeName string) error {
	link, err := netlink.LinkByName(vethName)
	if err != nil {
		return util.WrapError(err, "get_veth", vethName)
	}
	
	// Bring up
	if err := netlink.LinkSetUp(link); err != nil {
		return util.WrapError(err, "bring_up_veth", vethName)
	}
	
	// Add to bridge
	if err := AddInterfaceToBridge(bridgeName, vethName); err != nil {
		return err
	}
	
	util.Debugf("Configured host veth: %s on bridge %s", vethName, bridgeName)
	return nil
}

// SetupVeth sets up a complete veth pair for a container
func SetupVeth(config *VethConfig, pid int, bridgeName string) error {
	// Create veth pair
	if err := CreateVethPair(config.HostVeth, config.ContainerVeth); err != nil {
		return err
	}
	
	// Setup host side
	if err := SetupVethHost(config.HostVeth, bridgeName); err != nil {
		DeleteVethPair(config.HostVeth)
		return err
	}
	
	// Move container side to namespace
	if err := MoveVethToNamespace(config.ContainerVeth, pid); err != nil {
		DeleteVethPair(config.HostVeth)
		return err
	}
	
	util.Infof("Veth pair setup complete for PID %d", pid)
	return nil
}

// ConfigureVethInContainer configures veth inside container namespace
// This should be called from within the container namespace
func ConfigureVethInContainer(vethName, ipAddr, gateway string) error {
	// Rename to eth0
	link, err := netlink.LinkByName(vethName)
	if err != nil {
		return util.WrapError(err, "get_veth", vethName)
	}
	
	if err := netlink.LinkSetName(link, "eth0"); err != nil {
		util.Warn("Failed to rename to eth0:", err)
	}
	
	// Get link again with new name
	link, _ = netlink.LinkByName("eth0")
	
	// Set IP address
	addr, err := netlink.ParseAddr(ipAddr + "/16")
	if err != nil {
		return util.WrapError(err, "parse_addr", ipAddr)
	}
	
	if err := netlink.AddrAdd(link, addr); err != nil {
		return util.WrapError(err, "add_addr", ipAddr)
	}
	
	// Bring up
	if err := netlink.LinkSetUp(link); err != nil {
		return util.WrapError(err, "bring_up", "eth0")
	}
	
	// Add default route
	gw := net.ParseIP(gateway)
	route := &netlink.Route{
		Scope: netlink.SCOPE_UNIVERSE,
		Gw:    gw,
	}
	
	if err := netlink.RouteAdd(route); err != nil {
		util.Warn("Failed to add default route:", err)
	}
	
	util.Debugf("Configured container network: %s via %s", ipAddr, gateway)
	return nil
}

// GenerateVethName generates a unique veth name
func GenerateVethName(pid int) (string, string) {
	return fmt.Sprintf("veth%d", pid), fmt.Sprintf("veth%dc", pid)
}

