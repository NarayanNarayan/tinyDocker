#include "tinydocker.h"
#include <sys/wait.h>
#include <dirent.h>

/* Container child process function */
static int container_child(void *arg);

int container_create(const container_config_t *config, container_t **out_container) {
    container_t *container = calloc(1, sizeof(container_t));
    if (!container) {
        return ERR_NO_MEMORY;
    }
    
    /* Initialize container structure */
    strncpy(container->name, config->name, sizeof(container->name) - 1);
    strncpy(container->image, config->image, sizeof(container->image) - 1);
    container->state = CONTAINER_CREATED;
    container->created = time(NULL);
    container->config = (container_config_t *)config;
    
    /* Generate container ID (simplified) */
    snprintf(container->id, sizeof(container->id), "%ld_%s", 
             container->created, container->name);
    
    /* Setup container directory */
    char container_dir[MAX_PATH_LEN];
    snprintf(container_dir, sizeof(container_dir), "%s/%s", 
             CONTAINERS_DIR, container->name);
    
    if (mkdir_p(container_dir, 0755) < 0) {
        LOG_ERROR("Failed to create container directory: %s", strerror(errno));
        free(container);
        return ERR_CONTAINER;
    }
    
    /* Setup log file */
    snprintf(container->log_path, sizeof(container->log_path), 
             "%s/container.log", container_dir);
    
    /* Get image */
    image_t *image = image_get(config->image);
    if (!image) {
        LOG_ERROR("Image not found: %s", config->image);
        free(container);
        return ERR_IMAGE;
    }
    
    /* Setup overlay filesystem */
    if (overlay_create(container->name, image->rootfs_path, &container->overlay) < 0) {
        LOG_ERROR("Failed to create overlay filesystem");
        image_free(image);
        free(container);
        return ERR_MOUNT;
    }
    
    if (overlay_mount(&container->overlay) < 0) {
        LOG_ERROR("Failed to mount overlay filesystem");
        image_free(image);
        free(container);
        return ERR_MOUNT;
    }
    
    strncpy(container->rootfs, container->overlay.merged, sizeof(container->rootfs));
    image_free(image);
    
    /* Apply mounts */
    if (config->mounts) {
        if (mount_apply_all(config->mounts, container->rootfs) < 0) {
            LOG_WARN("Failed to apply some mounts");
        }
    }
    
    /* Setup DNS */
    dns_setup(container->rootfs);
    dns_set_hostname(container->rootfs, config->hostname, config->network.ip_address);
    
    /* Create cgroup */
    if (cgroup_create(container->name, &config->cgroup_limits) < 0) {
        LOG_WARN("Failed to create cgroup");
    }
    
    /* Save state */
    container_save_state(container);
    
    *out_container = container;
    LOG_INFO("Container created: %s", container->name);
    return ERR_OK;
}

static int container_child(void *arg) {
    container_t *container = (container_t *)arg;
    container_config_t *config = container->config;
    
    LOG_DEBUG("Container child process started (PID: %d)", getpid());
    
    /* Setup all namespaces */
    if (ns_setup_all(&config->ns_config, container->rootfs) < 0) {
        LOG_ERROR("Failed to setup namespaces");
        return -1;
    }
    
    /* Setup network in container namespace */
    if (config->network.enabled) {
        net_ns_setup();
        
        /* Container network setup will be done from parent after veth is moved */
    }
    
    /* Change to working directory */
    if (config->workdir[0] != '\0') {
        if (chdir(config->workdir) < 0) {
            LOG_WARN("Failed to chdir to %s: %s", config->workdir, strerror(errno));
        }
    }
    
    /* Setup environment */
    clearenv();
    config_add_env(config, "PATH", "/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin");
    config_add_env(config, "HOME", "/root");
    config_add_env(config, "TERM", "xterm");
    
    for (int i = 0; i < config->env_count; i++) {
        putenv(config->env[i]);
    }
    
    /* Drop capabilities if not privileged */
    if (!config->privileged) {
        drop_capabilities();
    }
    
    /* Execute command */
    if (config->command) {
        LOG_INFO("Executing: %s", config->command);
        
        if (config->args && config->arg_count > 0) {
            /* Build argv array */
            char **argv = calloc(config->arg_count + 2, sizeof(char *));
            argv[0] = config->command;
            for (int i = 0; i < config->arg_count; i++) {
                argv[i + 1] = config->args[i];
            }
            argv[config->arg_count + 1] = NULL;
            
            execvp(config->command, argv);
        } else {
            char *argv[] = {config->command, NULL};
            execvp(config->command, argv);
        }
        
        LOG_ERROR("Failed to exec %s: %s", config->command, strerror(errno));
        return -1;
    }
    
    /* Default to shell */
    char *shell_argv[] = {"/bin/sh", NULL};
    execvp("/bin/sh", shell_argv);
    
    LOG_ERROR("Failed to exec shell: %s", strerror(errno));
    return -1;
}

