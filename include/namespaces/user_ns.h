#ifndef USER_NS_H
#define USER_NS_H

#include <sys/types.h>

/* User namespace setup */
int user_ns_setup(pid_t pid, uid_t uid_inside, uid_t uid_outside, 
                  gid_t gid_inside, gid_t gid_outside);

/* Setup UID mapping */
int user_ns_map_uid(pid_t pid, uid_t inside_id, uid_t outside_id, size_t length);

/* Setup GID mapping */
int user_ns_map_gid(pid_t pid, gid_t inside_id, gid_t outside_id, size_t length);

/* Check if user namespace is supported */
bool user_ns_supported(void);

#endif /* USER_NS_H */

