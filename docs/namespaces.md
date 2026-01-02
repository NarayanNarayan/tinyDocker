# Linux Namespaces in TinyDocker

## Overview

Namespaces are a kernel feature that partitions kernel resources such that one set of processes sees one set of resources while another set of processes sees a different set of resources.

## Namespace Types

### 1. PID Namespace (CLONE_NEWPID)

**Purpose**: Isolate process IDs

**Behavior**:
- Container processes start with PID 1
- Processes can only see PIDs within their namespace
- Parent namespace can see child namespace PIDs

**Implementation**:
```c
// Clone with PID namespace
pid_t pid = clone(child_func, stack, CLONE_NEWPID | SIGCHLD, args);

// In child process:
printf("My PID: %d\n", getpid());  // Prints: My PID: 1
```

**Key Points**:
- PID 1 is special - must reap zombie children
- Killing PID 1 kills all processes in namespace
- `/proc` filesystem must be remounted to show correct PIDs

**Files**:
- `src/namespaces/pid_ns.c`
- `/proc/[pid]/ns/pid`

### 2. Mount Namespace (CLONE_NEWNS)

**Purpose**: Isolate filesystem mount points

**Behavior**:
- Container has its own mount table
- Mounts/unmounts don't affect other namespaces
- Allows private filesystem view via `pivot_root()`

**Implementation**:
```c
// Make mount namespace private
mount(NULL, "/", NULL, MS_REC | MS_PRIVATE, NULL);

// Pivot to new root
pivot_root(new_root, put_old);
chdir("/");
umount2(put_old, MNT_DETACH);

// Mount essential filesystems
mount("proc", "/proc", "proc", MS_NOSUID | MS_NOEXEC | MS_NODEV, NULL);
mount("sysfs", "/sys", "sysfs", MS_NOSUID | MS_NOEXEC | MS_NODEV, NULL);
mount("tmpfs", "/dev", "tmpfs", MS_NOSUID | MS_STRICTATIME, "mode=755");
```

**Mount Propagation**:
- **MS_PRIVATE**: Mounts are private (not propagated)
- **MS_SHARED**: Mounts are shared between namespaces
- **MS_SLAVE**: Receives propagation but doesn't send

**Key Points**:
- `pivot_root()` changes root filesystem
- Must mount `/proc` to get correct process info
- Essential device nodes must be created in `/dev`

**Files**:
- `src/namespaces/mount_ns.c`
- `/proc/[pid]/ns/mnt`
- `/proc/[pid]/mountinfo`

### 3. Network Namespace (CLONE_NEWNET)

**Purpose**: Isolate network stack

**Behavior**:
- Independent network interfaces
- Separate routing tables
- Isolated iptables rules
- Own port numbers

**Implementation**:
```c
// After clone, container has only loopback
// Setup loopback
int sock = socket(AF_INET, SOCK_DGRAM, 0);
struct ifreq ifr;
strcpy(ifr.ifr_name, "lo");
ioctl(sock, SIOCGIFFLAGS, &ifr);
ifr.ifr_flags |= IFF_UP | IFF_RUNNING;
ioctl(sock, SIOCSIFFLAGS, &ifr);

// Veth pair for connectivity (from host)
system("ip link add veth0 type veth peer name veth1");
system("ip link set veth1 netns [pid]");

// Inside container
system("ip addr add 172.17.0.2/16 dev veth1");
system("ip link set veth1 up");
system("ip route add default via 172.17.0.1");
```

**Network Connectivity**:
```
Container netns ←→ Veth Pair ←→ Bridge ←→ Host Network
    [eth0]           [veth]     [br0]      [eth0]
```

**Key Points**:
- New namespace starts with only loopback
- Veth pairs connect namespaces
- NAT required for external connectivity

**Files**:
- `src/namespaces/net_ns.c`
- `src/network/veth.c`
- `/proc/[pid]/ns/net`

### 4. UTS Namespace (CLONE_NEWUTS)

