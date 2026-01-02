#include "tinydocker.h"

int iptables_enable_forwarding(void) {
    const char *sysctl_file = "/proc/sys/net/ipv4/ip_forward";
    
    if (write_file(sysctl_file, "1") < 0) {
        LOG_ERROR("Failed to enable IP forwarding: %s", strerror(errno));
        return -1;
    }
    
    LOG_DEBUG("Enabled IP forwarding");
    return 0;
}

int iptables_setup_nat(const char *bridge_name) {
    char cmd[MAX_CMD_LEN];
    
    /* Enable forwarding */
    if (iptables_enable_forwarding() < 0) {
        return -1;
    }
    
    /* Setup NAT rule for outgoing traffic */
    snprintf(cmd, sizeof(cmd),
             "iptables -t nat -A POSTROUTING -s 172.17.0.0/16 ! -o %s -j MASQUERADE 2>/dev/null",
             bridge_name);
    if (system(cmd) != 0) {
        LOG_WARN("Failed to setup NAT rule (may already exist)");
    }
    
    /* Allow forwarding from bridge */
    snprintf(cmd, sizeof(cmd),
             "iptables -A FORWARD -i %s -j ACCEPT 2>/dev/null",
             bridge_name);
    if (system(cmd) != 0) {
        LOG_WARN("Failed to setup forward rule");
    }
    
    /* Allow forwarding to bridge */
    snprintf(cmd, sizeof(cmd),
             "iptables -A FORWARD -o %s -j ACCEPT 2>/dev/null",
             bridge_name);
    if (system(cmd) != 0) {
        LOG_WARN("Failed to setup forward rule");
    }
    
    LOG_INFO("NAT configured for %s", bridge_name);
    return 0;
}

int iptables_setup_port_forward(const char *host_ip, int host_port,
                                const char *container_ip, int container_port,
                                const char *protocol) {
    char cmd[MAX_CMD_LEN];
    
    /* DNAT rule to forward incoming traffic */
    snprintf(cmd, sizeof(cmd),
             "iptables -t nat -A PREROUTING -p %s --dport %d -j DNAT --to-destination %s:%d",
             protocol, host_port, container_ip, container_port);
    if (system(cmd) != 0) {
        LOG_ERROR("Failed to setup port forward rule");
        return -1;
    }
    
    /* MASQUERADE for forwarded traffic */
    snprintf(cmd, sizeof(cmd),
             "iptables -t nat -A POSTROUTING -p %s -d %s --dport %d -j MASQUERADE",
             protocol, container_ip, container_port);
    if (system(cmd) != 0) {
        LOG_WARN("Failed to setup masquerade rule");
    }
    
    LOG_INFO("Port forwarding: %s:%d -> %s:%d (%s)", 
             host_ip, host_port, container_ip, container_port, protocol);
    return 0;
}

int iptables_remove_port_forward(const char *host_ip, int host_port,
                                 const char *container_ip, int container_port,
                                 const char *protocol) {
    char cmd[MAX_CMD_LEN];
    
    /* Remove DNAT rule */
    snprintf(cmd, sizeof(cmd),
             "iptables -t nat -D PREROUTING -p %s --dport %d -j DNAT --to-destination %s:%d 2>/dev/null",
             protocol, host_port, container_ip, container_port);
    system(cmd);
    
    /* Remove MASQUERADE rule */
    snprintf(cmd, sizeof(cmd),
             "iptables -t nat -D POSTROUTING -p %s -d %s --dport %d -j MASQUERADE 2>/dev/null",
             protocol, container_ip, container_port);
    system(cmd);
    
    LOG_DEBUG("Removed port forwarding: %s:%d -> %s:%d", 
              host_ip, host_port, container_ip, container_port);
    return 0;
}

int iptables_init(void) {
    /* Setup NAT for default bridge */
    return iptables_setup_nat("tinydocker0");
}

