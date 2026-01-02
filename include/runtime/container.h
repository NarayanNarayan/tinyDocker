#ifndef CONTAINER_H
#define CONTAINER_H

#include <sys/types.h>
#include <time.h>

/* Container structure */
struct container {
    char name[MAX_CONTAINER_NAME];
    char id[65];
    char image[MAX_IMAGE_NAME];
    pid_t pid;
    container_state_t state;
    time_t created;
    time_t started;
    int exit_code;
    
    /* Paths */
    char rootfs[MAX_PATH_LEN];
    char log_path[MAX_PATH_LEN];
    
    /* Configuration */
    container_config_t *config;
    
    /* Overlay */
    overlay_config_t overlay;
};

/* Create and start container */
int container_create(const container_config_t *config, container_t **out_container);

/* Start an existing container */
int container_start(container_t *container);

/* Stop container */
int container_stop(container_t *container, int timeout);

/* Remove container */
int container_remove(container_t *container, bool force);

/* Get container by name */
container_t *container_get(const char *name);

/* List all containers */
container_t **container_list(int *count);

/* Wait for container to exit */
int container_wait(container_t *container);

/* Execute command in running container */
int container_exec(container_t *container, const char *cmd, char **args);

/* Get container logs */
int container_logs(container_t *container, bool follow);

/* Save container state to disk */
int container_save_state(container_t *container);

/* Load container state from disk */
container_t *container_load_state(const char *name);

/* Free container structure */
void container_free(container_t *container);

#endif /* CONTAINER_H */

