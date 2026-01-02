#include "tinydocker.h"

int veth_create(const char *host_veth, const char *container_veth) {
    char cmd[MAX_CMD_LEN];
    
    snprintf(cmd, sizeof(cmd), 
             "ip link add %s type veth peer name %s 2>/dev/null",
             host_veth, container_veth);
    
    if (system(cmd) != 0) {
        LOG_ERROR("Failed to create veth pair %s <-> %s", 
                  host_veth, container_veth);
        return -1;
    }
    
    LOG_DEBUG("Created veth pair: %s <-> %s", host_veth, container_veth);
    return 0;
}

int veth_delete(const char *veth_name) {
    char cmd[MAX_CMD_LEN];
    
    snprintf(cmd, sizeof(cmd), "ip link delete %s 2>/dev/null", veth_name);
    system(cmd);  /* Ignore errors */
    
    LOG_DEBUG("Deleted veth: %s", veth_name);
    return 0;
}

int veth_move_to_ns(const char *veth_name, pid_t pid) {
    char cmd[MAX_CMD_LEN];
    
    snprintf(cmd, sizeof(cmd), "ip link set %s netns %d", veth_name, pid);
    if (system(cmd) != 0) {
        LOG_ERROR("Failed to move %s to namespace of PID %d", veth_name, pid);
        return -1;
    }
    
    LOG_DEBUG("Moved %s to namespace of PID %d", veth_name, pid);
    return 0;
}

int veth_setup_container(const char *veth_name, const char *ip_addr, 
                         const char *gateway) {
    char cmd[MAX_CMD_LEN];
    
    /* Rename to eth0 inside container */
    snprintf(cmd, sizeof(cmd), 
             "ip link set %s name eth0 2>/dev/null", veth_name);
    system(cmd);
    
    /* Set IP address */
    snprintf(cmd, sizeof(cmd), 
             "ip addr add %s/16 dev eth0", ip_addr);
    if (system(cmd) != 0) {
        LOG_ERROR("Failed to set IP %s on eth0", ip_addr);
        return -1;
    }
    
    /* Bring up */
    snprintf(cmd, sizeof(cmd), "ip link set eth0 up");
    if (system(cmd) != 0) {
        LOG_ERROR("Failed to bring up eth0");
        return -1;
    }
    
    /* Set default route */
    snprintf(cmd, sizeof(cmd), "ip route add default via %s", gateway);
    if (system(cmd) != 0) {
        LOG_WARN("Failed to set default route");
    }
    
    LOG_DEBUG("Configured container network: %s via %s", ip_addr, gateway);
    return 0;
}

int veth_setup_host(const char *veth_name, const char *bridge_name) {
    char cmd[MAX_CMD_LEN];
    
    /* Bring up veth on host side */
    snprintf(cmd, sizeof(cmd), "ip link set %s up", veth_name);
    if (system(cmd) != 0) {
        LOG_ERROR("Failed to bring up %s", veth_name);
        return -1;
    }
    
    /* Add to bridge */
    if (bridge_add_interface(bridge_name, veth_name) < 0) {
        return -1;
    }
    
    LOG_DEBUG("Configured host veth: %s on bridge %s", veth_name, bridge_name);
    return 0;
}

int veth_setup(const veth_config_t *config, pid_t container_pid, 
               const char *bridge_name) {
    /* Create veth pair */
    if (veth_create(config->host_veth, config->container_veth) < 0) {
        return -1;
    }
    
    /* Setup host side first */
    if (veth_setup_host(config->host_veth, bridge_name) < 0) {
        veth_delete(config->host_veth);
        return -1;
    }
    
    /* Move container side to container namespace */
    if (veth_move_to_ns(config->container_veth, container_pid) < 0) {
        veth_delete(config->host_veth);
        return -1;
    }
    
    LOG_INFO("Veth pair setup complete for PID %d", container_pid);
    return 0;
}

