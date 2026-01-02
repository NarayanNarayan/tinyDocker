#include "tinydocker.h"
#include <dirent.h>

int volume_init(void) {
    if (mkdir_p(VOLUMES_DIR, 0755) < 0 && errno != EEXIST) {
        LOG_ERROR("Failed to create volumes directory: %s", strerror(errno));
        return -1;
    }
    
    LOG_INFO("Volume system initialized");
    return 0;
}

int volume_create(const char *name) {
    char volume_path[MAX_PATH_LEN];
    
    snprintf(volume_path, sizeof(volume_path), "%s/%s", VOLUMES_DIR, name);
    
    if (access(volume_path, F_OK) == 0) {
        LOG_WARN("Volume %s already exists", name);
        return 0;
    }
    
    if (mkdir_p(volume_path, 0755) < 0) {
        LOG_ERROR("Failed to create volume directory: %s", strerror(errno));
        return -1;
    }
    
    /* Create metadata file */
    char metadata_path[MAX_PATH_LEN];
    snprintf(metadata_path, sizeof(metadata_path), "%s/.metadata", volume_path);
    
    FILE *f = fopen(metadata_path, "w");
    if (f) {
        fprintf(f, "name=%s\n", name);
        fprintf(f, "created=%ld\n", time(NULL));
        fclose(f);
    }
    
    LOG_INFO("Created volume: %s", name);
    return 0;
}

int volume_get_path(const char *name, char *path, size_t size) {
    snprintf(path, size, "%s/%s", VOLUMES_DIR, name);
    return 0;
}

int volume_remove(const char *name) {
    char volume_path[MAX_PATH_LEN];
    
    volume_get_path(name, volume_path, sizeof(volume_path));
    
    if (access(volume_path, F_OK) != 0) {
        LOG_ERROR("Volume %s does not exist", name);
        return -1;
    }
    
    /* Remove directory recursively */
    char cmd[MAX_CMD_LEN];
    snprintf(cmd, sizeof(cmd), "rm -rf %s", volume_path);
    if (system(cmd) != 0) {
        LOG_ERROR("Failed to remove volume directory");
        return -1;
    }
    
    LOG_INFO("Removed volume: %s", name);
    return 0;
}

volume_t **volume_list(int *count) {
    DIR *dir = opendir(VOLUMES_DIR);
    if (!dir) {
        *count = 0;
        return NULL;
    }
    
    /* Count volumes */
    int n = 0;
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_type == DT_DIR && 
            strcmp(entry->d_name, ".") != 0 && 
            strcmp(entry->d_name, "..") != 0) {
            n++;
        }
    }
    
    if (n == 0) {
        closedir(dir);
        *count = 0;
        return NULL;
    }
    
    /* Allocate array */
    volume_t **volumes = calloc(n, sizeof(volume_t *));
    if (!volumes) {
        closedir(dir);
        *count = 0;
        return NULL;
    }
    
    /* Fill array */
    rewinddir(dir);
    int i = 0;
    while ((entry = readdir(dir)) != NULL && i < n) {
        if (entry->d_type == DT_DIR && 
            strcmp(entry->d_name, ".") != 0 && 
            strcmp(entry->d_name, "..") != 0) {
            
            volume_t *vol = calloc(1, sizeof(volume_t));
            if (vol) {
                strncpy(vol->name, entry->d_name, sizeof(vol->name) - 1);
                vol->type = VOLUME_TYPE_NAMED;
                volume_get_path(entry->d_name, vol->source, sizeof(vol->source));
                volumes[i++] = vol;
            }
        }
    }
    
    closedir(dir);
    *count = i;
    return volumes;
}

bool volume_exists(const char *name) {
    char volume_path[MAX_PATH_LEN];
    volume_get_path(name, volume_path, sizeof(volume_path));
    return (access(volume_path, F_OK) == 0);
}

void volume_free(volume_t *vol) {
    if (vol) {
        free(vol);
    }
}

