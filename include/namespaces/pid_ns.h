#ifndef PID_NS_H
#define PID_NS_H

#include <sys/types.h>

/* PID namespace setup (mostly handled by clone with CLONE_NEWPID) */
int pid_ns_init(void);

/* Check if we're PID 1 in namespace */
bool pid_ns_is_init(void);

/* Wait for all children in PID namespace */
int pid_ns_reap_zombies(void);

#endif /* PID_NS_H */

