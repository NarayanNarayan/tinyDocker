#include "tinydocker.h"
#include <getopt.h>

int cmd_run(int argc, char **argv) {
    container_config_t config;
    config_init(&config);
    
    /* Parse options */
    static struct option long_options[] = {
        {"interactive", no_argument, 0, 'i'},
        {"tty", no_argument, 0, 't'},
        {"detach", no_argument, 0, 'd'},
        {"name", required_argument, 0, 'n'},
        {"hostname", required_argument, 0, 'h'},
        {"memory", required_argument, 0, 'm'},
        {"cpu-shares", required_argument, 0, 'c'},
        {"volume", required_argument, 0, 'v'},
        {"port", required_argument, 0, 'p'},
        {"env", required_argument, 0, 'e'},
        {0, 0, 0, 0}
    };
    
    int opt;
    int option_index = 0;
    
    while ((opt = getopt_long(argc, argv, "itdn:h:m:c:v:p:e:", 
                              long_options, &option_index)) != -1) {
        switch (opt) {
            case 'i':
                config.interactive = true;
                break;
            case 't':
                config.tty = true;
                break;
            case 'd':
                config.detached = true;
                break;
            case 'n':
                strncpy(config.name, optarg, sizeof(config.name) - 1);
                break;
            case 'h':
                strncpy(config.hostname, optarg, sizeof(config.hostname) - 1);
                strncpy(config.ns_config.hostname, optarg, 
                        sizeof(config.ns_config.hostname) - 1);
                break;
            case 'm': {
                /* Parse memory limit (e.g., "512M", "1G") */
                long multiplier = 1;
                char unit = optarg[strlen(optarg) - 1];
                if (unit == 'K' || unit == 'k') multiplier = 1024;
                else if (unit == 'M' || unit == 'm') multiplier = 1024 * 1024;
                else if (unit == 'G' || unit == 'g') multiplier = 1024 * 1024 * 1024;
                
                config.cgroup_limits.memory_limit = atol(optarg) * multiplier;
                break;
            }
            case 'c':
                config.cgroup_limits.cpu_shares = atol(optarg);
                break;
            case 'v': {
                mount_spec_t *mount = mount_parse_spec(optarg);
                if (mount) {
                    mount->next = config.mounts;
                    config.mounts = mount;
                }
                break;
            }
            case 'p': {
                /* Parse port mapping (e.g., "8080:80") */
                int host_port, container_port;
                if (sscanf(optarg, "%d:%d", &host_port, &container_port) == 2) {
                    config_add_port(&config, host_port, container_port);
                }
                break;
            }
            case 'e': {
                /* Parse environment variable (e.g., "KEY=VALUE") */
                char *eq = strchr(optarg, '=');
                if (eq) {
                    *eq = '\0';
                    config_add_env(&config, optarg, eq + 1);
                }
                break;
            }
            default:
                fprintf(stderr, "Usage: tinydocker run [OPTIONS] IMAGE [COMMAND] [ARG...]\n");
                return 1;
        }
    }
    
    /* Get image name */
    if (optind >= argc) {
        fprintf(stderr, "Error: IMAGE required\n");
        return 1;
    }
    
    strncpy(config.image, argv[optind], sizeof(config.image) - 1);
    optind++;
    
    /* Get command and args */
    if (optind < argc) {
        config.command = strdup(argv[optind]);
        optind++;
        
        if (optind < argc) {
            config.arg_count = argc - optind;
            config.args = calloc(config.arg_count, sizeof(char *));
            for (int i = 0; i < config.arg_count; i++) {
                config.args[i] = strdup(argv[optind + i]);
            }
        }
    }
    
    /* Generate container name if not provided */
    if (config.name[0] == '\0') {
        snprintf(config.name, sizeof(config.name), "%s_%ld", 
                 config.image, time(NULL));
    }
    
    /* Generate hostname if not provided */
    if (config.hostname[0] == '\0') {
        strncpy(config.hostname, config.name, sizeof(config.hostname) - 1);
    }
    
    /* Check if image exists */
    if (!image_exists(config.image)) {
        fprintf(stderr, "Error: Image '%s' not found\n", config.image);
        fprintf(stderr, "Use 'tinydocker pull' to download an image\n");
        return 1;
    }
    
    /* Allocate IP address */
    static int ip_counter = 2;  /* Start from .2 */
    snprintf(config.network.ip_address, sizeof(config.network.ip_address),
             "172.17.0.%d", ip_counter++);
    
    /* Create and start container */
    container_t *container = NULL;
    int ret = container_create(&config, &container);
    if (ret != ERR_OK) {
        fprintf(stderr, "Failed to create container: %s\n", error_string(ret));
        return 1;
    }
    
    ret = container_start(container);
    if (ret != ERR_OK) {
        fprintf(stderr, "Failed to start container: %s\n", error_string(ret));
        container_free(container);
        return 1;
    }
    
    if (config.detached) {
        printf("%s\n", container->id);
    }
    
    return 0;
}

