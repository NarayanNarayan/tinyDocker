#include "tinydocker.h"

mount_spec_t *mount_spec_add(mount_spec_t *head, const char *source, 
                             const char *target, volume_type_t type, bool readonly) {
    mount_spec_t *spec = calloc(1, sizeof(mount_spec_t));
    if (!spec) {
        return head;
    }
    
    strncpy(spec->source, source, sizeof(spec->source) - 1);
    strncpy(spec->target, target, sizeof(spec->target) - 1);
    spec->type = type;
    spec->readonly = readonly;
    spec->next = head;
    
    return spec;
}

void mount_spec_free_all(mount_spec_t *head) {
    mount_spec_t *current = head;
    while (current) {
        mount_spec_t *next = current->next;
        free(current);
        current = next;
    }
}

int mount_apply_all(mount_spec_t *head, const char *rootfs) {
    mount_spec_t *current = head;
    
    while (current) {
        char target_path[MAX_PATH_LEN];
        
        /* Build full target path inside rootfs */
        if (current->target[0] == '/') {
            snprintf(target_path, sizeof(target_path), "%s%s", 
                     rootfs, current->target);
        } else {
            snprintf(target_path, sizeof(target_path), "%s/%s", 
                     rootfs, current->target);
        }
        
        /* Create target directory */
        mkdir_p(target_path, 0755);
        
        /* Apply mount based on type */
        switch (current->type) {
            case VOLUME_TYPE_BIND:
                if (mount_bind(current->source, target_path, current->readonly) < 0) {
                    LOG_ERROR("Failed to bind mount %s to %s", 
                              current->source, target_path);
                    return -1;
                }
                break;
                
            case VOLUME_TYPE_NAMED:
                /* Named volumes are in /var/lib/tinydocker/volumes/ */
                char volume_path[MAX_PATH_LEN];
                volume_get_path(current->source, volume_path, sizeof(volume_path));
                
                if (!volume_exists(current->source)) {
                    LOG_INFO("Creating volume: %s", current->source);
                    volume_create(current->source);
                }
                
                if (mount_bind(volume_path, target_path, current->readonly) < 0) {
                    LOG_ERROR("Failed to mount volume %s", current->source);
                    return -1;
                }
                break;
                
            case VOLUME_TYPE_TMPFS:
                if (mount("tmpfs", target_path, "tmpfs", 0, "size=64M") < 0) {
                    LOG_ERROR("Failed to mount tmpfs at %s: %s", 
                              target_path, strerror(errno));
                    return -1;
                }
                break;
        }
        
        LOG_DEBUG("Mounted %s to %s (%s)", current->source, target_path,
                  current->readonly ? "ro" : "rw");
        
        current = current->next;
    }
    
    return 0;
}

mount_spec_t *mount_parse_spec(const char *spec) {
    char *spec_copy = strdup(spec);
    if (!spec_copy) {
        return NULL;
    }
    
    char *source = spec_copy;
    char *target = NULL;
    char *options = NULL;
    bool readonly = false;
    volume_type_t type = VOLUME_TYPE_BIND;
    
    /* Parse format: source:target[:options] */
    char *colon1 = strchr(source, ':');
    if (colon1) {
        *colon1 = '\0';
        target = colon1 + 1;
        
        char *colon2 = strchr(target, ':');
        if (colon2) {
            *colon2 = '\0';
            options = colon2 + 1;
            
            if (strstr(options, "ro")) {
                readonly = true;
            }
        }
    } else {
        /* No colon, assume source == target */
        target = source;
    }
    
    /* Determine type - if source doesn't start with '/', it's a named volume */
    if (source[0] != '/') {
        type = VOLUME_TYPE_NAMED;
    }
    
    mount_spec_t *mount_spec = mount_spec_add(NULL, source, target, type, readonly);
    
    free(spec_copy);
    return mount_spec;
}

