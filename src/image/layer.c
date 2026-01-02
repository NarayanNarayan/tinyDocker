#include "tinydocker.h"

int layer_create(const char *layer_id, const char *source_path) {
    char layer_path[PATH_MAX];
    
    snprintf(layer_path, sizeof(layer_path), "%s/layers/%s", IMAGES_DIR, layer_id);
    
    if (mkdir_p(layer_path, 0755) < 0 && errno != EEXIST) {
        LOG_ERROR("Failed to create layer directory: %s", strerror(errno));
        return -1;
    }
    
    /* Copy source to layer */
    char cmd[MAX_CMD_LEN];
    snprintf(cmd, sizeof(cmd), "cp -a %s/* %s/", source_path, layer_path);
    if (system(cmd) != 0) {
        LOG_ERROR("Failed to copy layer content");
        return -1;
    }
    
    LOG_DEBUG("Created layer: %s", layer_id);
    return 0;
}

int layer_get_path(const char *layer_id, char *path, size_t size) {
    snprintf(path, size, "%s/layers/%s", IMAGES_DIR, layer_id);
    return 0;
}

bool layer_exists(const char *layer_id) {
    char layer_path[PATH_MAX];
    layer_get_path(layer_id, layer_path, sizeof(layer_path));
    return (access(layer_path, F_OK) == 0);
}

int layer_remove(const char *layer_id) {
    char layer_path[PATH_MAX];
    
    layer_get_path(layer_id, layer_path, sizeof(layer_path));
    
    /* Remove layer directory */
    char cmd[MAX_CMD_LEN];
    snprintf(cmd, sizeof(cmd), "rm -rf %s", layer_path);
    if (system(cmd) != 0) {
        LOG_ERROR("Failed to remove layer");
        return -1;
    }
    
    LOG_DEBUG("Removed layer: %s", layer_id);
    return 0;
}

