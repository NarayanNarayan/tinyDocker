package network

import (
	"fmt"
	"os/exec"
	
	"github.com/narayan/tinydocker/pkg/util"
)

// SetupNAT sets up NAT for container network
func SetupNAT(bridgeName string) error {
	// Enable IP forwarding
	if err := util.WriteFile("/proc/sys/net/ipv4/ip_forward", "1"); err != nil {
		return err
	}
	
	// Setup MASQUERADE for outgoing traffic
	cmd := exec.Command("iptables", "-t", "nat", "-A", "POSTROUTING",
		"-s", "172.17.0.0/16", "!", "-o", bridgeName, "-j", "MASQUERADE")
	if err := cmd.Run(); err != nil {
		util.Warn("Failed to setup NAT rule (may already exist)")
	}
	
	// Allow forwarding from bridge
	cmd = exec.Command("iptables", "-A", "FORWARD", "-i", bridgeName, "-j", "ACCEPT")
	if err := cmd.Run(); err != nil {
		util.Warn("Failed to setup forward rule")
	}
	
	// Allow forwarding to bridge
	cmd = exec.Command("iptables", "-A", "FORWARD", "-o", bridgeName, "-j", "ACCEPT")
	if err := cmd.Run(); err != nil {
		util.Warn("Failed to setup forward rule")
	}
	
	util.Infof("NAT configured for %s", bridgeName)
	return nil
}

// SetupPortForward sets up port forwarding
func SetupPortForward(hostPort int, containerIP string, containerPort int, protocol string) error {
	// DNAT rule
	cmd := exec.Command("iptables", "-t", "nat", "-A", "PREROUTING",
		"-p", protocol, "--dport", fmt.Sprintf("%d", hostPort),
		"-j", "DNAT", "--to-destination", fmt.Sprintf("%s:%d", containerIP, containerPort))
	
	if err := cmd.Run(); err != nil {
		return util.WrapError(err, "setup_port_forward", "")
	}
	
	// MASQUERADE
	cmd = exec.Command("iptables", "-t", "nat", "-A", "POSTROUTING",
		"-p", protocol, "-d", containerIP, "--dport", fmt.Sprintf("%d", containerPort),
		"-j", "MASQUERADE")
	
	if err := cmd.Run(); err != nil {
		util.Warn("Failed to setup masquerade rule")
	}
	
	util.Infof("Port forwarding: *:%d -> %s:%d (%s)", hostPort, containerIP, containerPort, protocol)
	return nil
}

// RemovePortForward removes port forwarding
func RemovePortForward(hostPort int, containerIP string, containerPort int, protocol string) error {
	// Remove DNAT rule
	cmd := exec.Command("iptables", "-t", "nat", "-D", "PREROUTING",
		"-p", protocol, "--dport", fmt.Sprintf("%d", hostPort),
		"-j", "DNAT", "--to-destination", fmt.Sprintf("%s:%d", containerIP, containerPort))
	cmd.Run() // Ignore errors
	
	// Remove MASQUERADE
	cmd = exec.Command("iptables", "-t", "nat", "-D", "POSTROUTING",
		"-p", protocol, "-d", containerIP, "--dport", fmt.Sprintf("%d", containerPort),
		"-j", "MASQUERADE")
	cmd.Run() // Ignore errors
	
	util.Debugf("Removed port forwarding: %d -> %s:%d", hostPort, containerIP, containerPort)
	return nil
}

// Init initializes iptables rules
func Init() error {
	return SetupNAT(DefaultBridgeName)
}

