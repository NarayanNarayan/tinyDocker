#ifndef MOUNT_NS_H
#define MOUNT_NS_H

#include <sys/mount.h>

/* Mount namespace setup */
int mount_setup(const char *rootfs);

/* Make mount private to prevent propagation */
int mount_make_private(const char *path);

/* Mount essential filesystems */
int mount_essential_fs(void);

/* Bind mount a directory */
int mount_bind(const char *source, const char *target, bool readonly);

/* Unmount a path */
int mount_unmount(const char *path, int flags);

#endif /* MOUNT_NS_H */