int container_start(container_t *container) {
    container_config_t *config = container->config;
    
    LOG_INFO("Starting container: %s", container->name);
    
    /* Allocate stack for clone */
    char *stack = malloc(STACK_SIZE);
    if (!stack) {
        LOG_ERROR("Failed to allocate stack");
        return ERR_NO_MEMORY;
    }
    char *stack_top = stack + STACK_SIZE;
    
    /* Get clone flags */
    int flags = ns_get_clone_flags(&config->ns_config);
    
    /* Clone container process */
    pid_t pid = clone(container_child, stack_top, flags, container);
    if (pid < 0) {
        LOG_ERROR("Failed to clone container process: %s", strerror(errno));
        free(stack);
        return ERR_SYSCALL;
    }
    
    container->pid = pid;
    container->state = CONTAINER_RUNNING;
    container->started = time(NULL);
    
    LOG_INFO("Container %s started with PID %d", container->name, pid);
    
    /* Add to cgroup */
    if (cgroup_add_process(container->name, pid) < 0) {
        LOG_WARN("Failed to add process to cgroup");
    }
    
    /* Setup networking from host side */
    if (config->network.enabled && config->network.ip_address[0] != '\0') {
        veth_config_t veth_config = {0};
        snprintf(veth_config.host_veth, sizeof(veth_config.host_veth), 
                 "veth%d", pid);
        snprintf(veth_config.container_veth, sizeof(veth_config.container_veth), 
                 "veth%dc", pid);
        strncpy(veth_config.container_ip, config->network.ip_address, 
                sizeof(veth_config.container_ip) - 1);
        strncpy(veth_config.gateway, config->network.gateway, 
                sizeof(veth_config.gateway) - 1);
        
        if (veth_setup(&veth_config, pid, config->network.bridge) < 0) {
            LOG_WARN("Failed to setup container networking");
        }
        
        /* Configure network inside container namespace */
        /* This would require entering the namespace - simplified for now */
    }
    
    /* Setup port forwarding */
    for (int i = 0; i < config->network.port_count; i++) {
        int host_port = config->network.port_mappings[i * 2];
        int container_port = config->network.port_mappings[i * 2 + 1];
        
        iptables_setup_port_forward("0.0.0.0", host_port,
                                    config->network.ip_address, container_port,
                                    "tcp");
    }
    
    /* Save updated state */
    container_save_state(container);
    
    free(stack);
    
    /* If not detached, wait for container */
    if (!config->detached) {
        return container_wait(container);
    }
    
    return ERR_OK;
}

int container_wait(container_t *container) {
    int status;
    
    LOG_DEBUG("Waiting for container %s (PID %d)", container->name, container->pid);
    
    if (waitpid(container->pid, &status, 0) < 0) {
        LOG_ERROR("Failed to wait for container: %s", strerror(errno));
        return ERR_SYSCALL;
    }
    
    if (WIFEXITED(status)) {
        container->exit_code = WEXITSTATUS(status);
        LOG_INFO("Container %s exited with code %d", 
                 container->name, container->exit_code);
    } else if (WIFSIGNALED(status)) {
        container->exit_code = 128 + WTERMSIG(status);
        LOG_INFO("Container %s killed by signal %d", 
                 container->name, WTERMSIG(status));
    }
    
    container->state = CONTAINER_EXITED;
    container_save_state(container);
    
    return ERR_OK;
}

