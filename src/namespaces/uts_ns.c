#include "tinydocker.h"
#include <sys/utsname.h>

int uts_setup(const char *hostname, const char *domainname) {
    if (hostname && strlen(hostname) > 0) {
        if (sethostname(hostname, strlen(hostname)) < 0) {
            LOG_ERROR("Failed to set hostname to '%s': %s", hostname, strerror(errno));
            return -1;
        }
        LOG_DEBUG("Hostname set to: %s", hostname);
    }
    
    if (domainname && strlen(domainname) > 0) {
        if (setdomainname(domainname, strlen(domainname)) < 0) {
            LOG_ERROR("Failed to set domainname to '%s': %s", domainname, strerror(errno));
            return -1;
        }
        LOG_DEBUG("Domainname set to: %s", domainname);
    }
    
    return 0;
}

int uts_get_hostname(char *buffer, size_t len) {
    if (gethostname(buffer, len) < 0) {
        LOG_ERROR("Failed to get hostname: %s", strerror(errno));
        return -1;
    }
    return 0;
}

int uts_get_domainname(char *buffer, size_t len) {
    if (getdomainname(buffer, len) < 0) {
        LOG_ERROR("Failed to get domainname: %s", strerror(errno));
        return -1;
    }
    return 0;
}

