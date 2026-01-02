#ifndef DNS_H
#define DNS_H

/* Setup DNS in container */
int dns_setup(const char *rootfs);

/* Add DNS nameserver */
int dns_add_nameserver(const char *rootfs, const char *nameserver);

/* Set hostname in /etc/hosts */
int dns_set_hostname(const char *rootfs, const char *hostname, const char *ip);

#endif /* DNS_H */

