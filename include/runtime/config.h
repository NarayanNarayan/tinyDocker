#ifndef CONFIG_H
#define CONFIG_H

/* Network configuration */
struct network_config {
    bool enabled;
    char bridge[IFNAMSIZ];
    char ip_address[64];
    char gateway[64];
    int *port_mappings;  /* host_port:container_port pairs */
    int port_count;
};

/* Container configuration */
struct container_config {
    char name[MAX_CONTAINER_NAME];
    char image[MAX_IMAGE_NAME];
    char hostname[256];
    char *command;
    char **args;
    int arg_count;
    char **env;
    int env_count;
    
    /* Namespaces */
    ns_config_t ns_config;
    
    /* Cgroups */
    cgroup_limits_t cgroup_limits;
    
    /* Network */
    network_config_t network;
    
    /* Mounts/volumes */
    mount_spec_t *mounts;
    
    /* Runtime options */
    bool interactive;
    bool tty;
    bool detached;
    bool privileged;
    bool readonly_rootfs;
    
    /* Working directory */
    char workdir[MAX_PATH_LEN];
    
    /* User */
    uid_t uid;
    gid_t gid;
};

/* Initialize container configuration with defaults */
void config_init(container_config_t *config);

/* Free container configuration */
void config_free(container_config_t *config);

/* Add environment variable */
int config_add_env(container_config_t *config, const char *key, const char *value);

/* Add port mapping */
int config_add_port(container_config_t *config, int host_port, int container_port);

#endif /* CONFIG_H */

