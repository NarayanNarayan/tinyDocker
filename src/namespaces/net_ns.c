#include "tinydocker.h"
#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <linux/sockios.h>

int net_ns_setup(void) {
    LOG_DEBUG("Network namespace initialized");
    
    /* Setup loopback interface */
    if (net_ns_setup_loopback() < 0) {
        LOG_WARN("Failed to setup loopback interface");
        /* Not fatal, continue */
    }
    
    return 0;
}

int net_ns_setup_loopback(void) {
    int sock;
    struct ifreq ifr;
    
    sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        LOG_ERROR("Failed to create socket: %s", strerror(errno));
        return -1;
    }
    
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, "lo", IFNAMSIZ);
    
    /* Get current flags */
    if (ioctl(sock, SIOCGIFFLAGS, &ifr) < 0) {
        LOG_ERROR("Failed to get lo flags: %s", strerror(errno));
        close(sock);
        return -1;
    }
    
    /* Set interface up */
    ifr.ifr_flags |= IFF_UP | IFF_RUNNING;
    if (ioctl(sock, SIOCSIFFLAGS, &ifr) < 0) {
        LOG_ERROR("Failed to set lo up: %s", strerror(errno));
        close(sock);
        return -1;
    }
    
    close(sock);
    LOG_DEBUG("Loopback interface configured");
    return 0;
}

int net_ns_set_if_up(const char *ifname) {
    int sock;
    struct ifreq ifr;
    
    sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        return -1;
    }
    
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, ifname, IFNAMSIZ);
    
    if (ioctl(sock, SIOCGIFFLAGS, &ifr) < 0) {
        close(sock);
        return -1;
    }
    
    ifr.ifr_flags |= IFF_UP | IFF_RUNNING;
    if (ioctl(sock, SIOCSIFFLAGS, &ifr) < 0) {
        close(sock);
        return -1;
    }
    
    close(sock);
    return 0;
}

int net_ns_set_if_down(const char *ifname) {
    int sock;
    struct ifreq ifr;
    
    sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        return -1;
    }
    
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, ifname, IFNAMSIZ);
    
    if (ioctl(sock, SIOCGIFFLAGS, &ifr) < 0) {
        close(sock);
        return -1;
    }
    
    ifr.ifr_flags &= ~IFF_UP;
    if (ioctl(sock, SIOCSIFFLAGS, &ifr) < 0) {
        close(sock);
        return -1;
    }
    
    close(sock);
    return 0;
}

