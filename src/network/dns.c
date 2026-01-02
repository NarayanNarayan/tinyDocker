#include "tinydocker.h"

int dns_setup(const char *rootfs) {
    /* Setup with Google DNS by default */
    if (dns_add_nameserver(rootfs, "8.8.8.8") < 0) {
        LOG_WARN("Failed to setup DNS nameserver");
    }
    
    if (dns_add_nameserver(rootfs, "8.8.4.4") < 0) {
        LOG_WARN("Failed to setup secondary DNS nameserver");
    }
    
    return 0;
}

int dns_add_nameserver(const char *rootfs, const char *nameserver) {
    char resolv_conf_path[PATH_MAX];
    char line[128];
    
    snprintf(resolv_conf_path, sizeof(resolv_conf_path), 
             "%s/etc/resolv.conf", rootfs);
    
    /* Create /etc directory if needed */
    char etc_dir[PATH_MAX];
    snprintf(etc_dir, sizeof(etc_dir), "%s/etc", rootfs);
    mkdir_p(etc_dir, 0755);
    
    /* Append nameserver */
    FILE *f = fopen(resolv_conf_path, "a");
    if (!f) {
        LOG_ERROR("Failed to open resolv.conf: %s", strerror(errno));
        return -1;
    }
    
    fprintf(f, "nameserver %s\n", nameserver);
    fclose(f);
    
    LOG_DEBUG("Added DNS nameserver %s", nameserver);
    return 0;
}

int dns_set_hostname(const char *rootfs, const char *hostname, const char *ip) {
    char hosts_path[PATH_MAX];
    
    snprintf(hosts_path, sizeof(hosts_path), "%s/etc/hosts", rootfs);
    
    /* Create /etc directory if needed */
    char etc_dir[PATH_MAX];
    snprintf(etc_dir, sizeof(etc_dir), "%s/etc", rootfs);
    mkdir_p(etc_dir, 0755);
    
    /* Write basic hosts file */
    FILE *f = fopen(hosts_path, "w");
    if (!f) {
        LOG_ERROR("Failed to open hosts file: %s", strerror(errno));
        return -1;
    }
    
    fprintf(f, "127.0.0.1\tlocalhost\n");
    fprintf(f, "::1\tlocalhost ip6-localhost ip6-loopback\n");
    
    if (ip && hostname) {
        fprintf(f, "%s\t%s\n", ip, hostname);
    }
    
    fclose(f);
    
    LOG_DEBUG("Setup /etc/hosts with hostname %s", hostname);
    return 0;
}