**Purpose**: Isolate hostname and domain name

**Behavior**:
- Independent hostname
- Independent domain name
- Visible in `uname()` system call

**Implementation**:
```c
// Set hostname
sethostname("mycontainer", 11);

// Set domain name
setdomainname("local", 5);

// Verify
char hostname[256];
gethostname(hostname, sizeof(hostname));
printf("Hostname: %s\n", hostname);
```

**Key Points**:
- Simple namespace, easy to understand
- Useful for container identification
- Visible in shell prompt

**Files**:
- `src/namespaces/uts_ns.c`
- `/proc/[pid]/ns/uts`

### 5. IPC Namespace (CLONE_NEWIPC)

**Purpose**: Isolate System V IPC and POSIX message queues

**Behavior**:
- Separate System V semaphores
- Separate System V message queues
- Separate System V shared memory
- Separate POSIX message queues

**Implementation**:
```c
// Create semaphore in namespace
key_t key = ftok("/tmp/test", 'S');
int semid = semget(key, 1, IPC_CREAT | 0666);

// Not visible in other namespaces
```

**IPC Objects**:
- **Semaphores**: `/proc/sysvipc/sem`
- **Message Queues**: `/proc/sysvipc/msg`
- **Shared Memory**: `/proc/sysvipc/shm`
- **POSIX MQ**: `/dev/mqueue/`

**Key Points**:
- Prevents IPC-based attacks between containers
- Rarely used by applications anymore
- Included for completeness

**Files**:
- `src/namespaces/ipc_ns.c`
- `/proc/[pid]/ns/ipc`

### 6. User Namespace (CLONE_NEWUSER)

**Purpose**: Isolate UIDs and GIDs

**Behavior**:
- Map UIDs/GIDs between namespaces
- Root in container can map to non-root on host
- Enables rootless containers

**Implementation**:
```c
// Create user namespace
pid_t pid = clone(child_func, stack, CLONE_NEWUSER | SIGCHLD, args);

// Map UIDs (from parent)
char uid_map[256];
snprintf(uid_map, sizeof(uid_map), "/proc/%d/uid_map", pid);
FILE *f = fopen(uid_map, "w");
fprintf(f, "0 1000 1\n");  // Map container root (0) to host user 1000
fclose(f);

// Disable setgroups
snprintf(setgroups_path, sizeof(setgroups_path), "/proc/%d/setgroups", pid);
f = fopen(setgroups_path, "w");
fprintf(f, "deny\n");
fclose(f);

// Map GIDs
snprintf(gid_map, sizeof(gid_map), "/proc/%d/gid_map", pid);
f = fopen(gid_map, "w");
fprintf(f, "0 1000 1\n");
fclose(f);
```

**UID/GID Mapping Format**:
```
<inside_id> <outside_id> <length>

Example:
0 1000 1      # Map container UID 0 to host UID 1000 (length 1)
0 1000 1000   # Map container UIDs 0-999 to host UIDs 1000-1999
```

**Key Points**:
- Most complex namespace to setup
- Requires careful UID/GID mapping
- Must write to uid_map and gid_map
- Must disable setgroups before mapping GIDs
- Enables true rootless containers

**Files**:
- `src/namespaces/user_ns.c`
- `/proc/[pid]/ns/user`
- `/proc/[pid]/uid_map`
- `/proc/[pid]/gid_map`

## Namespace Management

### Creating Namespaces

Three system calls create/manage namespaces:

#### 1. clone()
```c
// Create new process with new namespaces
int flags = CLONE_NEWPID | CLONE_NEWNS | CLONE_NEWNET | 
            CLONE_NEWUTS | CLONE_NEWIPC | CLONE_NEWUSER;
pid_t pid = clone(child_func, stack_top, flags | SIGCHLD, args);
```

#### 2. unshare()
```c
// Move current process to new namespaces
unshare(CLONE_NEWNS | CLONE_NEWNET);
```

