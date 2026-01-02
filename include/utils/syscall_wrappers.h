#ifndef SYSCALL_WRAPPERS_H
#define SYSCALL_WRAPPERS_H

#include <sys/types.h>
#include <sched.h>

/* Wrapper for pivot_root syscall */
int pivot_root_wrapper(const char *new_root, const char *put_old);

/* Wrapper for setns syscall */
int setns_wrapper(int fd, int nstype);

/* Create mount namespace and pivot root */
int setup_rootfs(const char *rootfs_path, const char *hostname);

/* Setup user namespace mappings */
int setup_uid_map(pid_t pid, int inside_id, int outside_id, int length);
int setup_gid_map(pid_t pid, int inside_id, int outside_id, int length);

/* Drop capabilities */
int drop_capabilities(void);

/* Set hostname */
int set_hostname(const char *hostname);

/* Setup proc filesystem */
int setup_proc(void);

/* Helper to create directory if it doesn't exist */
int mkdir_p(const char *path, mode_t mode);

/* Helper to write to a file */
int write_file(const char *path, const char *content);

/* Helper to read from a file */
ssize_t read_file(const char *path, char *buffer, size_t size);

#endif /* SYSCALL_WRAPPERS_H */

