#ifndef IMAGE_MANAGER_H
#define IMAGE_MANAGER_H

#include <stdbool.h>
#include <time.h>

/* Image structure */
struct image {
    char name[MAX_IMAGE_NAME];
    char id[65];  /* SHA256 hash */
    char **layers;
    int layer_count;
    size_t size;
    time_t created;
    char rootfs_path[MAX_PATH_LEN];
};

/* Initialize image system */
int image_init(void);

/* Pull/import image from tar archive */
int image_import(const char *tar_path, const char *name);

/* Create image from rootfs directory */
int image_create_from_rootfs(const char *rootfs_path, const char *name);

/* Get image by name */
image_t *image_get(const char *name);

/* List all images */
image_t **image_list(int *count);

/* Remove image */
int image_remove(const char *name);

/* Check if image exists */
bool image_exists(const char *name);

/* Free image structure */
void image_free(image_t *img);

#endif /* IMAGE_MANAGER_H */

