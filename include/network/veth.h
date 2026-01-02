#ifndef VETH_H
#define VETH_H

#include <sys/types.h>

/* Veth pair configuration */
typedef struct {
    char host_veth[IFNAMSIZ];
    char container_veth[IFNAMSIZ];
    char container_ip[64];
    char gateway[64];
    int mtu;
} veth_config_t;

/* Create veth pair */
int veth_create(const char *host_veth, const char *container_veth);

/* Delete veth pair */
int veth_delete(const char *veth_name);

/* Move veth to namespace */
int veth_move_to_ns(const char *veth_name, pid_t pid);

/* Configure veth in container */
int veth_setup_container(const char *veth_name, const char *ip_addr, 
                         const char *gateway);

/* Configure veth on host */
int veth_setup_host(const char *veth_name, const char *bridge_name);

/* Complete veth setup for container */
int veth_setup(const veth_config_t *config, pid_t container_pid, 
               const char *bridge_name);

#endif /* VETH_H */

