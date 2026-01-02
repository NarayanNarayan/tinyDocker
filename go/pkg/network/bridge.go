package network

import (
	"net"
	
	"github.com/narayan/tinydocker/pkg/util"
	"github.com/vishvananda/netlink"
)

const (
	// DefaultBridgeName is the default bridge name
	DefaultBridgeName = "tinydocker0"
	// DefaultBridgeIP is the default bridge IP
	DefaultBridgeIP = "172.17.0.1/16"
)

// CreateBridge creates a bridge network
func CreateBridge(name string) error {
	// Check if bridge already exists
	if _, err := netlink.LinkByName(name); err == nil {
		util.Debugf("Bridge %s already exists", name)
		return nil
	}
	
	// Create bridge
	bridge := &netlink.Bridge{
		LinkAttrs: netlink.LinkAttrs{
			Name: name,
		},
	}
	
	if err := netlink.LinkAdd(bridge); err != nil {
		return util.WrapError(err, "create_bridge", name)
	}
	
	util.Infof("Created bridge: %s", name)
	return nil
}

// DeleteBridge deletes a bridge network
func DeleteBridge(name string) error {
	link, err := netlink.LinkByName(name)
	if err != nil {
		return nil // Already deleted
	}
	
	// Bring down
	netlink.LinkSetDown(link)
	
	// Delete
	if err := netlink.LinkDel(link); err != nil {
		return util.WrapError(err, "delete_bridge", name)
	}
	
	util.Infof("Deleted bridge: %s", name)
	return nil
}

// SetBridgeIP sets the IP address on a bridge
func SetBridgeIP(name, ipAddr string) error {
	link, err := netlink.LinkByName(name)
	if err != nil {
		return util.WrapError(err, "get_bridge", name)
	}
	
	addr, err := netlink.ParseAddr(ipAddr)
	if err != nil {
		return util.WrapError(err, "parse_ip", ipAddr)
	}
	
	if err := netlink.AddrAdd(link, addr); err != nil {
		// Ignore if address already exists
		if err.Error() != "file exists" {
			return util.WrapError(err, "add_addr", name)
		}
	}
	
	util.Debugf("Set IP %s on bridge %s", ipAddr, name)
	return nil
}

// BringBridgeUp brings a bridge interface up
func BringBridgeUp(name string) error {
	link, err := netlink.LinkByName(name)
	if err != nil {
		return util.WrapError(err, "get_bridge", name)
	}
	
	if err := netlink.LinkSetUp(link); err != nil {
		return util.WrapError(err, "bring_up_bridge", name)
	}
	
	util.Debugf("Brought up bridge: %s", name)
	return nil
}

// AddInterfaceToBridge adds an interface to a bridge
func AddInterfaceToBridge(bridgeName, ifName string) error {
	bridge, err := netlink.LinkByName(bridgeName)
	if err != nil {
		return util.WrapError(err, "get_bridge", bridgeName)
	}
	
	iface, err := netlink.LinkByName(ifName)
	if err != nil {
		return util.WrapError(err, "get_interface", ifName)
	}
	
	if err := netlink.LinkSetMaster(iface, bridge.(*netlink.Bridge)); err != nil {
		return util.WrapError(err, "add_to_bridge", ifName)
	}
	
	util.Debugf("Added %s to bridge %s", ifName, bridgeName)
	return nil
}

// InitDefaultBridge initializes the default bridge
func InitDefaultBridge() error {
	if err := CreateBridge(DefaultBridgeName); err != nil {
		return err
	}
	
	if err := SetBridgeIP(DefaultBridgeName, DefaultBridgeIP); err != nil {
		return err
	}
	
	if err := BringBridgeUp(DefaultBridgeName); err != nil {
		return err
	}
	
	util.Info("Initialized default bridge network")
	return nil
}

// AllocateIP allocates an IP address from the bridge subnet
func AllocateIP(bridgeName string) (string, error) {
	// Simple IP allocation - just increment from .2
	// In production, this should use proper IPAM
	_, subnet, err := net.ParseCIDR(DefaultBridgeIP)
	if err != nil {
		return "", err
	}
	
	// Get base IP
	ip := subnet.IP.To4()
	// Start from .2 (. 1 is bridge)
	ip[3] = 2 + byte(allocatedIPs)
	allocatedIPs++
	
	return ip.String(), nil
}

var allocatedIPs = 0 // Simple counter for demo

