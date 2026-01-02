#ifndef IPTABLES_H
#define IPTABLES_H

/* Setup NAT for container network */
int iptables_setup_nat(const char *bridge_name);

/* Setup port forwarding */
int iptables_setup_port_forward(const char *host_ip, int host_port,
                                const char *container_ip, int container_port,
                                const char *protocol);

/* Remove port forwarding */
int iptables_remove_port_forward(const char *host_ip, int host_port,
                                 const char *container_ip, int container_port,
                                 const char *protocol);

/* Enable IP forwarding */
int iptables_enable_forwarding(void);

/* Initialize iptables rules */
int iptables_init(void);

#endif /* IPTABLES_H */

