#include "tinydocker.h"

int mount_setup(const char *rootfs) {
    LOG_INFO("Setting up mount namespace with rootfs: %s", rootfs);
    
    /* Make current mount namespace private */
    if (mount(NULL, "/", NULL, MS_REC | MS_PRIVATE, NULL) < 0) {
        LOG_ERROR("Failed to make / private: %s", strerror(errno));
        return -1;
    }
    
    /* Setup rootfs and pivot */
    if (setup_rootfs(rootfs, NULL) < 0) {
        return -1;
    }
    
    /* Mount essential filesystems */
    if (mount_essential_fs() < 0) {
        return -1;
    }
    
    LOG_INFO("Mount namespace setup complete");
    return 0;
}

int mount_make_private(const char *path) {
    if (mount(NULL, path, NULL, MS_REC | MS_PRIVATE, NULL) < 0) {
        LOG_ERROR("Failed to make %s private: %s", path, strerror(errno));
        return -1;
    }
    return 0;
}

int mount_essential_fs(void) {
    /* Mount /proc if not already mounted */
    mkdir_p("/proc", 0755);
    if (mount("proc", "/proc", "proc", MS_NOSUID | MS_NOEXEC | MS_NODEV, NULL) < 0) {
        if (errno != EBUSY) {
            LOG_WARN("Failed to mount /proc: %s", strerror(errno));
        }
    }
    
    /* Mount /sys */
    mkdir_p("/sys", 0755);
    if (mount("sysfs", "/sys", "sysfs", MS_NOSUID | MS_NOEXEC | MS_NODEV, NULL) < 0) {
        if (errno != EBUSY) {
            LOG_WARN("Failed to mount /sys: %s", strerror(errno));
        }
    }
    
    /* Mount /dev */
    mkdir_p("/dev", 0755);
    if (mount("tmpfs", "/dev", "tmpfs", MS_NOSUID | MS_STRICTATIME, "mode=755,size=65536k") < 0) {
        if (errno != EBUSY) {
            LOG_WARN("Failed to mount /dev: %s", strerror(errno));
        }
    }
    
    /* Create essential /dev nodes */
    mkdir_p("/dev/pts", 0755);
    if (mount("devpts", "/dev/pts", "devpts", MS_NOSUID | MS_NOEXEC, "newinstance,ptmxmode=0666") < 0) {
        if (errno != EBUSY) {
            LOG_WARN("Failed to mount /dev/pts: %s", strerror(errno));
        }
    }
    
    /* Mount /dev/shm */
    mkdir_p("/dev/shm", 01777);
    if (mount("tmpfs", "/dev/shm", "tmpfs", MS_NOSUID | MS_NODEV, "mode=1777,size=65536k") < 0) {
        if (errno != EBUSY) {
            LOG_WARN("Failed to mount /dev/shm: %s", strerror(errno));
        }
    }
    
    /* Create essential device nodes */
    mknod("/dev/null", S_IFCHR | 0666, makedev(1, 3));
    mknod("/dev/zero", S_IFCHR | 0666, makedev(1, 5));
    mknod("/dev/full", S_IFCHR | 0666, makedev(1, 7));
    mknod("/dev/random", S_IFCHR | 0666, makedev(1, 8));
    mknod("/dev/urandom", S_IFCHR | 0666, makedev(1, 9));
    mknod("/dev/tty", S_IFCHR | 0666, makedev(5, 0));
    
    /* Create symlinks */
    symlink("/proc/self/fd", "/dev/fd");
    symlink("/proc/self/fd/0", "/dev/stdin");
    symlink("/proc/self/fd/1", "/dev/stdout");
    symlink("/proc/self/fd/2", "/dev/stderr");
    symlink("/dev/pts/ptmx", "/dev/ptmx");
    
    return 0;
}

int mount_bind(const char *source, const char *target, bool readonly) {
    unsigned long flags = MS_BIND | MS_REC;
    
    /* Create target directory if needed */
    mkdir_p(target, 0755);
    
    /* Bind mount */
    if (mount(source, target, NULL, flags, NULL) < 0) {
        LOG_ERROR("Failed to bind mount %s to %s: %s", source, target, strerror(errno));
        return -1;
    }
    
    /* Remount readonly if requested */
    if (readonly) {
        flags |= MS_REMOUNT | MS_RDONLY;
        if (mount(source, target, NULL, flags, NULL) < 0) {
            LOG_ERROR("Failed to remount %s readonly: %s", target, strerror(errno));
            return -1;
        }
    }
    
    LOG_DEBUG("Bind mounted %s to %s%s", source, target, readonly ? " (ro)" : "");
    return 0;
}

int mount_unmount(const char *path, int flags) {
    if (umount2(path, flags) < 0) {
        if (errno != EINVAL && errno != ENOENT) {
            LOG_ERROR("Failed to unmount %s: %s", path, strerror(errno));
            return -1;
        }
    }
    return 0;
}

