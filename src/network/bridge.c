#include "tinydocker.h"
#include <net/if.h>
#include <linux/if_bridge.h>
#include <sys/ioctl.h>

#define DEFAULT_BRIDGE_NAME "tinydocker0"
#define DEFAULT_BRIDGE_IP "172.17.0.1"
#define DEFAULT_BRIDGE_NETMASK "255.255.0.0"

int bridge_create(const char *name) {
    char cmd[MAX_CMD_LEN];
    
    /* Use ip command to create bridge */
    snprintf(cmd, sizeof(cmd), "ip link add %s type bridge 2>/dev/null", name);
    if (system(cmd) != 0) {
        LOG_ERROR("Failed to create bridge %s", name);
        return -1;
    }
    
    LOG_INFO("Created bridge: %s", name);
    return 0;
}

int bridge_delete(const char *name) {
    char cmd[MAX_CMD_LEN];
    
    /* Bring down first */
    bridge_down(name);
    
    /* Delete bridge */
    snprintf(cmd, sizeof(cmd), "ip link delete %s type bridge 2>/dev/null", name);
    if (system(cmd) != 0) {
        LOG_WARN("Failed to delete bridge %s", name);
        return -1;
    }
    
    LOG_INFO("Deleted bridge: %s", name);
    return 0;
}

bool bridge_exists(const char *name) {
    char path[PATH_MAX];
    snprintf(path, sizeof(path), "/sys/class/net/%s/bridge", name);
    return (access(path, F_OK) == 0);
}

int bridge_set_ip(const char *name, const char *ip_addr, const char *netmask) {
    char cmd[MAX_CMD_LEN];
    
    /* Calculate CIDR notation from netmask */
    int cidr = 0;
    unsigned int mask;
    inet_pton(AF_INET, netmask, &mask);
    mask = ntohl(mask);
    while (mask) {
        cidr += mask & 1;
        mask >>= 1;
    }
    
    /* Set IP address */
    snprintf(cmd, sizeof(cmd), "ip addr add %s/%d dev %s 2>/dev/null", 
             ip_addr, cidr, name);
    if (system(cmd) != 0) {
        LOG_WARN("Failed to set IP on bridge %s (may already be set)", name);
    }
    
    LOG_DEBUG("Set IP %s/%d on bridge %s", ip_addr, cidr, name);
    return 0;
}

int bridge_up(const char *name) {
    char cmd[MAX_CMD_LEN];
    
    snprintf(cmd, sizeof(cmd), "ip link set %s up", name);
    if (system(cmd) != 0) {
        LOG_ERROR("Failed to bring up bridge %s", name);
        return -1;
    }
    
    LOG_DEBUG("Brought up bridge: %s", name);
    return 0;
}

int bridge_down(const char *name) {
    char cmd[MAX_CMD_LEN];
    
    snprintf(cmd, sizeof(cmd), "ip link set %s down 2>/dev/null", name);
    system(cmd);  /* Ignore errors */
    
    LOG_DEBUG("Brought down bridge: %s", name);
    return 0;
}

int bridge_add_interface(const char *bridge_name, const char *if_name) {
    char cmd[MAX_CMD_LEN];
    
    snprintf(cmd, sizeof(cmd), "ip link set %s master %s", if_name, bridge_name);
    if (system(cmd) != 0) {
        LOG_ERROR("Failed to add %s to bridge %s", if_name, bridge_name);
        return -1;
    }
    
    LOG_DEBUG("Added %s to bridge %s", if_name, bridge_name);
    return 0;
}

int bridge_remove_interface(const char *bridge_name, const char *if_name) {
    char cmd[MAX_CMD_LEN];
    
    snprintf(cmd, sizeof(cmd), "ip link set %s nomaster", if_name);
    if (system(cmd) != 0) {
        LOG_WARN("Failed to remove %s from bridge %s", if_name, bridge_name);
        return -1;
    }
    
    LOG_DEBUG("Removed %s from bridge %s", if_name, bridge_name);
    return 0;
}

int bridge_init_default(void) {
    if (bridge_exists(DEFAULT_BRIDGE_NAME)) {
        LOG_INFO("Default bridge %s already exists", DEFAULT_BRIDGE_NAME);
        return 0;
    }
    
    /* Create bridge */
    if (bridge_create(DEFAULT_BRIDGE_NAME) < 0) {
        return -1;
    }
    
    /* Set IP address */
    if (bridge_set_ip(DEFAULT_BRIDGE_NAME, DEFAULT_BRIDGE_IP, 
                      DEFAULT_BRIDGE_NETMASK) < 0) {
        bridge_delete(DEFAULT_BRIDGE_NAME);
        return -1;
    }
    
    /* Bring up */
    if (bridge_up(DEFAULT_BRIDGE_NAME) < 0) {
        bridge_delete(DEFAULT_BRIDGE_NAME);
        return -1;
    }
    
    LOG_INFO("Initialized default bridge network");
    return 0;
}