int container_stop(container_t *container, int timeout) {
    if (container->state != CONTAINER_RUNNING) {
        LOG_WARN("Container %s is not running", container->name);
        return ERR_OK;
    }
    
    LOG_INFO("Stopping container: %s", container->name);
    
    /* Send SIGTERM */
    if (kill(container->pid, SIGTERM) < 0) {
        LOG_ERROR("Failed to send SIGTERM: %s", strerror(errno));
    }
    
    /* Wait for timeout */
    time_t start = time(NULL);
    while (time(NULL) - start < timeout) {
        if (kill(container->pid, 0) < 0) {
            /* Process no longer exists */
            break;
        }
        sleep(1);
    }
    
    /* Force kill if still running */
    if (kill(container->pid, 0) == 0) {
        LOG_WARN("Container didn't stop gracefully, sending SIGKILL");
        kill(container->pid, SIGKILL);
    }
    
    /* Wait for process to exit */
    waitpid(container->pid, NULL, 0);
    
    container->state = CONTAINER_STOPPED;
    container_save_state(container);
    
    return ERR_OK;
}

int container_remove(container_t *container, bool force) {
    if (container->state == CONTAINER_RUNNING) {
        if (!force) {
            LOG_ERROR("Container is running, use force to remove");
            return ERR_CONTAINER;
        }
        container_stop(container, 10);
    }
    
    LOG_INFO("Removing container: %s", container->name);
    
    /* Cleanup overlay */
    overlay_cleanup(&container->overlay);
    
    /* Remove cgroup */
    cgroup_remove(container->name);
    
    /* Remove container directory */
    char container_dir[MAX_PATH_LEN];
    snprintf(container_dir, sizeof(container_dir), "%s/%s", 
             CONTAINERS_DIR, container->name);
    
    char cmd[MAX_CMD_LEN];
    snprintf(cmd, sizeof(cmd), "rm -rf %s", container_dir);
    system(cmd);
    
    LOG_INFO("Container removed: %s", container->name);
    return ERR_OK;
}

container_t *container_get(const char *name) {
    return container_load_state(name);
}

container_t **container_list(int *count) {
    DIR *dir = opendir(CONTAINERS_DIR);
    if (!dir) {
        *count = 0;
        return NULL;
    }
    
    /* Count containers */
    int n = 0;
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_type == DT_DIR && 
            strcmp(entry->d_name, ".") != 0 && 
            strcmp(entry->d_name, "..") != 0) {
            n++;
        }
    }
    
    if (n == 0) {
        closedir(dir);
        *count = 0;
        return NULL;
    }
    
    /* Allocate array */
    container_t **containers = calloc(n, sizeof(container_t *));
    if (!containers) {
        closedir(dir);
        *count = 0;
        return NULL;
    }
    
    /* Fill array */
    rewinddir(dir);
    int i = 0;
    while ((entry = readdir(dir)) != NULL && i < n) {
        if (entry->d_type == DT_DIR && 
            strcmp(entry->d_name, ".") != 0 && 
            strcmp(entry->d_name, "..") != 0) {
            
            containers[i] = container_load_state(entry->d_name);
            if (containers[i]) {
                i++;
            }
        }
    }
    
    closedir(dir);
    *count = i;
    return containers;
}

int container_save_state(container_t *container) {
    char state_path[MAX_PATH_LEN];
    snprintf(state_path, sizeof(state_path), "%s/%s/state.json", 
             CONTAINERS_DIR, container->name);
    
    FILE *f = fopen(state_path, "w");
    if (!f) {
        return -1;
    }
    
    fprintf(f, "{\n");
    fprintf(f, "  \"name\": \"%s\",\n", container->name);
    fprintf(f, "  \"id\": \"%s\",\n", container->id);
    fprintf(f, "  \"image\": \"%s\",\n", container->image);
    fprintf(f, "  \"pid\": %d,\n", container->pid);
    fprintf(f, "  \"state\": %d,\n", container->state);
    fprintf(f, "  \"created\": %ld,\n", container->created);
    fprintf(f, "  \"started\": %ld,\n", container->started);
    fprintf(f, "  \"exit_code\": %d\n", container->exit_code);
    fprintf(f, "}\n");
    
    fclose(f);
    return 0;
}

