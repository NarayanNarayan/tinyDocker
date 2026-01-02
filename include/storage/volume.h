#ifndef VOLUME_H
#define VOLUME_H

#include <time.h>

/* Volume types */
typedef enum {
    VOLUME_TYPE_BIND,
    VOLUME_TYPE_NAMED,
    VOLUME_TYPE_TMPFS
} volume_type_t;

/* Volume structure */
typedef struct volume {
    char name[MAX_CONTAINER_NAME];
    volume_type_t type;
    char source[MAX_PATH_LEN];
    char mountpoint[MAX_PATH_LEN];
    bool readonly;
    time_t created;
} volume_t;

/* Initialize volume system */
int volume_init(void);

/* Create named volume */
int volume_create(const char *name);

/* Get volume path */
int volume_get_path(const char *name, char *path, size_t size);

/* Remove volume */
int volume_remove(const char *name);

/* List all volumes */
volume_t **volume_list(int *count);

/* Check if volume exists */
bool volume_exists(const char *name);

/* Free volume structure */
void volume_free(volume_t *vol);

#endif /* VOLUME_H */

