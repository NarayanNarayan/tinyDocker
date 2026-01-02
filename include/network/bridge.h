#ifndef BRIDGE_H
#define BRIDGE_H

#include <netinet/in.h>

/* Bridge configuration */
typedef struct {
    char name[IFNAMSIZ];
    struct in_addr ip_addr;
    struct in_addr netmask;
    int mtu;
} bridge_config_t;

/* Create bridge network */
int bridge_create(const char *name);

/* Delete bridge network */
int bridge_delete(const char *name);

/* Check if bridge exists */
bool bridge_exists(const char *name);

/* Configure bridge IP address */
int bridge_set_ip(const char *name, const char *ip_addr, const char *netmask);

/* Bring bridge up */
int bridge_up(const char *name);

/* Bring bridge down */
int bridge_down(const char *name);

/* Add interface to bridge */
int bridge_add_interface(const char *bridge_name, const char *if_name);

/* Remove interface from bridge */
int bridge_remove_interface(const char *bridge_name, const char *if_name);

/* Initialize default bridge */
int bridge_init_default(void);

#endif /* BRIDGE_H */

