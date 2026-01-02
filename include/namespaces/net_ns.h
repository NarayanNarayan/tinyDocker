#ifndef NET_NS_H
#define NET_NS_H

/* Network namespace setup (basic) */
int net_ns_setup(void);

/* Bring loopback interface up */
int net_ns_setup_loopback(void);

/* Set interface up */
int net_ns_set_if_up(const char *ifname);

/* Set interface down */
int net_ns_set_if_down(const char *ifname);

#endif /* NET_NS_H */

