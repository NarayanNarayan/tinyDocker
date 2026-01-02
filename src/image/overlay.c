#include "tinydocker.h"

int overlay_create(const char *container_name, const char *image_rootfs,
                   overlay_config_t *config) {
    char container_path[PATH_MAX];
    
    snprintf(container_path, sizeof(container_path), 
             "%s/%s", CONTAINERS_DIR, container_name);
    
    /* Set up paths */
    strncpy(config->lowerdir, image_rootfs, sizeof(config->lowerdir) - 1);
    snprintf(config->upperdir, sizeof(config->upperdir), 
             "%s/upper", container_path);
    snprintf(config->workdir, sizeof(config->workdir), 
             "%s/work", container_path);
    snprintf(config->merged, sizeof(config->merged), 
             "%s/merged", container_path);
    
    /* Create directories */
    if (mkdir_p(config->upperdir, 0755) < 0) {
        LOG_ERROR("Failed to create upperdir: %s", strerror(errno));
        return -1;
    }
    
    if (mkdir_p(config->workdir, 0755) < 0) {
        LOG_ERROR("Failed to create workdir: %s", strerror(errno));
        return -1;
    }
    
    if (mkdir_p(config->merged, 0755) < 0) {
        LOG_ERROR("Failed to create merged: %s", strerror(errno));
        return -1;
    }
    
    LOG_DEBUG("Created overlay directories for %s", container_name);
    return 0;
}

int overlay_mount(const overlay_config_t *config) {
    char options[MAX_PATH_LEN * 4];
    
    snprintf(options, sizeof(options),
             "lowerdir=%s,upperdir=%s,workdir=%s",
             config->lowerdir, config->upperdir, config->workdir);
    
    if (mount("overlay", config->merged, "overlay", 0, options) < 0) {
        LOG_ERROR("Failed to mount overlay: %s", strerror(errno));
        LOG_ERROR("Options: %s", options);
        return -1;
    }
    
    LOG_DEBUG("Mounted overlay at %s", config->merged);
    return 0;
}

int overlay_unmount(const char *merged_path) {
    if (umount2(merged_path, MNT_DETACH) < 0) {
        if (errno != EINVAL && errno != ENOENT) {
            LOG_ERROR("Failed to unmount overlay: %s", strerror(errno));
            return -1;
        }
    }
    
    LOG_DEBUG("Unmounted overlay from %s", merged_path);
    return 0;
}

int overlay_cleanup(const overlay_config_t *config) {
    /* Unmount first */
    overlay_unmount(config->merged);
    
    /* Remove directories - they'll be removed with container directory */
    
    return 0;
}