int cmd_ps(int argc, char **argv) {
    int count;
    container_t **containers = container_list(&count);
    
    if (count == 0) {
        printf("No containers\n");
        return 0;
    }
    
    /* Print header */
    printf("%-15s %-20s %-15s %-10s %-10s\n", 
           "NAME", "IMAGE", "STATUS", "PID", "CREATED");
    printf("%-15s %-20s %-15s %-10s %-10s\n",
           "---------------", "--------------------", "---------------", 
           "----------", "----------");
    
    /* Print containers */
    for (int i = 0; i < count; i++) {
        if (containers[i]) {
            const char *state_str;
            switch (containers[i]->state) {
                case CONTAINER_CREATED: state_str = "Created"; break;
                case CONTAINER_RUNNING: state_str = "Running"; break;
                case CONTAINER_PAUSED: state_str = "Paused"; break;
                case CONTAINER_STOPPED: state_str = "Stopped"; break;
                case CONTAINER_EXITED: state_str = "Exited"; break;
                default: state_str = "Unknown";
            }
            
            /* Format time */
            char time_str[32];
            time_t now = time(NULL);
            time_t diff = now - containers[i]->created;
            if (diff < 60) {
                snprintf(time_str, sizeof(time_str), "%lds ago", diff);
            } else if (diff < 3600) {
                snprintf(time_str, sizeof(time_str), "%ldm ago", diff / 60);
            } else if (diff < 86400) {
                snprintf(time_str, sizeof(time_str), "%ldh ago", diff / 3600);
            } else {
                snprintf(time_str, sizeof(time_str), "%ldd ago", diff / 86400);
            }
            
            printf("%-15s %-20s %-15s %-10d %-10s\n",
                   containers[i]->name,
                   containers[i]->image,
                   state_str,
                   containers[i]->pid,
                   time_str);
            
            container_free(containers[i]);
        }
    }
    
    free(containers);
    return 0;
}

int cmd_stop(int argc, char **argv) {
    if (argc < 1) {
        fprintf(stderr, "Usage: tinydocker stop CONTAINER\n");
        return 1;
    }
    
    const char *name = argv[0];
    container_t *container = container_get(name);
    
    if (!container) {
        fprintf(stderr, "Error: Container '%s' not found\n", name);
        return 1;
    }
    
    int ret = container_stop(container, 10);
    if (ret != ERR_OK) {
        fprintf(stderr, "Failed to stop container: %s\n", error_string(ret));
        container_free(container);
        return 1;
    }
    
    printf("Stopped: %s\n", name);
    container_free(container);
    return 0;
}

int cmd_rm(int argc, char **argv) {
    bool force = false;
    int start_idx = 0;
    
    /* Check for -f flag */
    if (argc > 0 && strcmp(argv[0], "-f") == 0) {
        force = true;
        start_idx = 1;
    }
    
    if (argc - start_idx < 1) {
        fprintf(stderr, "Usage: tinydocker rm [-f] CONTAINER\n");
        return 1;
    }
    
    for (int i = start_idx; i < argc; i++) {
        const char *name = argv[i];
        container_t *container = container_get(name);
        
        if (!container) {
            fprintf(stderr, "Error: Container '%s' not found\n", name);
            continue;
        }
        
        int ret = container_remove(container, force);
        if (ret != ERR_OK) {
            fprintf(stderr, "Failed to remove container '%s': %s\n",
                    name, error_string(ret));
            container_free(container);
            continue;
        }
        
        printf("Removed: %s\n", name);
        container_free(container);
    }
    
    return 0;
}

int cmd_images(int argc, char **argv) {
    int count;
    image_t **images = image_list(&count);
    
    if (count == 0) {
        printf("No images\n");
        return 0;
    }
    
    /* Print header */
    printf("%-30s %-15s %-20s\n", "NAME", "SIZE", "CREATED");
    printf("%-30s %-15s %-20s\n",
           "------------------------------", "---------------", "--------------------");
    
    /* Print images */
    for (int i = 0; i < count; i++) {
        if (images[i]) {
            /* Format time */
            char time_str[64];
            if (images[i]->created > 0) {
                strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S",
                        localtime(&images[i]->created));
            } else {
                strcpy(time_str, "Unknown");
            }
            
            printf("%-30s %-15s %-20s\n",
                   images[i]->name,
                   "-",  /* Size calculation not implemented */
                   time_str);
            
            image_free(images[i]);
        }
    }
    
    free(images);
    return 0;
}

