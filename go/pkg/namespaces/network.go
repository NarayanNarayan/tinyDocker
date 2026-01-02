package namespaces

import (
	"github.com/narayan/tinydocker/pkg/util"
	"github.com/vishvananda/netlink"
)

// SetupNetwork sets up the network namespace
func SetupNetwork() error {
	// Setup loopback interface
	if err := SetupLoopback(); err != nil {
		return err
	}
	
	util.Debug("Network namespace initialized")
	return nil
}

// SetupLoopback brings up the loopback interface
func SetupLoopback() error {
	lo, err := netlink.LinkByName("lo")
	if err != nil {
		return util.WrapError(err, "get_loopback", "lo")
	}
	
	if err := netlink.LinkSetUp(lo); err != nil {
		return util.WrapError(err, "setup_loopback", "lo")
	}
	
	util.Debug("Loopback interface up")
	return nil
}
