#include "tinydocker.h"

void config_init(container_config_t *config) {
    memset(config, 0, sizeof(container_config_t));
    
    /* Default namespace configuration */
    ns_config_init(&config->ns_config);
    
    /* Default network */
    config->network.enabled = true;
    strncpy(config->network.bridge, "tinydocker0", sizeof(config->network.bridge));
    strncpy(config->network.gateway, "172.17.0.1", sizeof(config->network.gateway));
    
    /* Default cgroup limits (no limits) */
    memset(&config->cgroup_limits, 0, sizeof(cgroup_limits_t));
    config->cgroup_limits.cpu_shares = -1;
    config->cgroup_limits.cpu_quota = -1;
    config->cgroup_limits.cpu_period = 100000;
    config->cgroup_limits.memory_limit = -1;
    config->cgroup_limits.pids_max = -1;
    
    /* Default options */
    config->interactive = false;
    config->tty = false;
    config->detached = false;
    config->privileged = false;
    config->readonly_rootfs = false;
    
    /* Default user */
    config->uid = 0;
    config->gid = 0;
    
    strncpy(config->workdir, "/", sizeof(config->workdir));
}

void config_free(container_config_t *config) {
    if (config->command) {
        free(config->command);
    }
    
    for (int i = 0; i < config->arg_count; i++) {
        free(config->args[i]);
    }
    free(config->args);
    
    for (int i = 0; i < config->env_count; i++) {
        free(config->env[i]);
    }
    free(config->env);
    
    if (config->network.port_mappings) {
        free(config->network.port_mappings);
    }
    
    mount_spec_free_all(config->mounts);
}

int config_add_env(container_config_t *config, const char *key, const char *value) {
    char **new_env = realloc(config->env, (config->env_count + 1) * sizeof(char *));
    if (!new_env) {
        return -1;
    }
    
    char env_var[1024];
    snprintf(env_var, sizeof(env_var), "%s=%s", key, value);
    
    new_env[config->env_count] = strdup(env_var);
    if (!new_env[config->env_count]) {
        return -1;
    }
    
    config->env = new_env;
    config->env_count++;
    
    return 0;
}

int config_add_port(container_config_t *config, int host_port, int container_port) {
    int *new_mappings = realloc(config->network.port_mappings, 
                                (config->network.port_count + 2) * sizeof(int));
    if (!new_mappings) {
        return -1;
    }
    
    new_mappings[config->network.port_count * 2] = host_port;
    new_mappings[config->network.port_count * 2 + 1] = container_port;
    
    config->network.port_mappings = new_mappings;
    config->network.port_count++;
    
    return 0;
}

