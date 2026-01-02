#include "tinydocker.h"
#include <dirent.h>
#include <openssl/sha.h>

int image_init(void) {
    /* Create images directory structure */
    if (mkdir_p(IMAGES_DIR, 0755) < 0 && errno != EEXIST) {
        LOG_ERROR("Failed to create images directory: %s", strerror(errno));
        return -1;
    }
    
    char layers_dir[PATH_MAX];
    snprintf(layers_dir, sizeof(layers_dir), "%s/layers", IMAGES_DIR);
    if (mkdir_p(layers_dir, 0755) < 0 && errno != EEXIST) {
        LOG_ERROR("Failed to create layers directory: %s", strerror(errno));
        return -1;
    }
    
    LOG_INFO("Image system initialized");
    return 0;
}

int image_create_from_rootfs(const char *rootfs_path, const char *name) {
    char image_path[PATH_MAX];
    char manifest_path[PATH_MAX];
    
    /* Create image directory */
    snprintf(image_path, sizeof(image_path), "%s/%s", IMAGES_DIR, name);
    if (mkdir_p(image_path, 0755) < 0 && errno != EEXIST) {
        LOG_ERROR("Failed to create image directory: %s", strerror(errno));
        return -1;
    }
    
    /* Copy rootfs */
    char dest_rootfs[PATH_MAX];
    snprintf(dest_rootfs, sizeof(dest_rootfs), "%s/rootfs", image_path);
    
    /* Use cp -a to copy rootfs */
    char cmd[MAX_CMD_LEN];
    snprintf(cmd, sizeof(cmd), "cp -a %s %s", rootfs_path, dest_rootfs);
    if (system(cmd) != 0) {
        LOG_ERROR("Failed to copy rootfs");
        return -1;
    }
    
    /* Create manifest */
    snprintf(manifest_path, sizeof(manifest_path), "%s/manifest.json", image_path);
    FILE *f = fopen(manifest_path, "w");
    if (!f) {
        LOG_ERROR("Failed to create manifest: %s", strerror(errno));
        return -1;
    }
    
    time_t now = time(NULL);
    fprintf(f, "{\n");
    fprintf(f, "  \"name\": \"%s\",\n", name);
    fprintf(f, "  \"created\": %ld,\n", now);
    fprintf(f, "  \"rootfs\": \"rootfs\"\n");
    fprintf(f, "}\n");
    fclose(f);
    
    LOG_INFO("Created image: %s", name);
    return 0;
}

int image_import(const char *tar_path, const char *name) {
    char image_path[PATH_MAX];
    char rootfs_path[PATH_MAX];
    
    /* Create image directory */
    snprintf(image_path, sizeof(image_path), "%s/%s", IMAGES_DIR, name);
    if (mkdir_p(image_path, 0755) < 0 && errno != EEXIST) {
        LOG_ERROR("Failed to create image directory: %s", strerror(errno));
        return -1;
    }
    
    /* Extract tar */
    snprintf(rootfs_path, sizeof(rootfs_path), "%s/rootfs", image_path);
    mkdir_p(rootfs_path, 0755);
    
    char cmd[MAX_CMD_LEN];
    snprintf(cmd, sizeof(cmd), "tar -xf %s -C %s", tar_path, rootfs_path);
    if (system(cmd) != 0) {
        LOG_ERROR("Failed to extract image tar");
        return -1;
    }
    
    LOG_INFO("Imported image from %s as %s", tar_path, name);
    return image_create_from_rootfs(rootfs_path, name);
}

image_t *image_get(const char *name) {
    char image_path[PATH_MAX];
    char manifest_path[PATH_MAX];
    
    snprintf(image_path, sizeof(image_path), "%s/%s", IMAGES_DIR, name);
    snprintf(manifest_path, sizeof(manifest_path), "%s/manifest.json", image_path);
    
    if (access(image_path, F_OK) != 0) {
        return NULL;
    }
    
    image_t *img = calloc(1, sizeof(image_t));
    if (!img) {
        return NULL;
    }
    
    strncpy(img->name, name, sizeof(img->name) - 1);
    snprintf(img->rootfs_path, sizeof(img->rootfs_path), "%s/rootfs", image_path);
    
    /* Try to read manifest */
    FILE *f = fopen(manifest_path, "r");
    if (f) {
        /* Simple parsing - in real implementation use proper JSON parser */
        char line[512];
        while (fgets(line, sizeof(line), f)) {
            if (strstr(line, "\"created\"")) {
                sscanf(line, "  \"created\": %ld", &img->created);
            }
        }
        fclose(f);
    }
    
    return img;
}

image_t **image_list(int *count) {
    DIR *dir = opendir(IMAGES_DIR);
    if (!dir) {
        *count = 0;
        return NULL;
    }
    
    /* Count images first */
    int n = 0;
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_type == DT_DIR && 
            strcmp(entry->d_name, ".") != 0 && 
            strcmp(entry->d_name, "..") != 0 &&
            strcmp(entry->d_name, "layers") != 0) {
            n++;
        }
    }
    
    if (n == 0) {
        closedir(dir);
        *count = 0;
        return NULL;
    }
    
    /* Allocate array */
    image_t **images = calloc(n, sizeof(image_t *));
    if (!images) {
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
            strcmp(entry->d_name, "..") != 0 &&
            strcmp(entry->d_name, "layers") != 0) {
            images[i] = image_get(entry->d_name);
            if (images[i]) {
                i++;
            }
        }
    }
    
    closedir(dir);
    *count = i;
    return images;
}

int image_remove(const char *name) {
    char image_path[PATH_MAX];
    snprintf(image_path, sizeof(image_path), "%s/%s", IMAGES_DIR, name);
    
    /* Remove directory recursively */
    char cmd[MAX_CMD_LEN];
    snprintf(cmd, sizeof(cmd), "rm -rf %s", image_path);
    if (system(cmd) != 0) {
        LOG_ERROR("Failed to remove image directory");
        return -1;
    }
    
    LOG_INFO("Removed image: %s", name);
    return 0;
}

bool image_exists(const char *name) {
    char image_path[PATH_MAX];
    snprintf(image_path, sizeof(image_path), "%s/%s/rootfs", IMAGES_DIR, name);
    return (access(image_path, F_OK) == 0);
}

void image_free(image_t *img) {
    if (img) {
        if (img->layers) {
            for (int i = 0; i < img->layer_count; i++) {
                free(img->layers[i]);
            }
            free(img->layers);
        }
        free(img);
    }
}

