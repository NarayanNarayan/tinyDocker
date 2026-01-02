#ifndef LAYER_H
#define LAYER_H

#include <stddef.h>

/* Layer structure */
typedef struct layer {
    char id[65];
    char path[MAX_PATH_LEN];
    size_t size;
} layer_t;

/* Create a new layer */
int layer_create(const char *layer_id, const char *source_path);

/* Get layer path */
int layer_get_path(const char *layer_id, char *path, size_t size);

/* Check if layer exists */
bool layer_exists(const char *layer_id);

/* Remove layer */
int layer_remove(const char *layer_id);

#endif /* LAYER_H */

