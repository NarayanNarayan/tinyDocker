#include "tinydocker.h"

bool registry_is_url(const char *ref) {
    return (strncmp(ref, "http://", 7) == 0 || 
            strncmp(ref, "https://", 8) == 0);
}

int registry_download(const char *url, const char *dest_path) {
    char cmd[MAX_CMD_LEN];
    
    /* Use wget or curl to download */
    if (access("/usr/bin/wget", X_OK) == 0) {
        snprintf(cmd, sizeof(cmd), "wget -q -O %s %s", dest_path, url);
    } else if (access("/usr/bin/curl", X_OK) == 0) {
        snprintf(cmd, sizeof(cmd), "curl -s -o %s %s", dest_path, url);
    } else {
        LOG_ERROR("Neither wget nor curl available for downloading");
        return -1;
    }
    
    LOG_INFO("Downloading %s...", url);
    if (system(cmd) != 0) {
        LOG_ERROR("Failed to download image");
        return -1;
    }
    
    return 0;
}

int registry_pull(const char *image_ref, const char *local_name) {
    char temp_path[PATH_MAX];
    
    if (registry_is_url(image_ref)) {
        /* Download to temporary location */
        snprintf(temp_path, sizeof(temp_path), "/tmp/tinydocker_image_%d.tar", 
                 getpid());
        
        if (registry_download(image_ref, temp_path) < 0) {
            return -1;
        }
        
        /* Import the downloaded tar */
        int ret = image_import(temp_path, local_name);
        
        /* Cleanup temp file */
        unlink(temp_path);
        
        return ret;
    } else {
        /* Assume it's a local tar file */
        return image_import(image_ref, local_name);
    }
}

