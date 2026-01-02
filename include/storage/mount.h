#ifndef MOUNT_H
#define MOUNT_H

/* Mount specification */
typedef struct mount_spec {
    char source[MAX_PATH_LEN];
    char target[MAX_PATH_LEN];
    volume_type_t type;
    bool readonly;
    struct mount_spec *next;
} mount_spec_t;

/* Add mount specification */
mount_spec_t *mount_spec_add(mount_spec_t *head, const char *source, 
                             const char *target, volume_type_t type, bool readonly);

/* Free mount specification list */
void mount_spec_free_all(mount_spec_t *head);

/* Apply all mounts to container */
int mount_apply_all(mount_spec_t *head, const char *rootfs);

/* Parse mount specification string (e.g., "/host/path:/container/path:ro") */
mount_spec_t *mount_parse_spec(const char *spec);

#endif /* MOUNT_H */