int cmd_pull(int argc, char **argv) {
    if (argc < 1) {
        fprintf(stderr, "Usage: tinydocker pull IMAGE\n");
        return 1;
    }
    
    const char *image_ref = argv[0];
    
    /* Extract image name from reference */
    char image_name[MAX_IMAGE_NAME];
    const char *last_slash = strrchr(image_ref, '/');
    if (last_slash) {
        strncpy(image_name, last_slash + 1, sizeof(image_name) - 1);
    } else {
        strncpy(image_name, image_ref, sizeof(image_name) - 1);
    }
    
    /* Remove .tar extension if present */
    char *dot = strrchr(image_name, '.');
    if (dot && strcmp(dot, ".tar") == 0) {
        *dot = '\0';
    }
    
    printf("Pulling image: %s\n", image_ref);
    
    int ret = registry_pull(image_ref, image_name);
    if (ret < 0) {
        fprintf(stderr, "Failed to pull image\n");
        return 1;
    }
    
    printf("Successfully pulled: %s\n", image_name);
    return 0;
}

int cmd_exec(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: tinydocker exec CONTAINER COMMAND [ARG...]\n");
        return 1;
    }
    
    const char *name = argv[0];
    container_t *container = container_get(name);
    
    if (!container) {
        fprintf(stderr, "Error: Container '%s' not found\n", name);
        return 1;
    }
    
    /* Build command args */
    char **cmd_args = calloc(argc, sizeof(char *));
    for (int i = 1; i < argc; i++) {
        cmd_args[i - 1] = argv[i];
    }
    cmd_args[argc - 1] = NULL;
    
    int ret = container_exec(container, argv[1], cmd_args);
    
    free(cmd_args);
    container_free(container);
    
    return ret;
}

int cmd_logs(int argc, char **argv) {
    bool follow = false;
    int start_idx = 0;
    
    /* Check for -f flag */
    if (argc > 0 && strcmp(argv[0], "-f") == 0) {
        follow = true;
        start_idx = 1;
    }
    
    if (argc - start_idx < 1) {
        fprintf(stderr, "Usage: tinydocker logs [-f] CONTAINER\n");
        return 1;
    }
    
    const char *name = argv[start_idx];
    container_t *container = container_get(name);
    
    if (!container) {
        fprintf(stderr, "Error: Container '%s' not found\n", name);
        return 1;
    }
    
    int ret = container_logs(container, follow);
    
    container_free(container);
    return ret;
}

int cmd_version(int argc, char **argv) {
    printf("TinyDocker version %s\n", TINYDOCKER_VERSION);
    printf("A lightweight container runtime using Linux namespaces and cgroups\n");
    return 0;
}

int cmd_help(int argc, char **argv) {
    printf("TinyDocker - Lightweight Container Runtime\n\n");
    printf("Usage: tinydocker COMMAND [OPTIONS]\n\n");
    printf("Commands:\n");
    printf("  run       Create and start a new container\n");
    printf("  ps        List containers\n");
    printf("  stop      Stop a running container\n");
    printf("  rm        Remove a container\n");
    printf("  images    List images\n");
    printf("  pull      Pull an image from URL or import from tar\n");
    printf("  exec      Execute a command in a running container\n");
    printf("  logs      View container logs\n");
    printf("  version   Show version information\n");
    printf("  help      Show this help message\n");
    printf("\n");
    printf("Run 'tinydocker COMMAND --help' for more information on a command.\n");
    return 0;
}

int commands_execute(parsed_command_t *cmd) {
    switch (cmd->type) {
        case CMD_RUN:
            return cmd_run(cmd->argc, cmd->argv);
        case CMD_PS:
            return cmd_ps(cmd->argc, cmd->argv);
        case CMD_STOP:
            return cmd_stop(cmd->argc, cmd->argv);
        case CMD_RM:
            return cmd_rm(cmd->argc, cmd->argv);
        case CMD_IMAGES:
            return cmd_images(cmd->argc, cmd->argv);
        case CMD_PULL:
            return cmd_pull(cmd->argc, cmd->argv);
        case CMD_EXEC:
            return cmd_exec(cmd->argc, cmd->argv);
        case CMD_LOGS:
            return cmd_logs(cmd->argc, cmd->argv);
        case CMD_VERSION:
            return cmd_version(cmd->argc, cmd->argv);
        case CMD_HELP:
            return cmd_help(cmd->argc, cmd->argv);
        default:
            fprintf(stderr, "Unknown command. Run 'tinydocker help' for usage.\n");
            return 1;
    }
}