container_t *container_load_state(const char *name) {
    char state_path[MAX_PATH_LEN];
    snprintf(state_path, sizeof(state_path), "%s/%s/state.json", 
             CONTAINERS_DIR, name);
    
    if (access(state_path, F_OK) != 0) {
        return NULL;
    }
    
    container_t *container = calloc(1, sizeof(container_t));
    if (!container) {
        return NULL;
    }
    
    FILE *f = fopen(state_path, "r");
    if (!f) {
        free(container);
        return NULL;
    }
    
    /* Simple parsing - in real implementation use proper JSON parser */
    char line[512];
    while (fgets(line, sizeof(line), f)) {
        if (strstr(line, "\"name\"")) {
            sscanf(line, "  \"name\": \"%255[^\"]\"", container->name);
        } else if (strstr(line, "\"id\"")) {
            sscanf(line, "  \"id\": \"%64[^\"]\"", container->id);
        } else if (strstr(line, "\"image\"")) {
            sscanf(line, "  \"image\": \"%255[^\"]\"", container->image);
        } else if (strstr(line, "\"pid\"")) {
            sscanf(line, "  \"pid\": %d", &container->pid);
        } else if (strstr(line, "\"state\"")) {
            int state;
            sscanf(line, "  \"state\": %d", &state);
            container->state = (container_state_t)state;
        } else if (strstr(line, "\"created\"")) {
            sscanf(line, "  \"created\": %ld", &container->created);
        } else if (strstr(line, "\"started\"")) {
            sscanf(line, "  \"started\": %ld", &container->started);
        } else if (strstr(line, "\"exit_code\"")) {
            sscanf(line, "  \"exit_code\": %d", &container->exit_code);
        }
    }
    
    fclose(f);
    
    /* Check if process still exists */
    if (container->pid > 0 && kill(container->pid, 0) < 0) {
        if (container->state == CONTAINER_RUNNING) {
            container->state = CONTAINER_EXITED;
        }
    }
    
    return container;
}

void container_free(container_t *container) {
    if (container) {
        if (container->config) {
            config_free(container->config);
            free(container->config);
        }
        free(container);
    }
}

int container_exec(container_t *container, const char *cmd, char **args) {
    if (container->state != CONTAINER_RUNNING) {
        LOG_ERROR("Container is not running");
        return -1;
    }
    
    /* Enter container namespaces */
    if (ns_enter(container->pid, CLONE_NEWPID) < 0) {
        LOG_ERROR("Failed to enter PID namespace");
        return -1;
    }
    
    if (ns_enter(container->pid, CLONE_NEWNS) < 0) {
        LOG_ERROR("Failed to enter mount namespace");
        return -1;
    }
    
    if (ns_enter(container->pid, CLONE_NEWNET) < 0) {
        LOG_ERROR("Failed to enter network namespace");
        return -1;
    }
    
    /* Execute command */
    execvp(cmd, args);
    
    LOG_ERROR("Failed to exec: %s", strerror(errno));
    return -1;
}

int container_logs(container_t *container, bool follow) {
    FILE *log_file = fopen(container->log_path, "r");
    if (!log_file) {
        LOG_ERROR("Failed to open log file: %s", strerror(errno));
        return -1;
    }
    
    char buffer[1024];
    while (fgets(buffer, sizeof(buffer), log_file)) {
        printf("%s", buffer);
    }
    
    if (follow) {
        /* TODO: Implement log following with inotify */
        LOG_WARN("Log following not yet implemented");
    }
    
    fclose(log_file);
    return 0;
}