#### 3. setns()
```c
// Join existing namespace
int fd = open("/proc/1234/ns/net", O_RDONLY);
setns(fd, CLONE_NEWNET);
close(fd);
```

### Entering Namespaces

To execute a command in a running container:

```c
int ns_enter(pid_t pid, int nstype) {
    char ns_path[256];
    const char *ns_name;
    
    // Map namespace type to name
    switch (nstype) {
        case CLONE_NEWPID: ns_name = "pid"; break;
        case CLONE_NEWNS:  ns_name = "mnt"; break;
        case CLONE_NEWNET: ns_name = "net"; break;
        // ...
    }
    
    // Open namespace file descriptor
    snprintf(ns_path, sizeof(ns_path), "/proc/%d/ns/%s", pid, ns_name);
    int fd = open(ns_path, O_RDONLY);
    
    // Enter namespace
    setns(fd, nstype);
    close(fd);
    
    return 0;
}
```

## Namespace Persistence

Namespaces exist as long as:
1. At least one process is in the namespace, OR
2. A file descriptor to `/proc/[pid]/ns/*` is open, OR
3. The namespace is bind-mounted

**Keeping namespace alive**:
```bash
# Bind mount namespace
touch /var/run/netns/mynet
mount --bind /proc/1234/ns/net /var/run/netns/mynet

# Later, enter it
ip netns exec mynet bash
```

## Common Patterns

### Pattern 1: Full Container Isolation
```c
int flags = CLONE_NEWPID | CLONE_NEWNS | CLONE_NEWNET |
            CLONE_NEWUTS | CLONE_NEWIPC | CLONE_NEWUSER;
clone(container_init, stack, flags | SIGCHLD, args);
```

### Pattern 2: Shared Network
```c
// Don't use CLONE_NEWNET - share host network
int flags = CLONE_NEWPID | CLONE_NEWNS | CLONE_NEWUTS | CLONE_NEWIPC;
clone(container_init, stack, flags | SIGCHLD, args);
```

### Pattern 3: Privileged Container
```c
// Skip user namespace, run as root
int flags = CLONE_NEWPID | CLONE_NEWNS | CLONE_NEWNET |
            CLONE_NEWUTS | CLONE_NEWIPC;
clone(container_init, stack, flags | SIGCHLD, args);
```

## Debugging Namespaces

### View Process Namespaces
```bash
ls -l /proc/$$/ns/
# lrwxrwxrwx 1 root root 0 Dec 30 10:00 ipc -> 'ipc:[4026531839]'
# lrwxrwxrwx 1 root root 0 Dec 30 10:00 mnt -> 'mnt:[4026531840]'
# lrwxrwxrwx 1 root root 0 Dec 30 10:00 net -> 'net:[4026531992]'
# ...
```

### Enter Namespace
```bash
nsenter -t [pid] -n -m -p  # Enter net, mount, pid namespaces
```

### View Network Namespace
```bash
ip netns list
ip netns exec [namespace] ip addr
```

## Security Considerations

1. **PID Namespace**: PID 1 must handle signals properly
2. **Mount Namespace**: Ensure mount propagation is private
3. **Network Namespace**: Prevent namespace escape via netlink
4. **User Namespace**: Carefully map UIDs to prevent privilege escalation
5. **All Namespaces**: Check for kernel vulnerabilities (e.g., CVE-2016-5195)

## Performance Impact

- **PID**: Negligible overhead
- **Mount**: Minimal overhead, except pivot_root
- **Network**: 2-5% overhead from veth pairs
- **UTS**: Negligible overhead
- **IPC**: Negligible overhead
- **User**: Small overhead for UID/GID translation

## References

- [namespaces(7) man page](https://man7.org/linux/man-pages/man7/namespaces.7.html)
- [Linux Kernel Namespace Documentation](https://www.kernel.org/doc/html/latest/admin-guide/namespaces/index.html)
- [LWN: Namespaces in operation](https://lwn.net/Articles/531114/)

