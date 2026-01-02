#ifndef OVERLAY_H
#define OVERLAY_H

/* Overlay mount configuration */
typedef struct overlay_config {
    char lowerdir[MAX_PATH_LEN];   /* Image layers (read-only) */
    char upperdir[MAX_PATH_LEN];   /* Container writable layer */
    char workdir[MAX_PATH_LEN];    /* Overlay work directory */
    char merged[MAX_PATH_LEN];     /* Merged mount point */
} overlay_config_t;

/* Create overlay mount for container */
int overlay_create(const char *container_name, const char *image_rootfs,
                   overlay_config_t *config);

/* Mount overlay filesystem */
int overlay_mount(const overlay_config_t *config);

/* Unmount overlay filesystem */
int overlay_unmount(const char *merged_path);

/* Cleanup overlay directories */
int overlay_cleanup(const overlay_config_t *config);

#endif /* OVERLAY_H */

