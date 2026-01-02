#include "tinydocker.h"
#include <sys/capability.h>
#include <linux/capability.h>
#include <sys/prctl.h>

int pivot_root_wrapper(const char *new_root, const char *put_old) {
    return syscall(SYS_pivot_root, new_root, put_old);
}

int setns_wrapper(int fd, int nstype) {
    return syscall(SYS_setns, fd, nstype);
}

int setup_uid_map(pid_t pid, int inside_id, int outside_id, int length) {
    char path[256];
    char content[256];
    
    snprintf(path, sizeof(path), "/proc/%d/uid_map", pid);
    snprintf(content, sizeof(content), "%d %d %d", inside_id, outside_id, length);
    
    return write_file(path, content);
}

int setup_gid_map(pid_t pid, int inside_id, int outside_id, int length) {
    char path[256];
    char content[256];
    
    /* Disable setgroups first */
    snprintf(path, sizeof(path), "/proc/%d/setgroups", pid);
    if (write_file(path, "deny") < 0) {
        LOG_WARN("Failed to write to setgroups (may not exist on older kernels)");
    }
    
    snprintf(path, sizeof(path), "/proc/%d/gid_map", pid);
    snprintf(content, sizeof(content), "%d %d %d", inside_id, outside_id, length);
    
    return write_file(path, content);
}

int drop_capabilities(void) {
    /* Set no-new-privs flag */
    if (prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) < 0) {
        LOG_ERROR("Failed to set no-new-privs: %s", strerror(errno));
        return -1;
    }
    
    /* Drop all capabilities except essential ones */
    cap_t caps = cap_init();
    if (!caps) {
        LOG_ERROR("Failed to initialize capabilities");
        return -1;
    }
    
    if (cap_set_proc(caps) < 0) {
        LOG_ERROR("Failed to set capabilities: %s", strerror(errno));
        cap_free(caps);
        return -1;
    }
    
    cap_free(caps);
    return 0;
}

int set_hostname(const char *hostname) {
    if (sethostname(hostname, strlen(hostname)) < 0) {
        LOG_ERROR("Failed to set hostname: %s", strerror(errno));
        return -1;
    }
    return 0;
}

int setup_proc(void) {
    /* Unmount old proc if exists */
    umount2("/proc", MNT_DETACH);
    
    /* Mount new proc */
    if (mount("proc", "/proc", "proc", 0, NULL) < 0) {
        LOG_ERROR("Failed to mount /proc: %s", strerror(errno));
        return -1;
    }
    
    return 0;
}

int setup_rootfs(const char *rootfs_path, const char *hostname) {
    char put_old[PATH_MAX];
    
    /* Create mount point for old root */
    snprintf(put_old, sizeof(put_old), "%s/.pivot_root", rootfs_path);
    mkdir_p(put_old, 0755);
    
    /* Mount rootfs as bind mount first */
    if (mount(rootfs_path, rootfs_path, NULL, MS_BIND | MS_REC, NULL) < 0) {
        LOG_ERROR("Failed to bind mount rootfs: %s", strerror(errno));
        return -1;
    }
    
    /* Change directory to new root */
    if (chdir(rootfs_path) < 0) {
        LOG_ERROR("Failed to chdir to rootfs: %s", strerror(errno));
        return -1;
    }
    
    /* Pivot root */
    if (pivot_root_wrapper(".", put_old + strlen(rootfs_path)) < 0) {
        LOG_ERROR("Failed to pivot_root: %s", strerror(errno));
        return -1;
    }
    
    /* Change to new root */
    if (chdir("/") < 0) {
        LOG_ERROR("Failed to chdir to /: %s", strerror(errno));
        return -1;
    }
    
    /* Unmount old root */
    if (umount2("/.pivot_root", MNT_DETACH) < 0) {
        LOG_WARN("Failed to unmount old root: %s", strerror(errno));
    }
    
    /* Remove old root directory */
    rmdir("/.pivot_root");
    
    /* Setup proc */
    setup_proc();
    
    /* Set hostname if provided */
    if (hostname) {
        set_hostname(hostname);
    }
    
    return 0;
}

int mkdir_p(const char *path, mode_t mode) {
    char tmp[PATH_MAX];
    char *p = NULL;
    size_t len;
    
    snprintf(tmp, sizeof(tmp), "%s", path);
    len = strlen(tmp);
    
    if (tmp[len - 1] == '/') {
        tmp[len - 1] = 0;
    }
    
    for (p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = 0;
            if (mkdir(tmp, mode) < 0 && errno != EEXIST) {
                return -1;
            }
            *p = '/';
        }
    }
    
    if (mkdir(tmp, mode) < 0 && errno != EEXIST) {
        return -1;
    }
    
    return 0;
}

int write_file(const char *path, const char *content) {
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) {
        return -1;
    }
    
    size_t len = strlen(content);
    ssize_t written = write(fd, content, len);
    close(fd);
    
    return (written == (ssize_t)len) ? 0 : -1;
}

ssize_t read_file(const char *path, char *buffer, size_t size) {
    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        return -1;
    }
    
    ssize_t bytes_read = read(fd, buffer, size - 1);
    close(fd);
    
    if (bytes_read > 0) {
        buffer[bytes_read] = '\0';
    }
    
    return bytes_read;
}

