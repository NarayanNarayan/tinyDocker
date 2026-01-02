#ifndef UTS_NS_H
#define UTS_NS_H

/* UTS namespace setup (hostname and domainname) */
int uts_setup(const char *hostname, const char *domainname);

/* Get current hostname */
int uts_get_hostname(char *buffer, size_t len);

/* Get current domainname */
int uts_get_domainname(char *buffer, size_t len);

#endif /* UTS_NS_H */

