# Control Groups (cgroups) in TinyDocker

## Overview

Control groups (cgroups) are a Linux kernel feature that limits, accounts for, and isolates resource usage (CPU, memory, disk I/O, network, etc.) of process groups.

TinyDocker uses **cgroup v2** (unified hierarchy) which simplifies the cgroup interface and provides better integration between controllers.

## Cgroup v2 Unified Hierarchy

Unlike cgroup v1 which had separate hierarchies for each controller, cgroup v2 has a single unified hierarchy:

```
/sys/fs/cgroup/
├── cgroup.controllers          # Available controllers
├── cgroup.subtree_control      # Enabled controllers for children
├── cgroup.procs                # PIDs in this cgroup
├── tinydocker/                 # TinyDocker root cgroup
│   ├── container1/
│   │   ├── cgroup.procs
│   │   ├── cpu.max
│   │   ├── cpu.weight
│   │   ├── memory.max
│   │   ├── io.max
│   │   └── pids.max
│   └── container2/
│       └── ...
└── ...
```

## Controllers

### 1. CPU Controller

**Purpose**: Control CPU time distribution

#### Files and Configuration

**cpu.weight** (relative shares):
```bash
# Set CPU weight (1-10000, default: 100)
echo "500" > /sys/fs/cgroup/tinydocker/container1/cpu.weight

# Container gets 500/total_weight of CPU time
```

**cpu.max** (absolute limits):
```bash
# Format: "$MAX $PERIOD"
# Allow 50ms of CPU time per 100ms period (50% CPU)
echo "50000 100000" > cpu.max

# Unlimited
echo "max 100000" > cpu.max
```

**cpu.stat** (statistics):
```bash
cat cpu.stat
# usage_usec 123456789
# user_usec 100000000
# system_usec 23456789
```

#### Implementation

```c
int cpu_set_limits(const char *container_name, const cgroup_limits_t *limits) {
    char path[PATH_MAX];
    
    // Set weight (relative shares)
    if (limits->cpu_shares > 0) {
        snprintf(path, sizeof(path), "%s/%s/cpu.weight", 
                 CGROUP_ROOT, container_name);
        // Convert shares (2-262144) to weight (1-10000)
        int64_t weight = (limits->cpu_shares * 10000) / 262144;
        write_file(path, weight);
    }
    
    // Set quota (absolute limit)
    if (limits->cpu_quota > 0) {
        snprintf(path, sizeof(path), "%s/%s/cpu.max", 
                 CGROUP_ROOT, container_name);
        char value[128];
        snprintf(value, sizeof(value), "%ld %ld", 
                 limits->cpu_quota, limits->cpu_period);
        write_file(path, value);
    }
    
    return 0;
}
```

### 2. Memory Controller

**Purpose**: Control memory usage

#### Files and Configuration

**memory.max** (hard limit):
```bash
# Set 512MB limit
echo "536870912" > memory.max

# Unlimited
echo "max" > memory.max
```

**memory.high** (soft limit):
```bash
# Set 256MB soft limit (throttling starts here)
echo "268435456" > memory.high
```

**memory.swap.max** (swap limit):
```bash
# Set 1GB swap limit
echo "1073741824" > memory.swap.max

# Disable swap
echo "0" > memory.swap.max
```

**memory.current** (current usage):
```bash
cat memory.current
# 104857600  (100MB currently used)
```

**memory.events** (OOM events):
```bash
cat memory.events
# low 0
# high 5
# max 2
# oom 0
# oom_kill 0
```

#### OOM (Out of Memory) Handling

When memory.max is exceeded:
1. Kernel tries to reclaim memory (page cache, swap)
2. If reclaim fails, OOM killer is invoked
3. OOM killer selects and kills a process

**Control OOM behavior**:
```bash
# Kill entire cgroup on OOM
echo "1" > memory.oom.group
```

#### Implementation

```c
int memory_set_limits(const char *container_name, const cgroup_limits_t *limits) {
    char path[PATH_MAX];
    
    // Hard limit
    if (limits->memory_limit > 0) {
        snprintf(path, sizeof(path), "%s/%s/memory.max", 
                 CGROUP_ROOT, container_name);
        char value[64];
        snprintf(value, sizeof(value), "%ld", limits->memory_limit);
        write_file(path, value);
    }
    
    // Soft limit
    if (limits->memory_soft_limit > 0) {
        snprintf(path, sizeof(path), "%s/%s/memory.high", 
                 CGROUP_ROOT, container_name);
        char value[64];
        snprintf(value, sizeof(value), "%ld", limits->memory_soft_limit);
        write_file(path, value);
    }
    
    return 0;
}
```

### 3. I/O Controller

**Purpose**: Control disk I/O bandwidth and IOPS

#### Files and Configuration

**io.weight** (relative I/O priority):
```bash
# Set I/O weight (1-10000, default: 100)
echo "500" > io.weight
```

**io.max** (absolute limits):
```bash
# Format: "$MAJ:$MIN rbps=$BPS wbps=$BPS riops=$IOPS wiops=$IOPS"
# Limit read/write bandwidth and IOPS for device 8:0
echo "8:0 rbps=10485760 wbps=10485760 riops=1000 wiops=1000" > io.max

# rbps: read bytes per second
# wbps: write bytes per second
# riops: read I/O operations per second
# wiops: write I/O operations per second
```

**io.stat** (statistics):
```bash
cat io.stat
# 8:0 rbytes=1048576 wbytes=2097152 rios=100 wios=200
```

#### Finding Device Numbers

```bash
# Find major:minor numbers
ls -l /dev/sda
# brw-rw---- 1 root disk 8, 0 Dec 30 10:00 /dev/sda
#                         ^  ^
#                       maj min

# Or use lsblk
lsblk
# NAME MAJ:MIN
# sda    8:0
```

#### Implementation

```c
int io_set_limits(const char *container_name, const cgroup_limits_t *limits) {
    char path[PATH_MAX];
    
    // Set bandwidth limits
    if (limits->io_read_bps > 0 || limits->io_write_bps > 0) {
        snprintf(path, sizeof(path), "%s/%s/io.max", 
                 CGROUP_ROOT, container_name);
        
        // Would need device major:minor - simplified here
        char value[256];
        snprintf(value, sizeof(value), "8:0 rbps=%ld wbps=%ld",
                 limits->io_read_bps, limits->io_write_bps);
        write_file(path, value);
    }
    
    return 0;
}
```

### 4. PIDs Controller

**Purpose**: Limit number of processes/threads

#### Files and Configuration

**pids.max**:
```bash
# Limit to 100 processes
echo "100" > pids.max

# Unlimited
echo "max" > pids.max
```

**pids.current**:
```bash
cat pids.current
# 42
```

**pids.events**:
```bash
cat pids.events
# max 0  # Number of times limit was hit
```

#### Implementation

```c
int pids_set_limit(const char *container_name, int64_t max_pids) {
    char path[PATH_MAX];
    
    snprintf(path, sizeof(path), "%s/%s/pids.max", 
             CGROUP_ROOT, container_name);
    
    char value[64];
    if (max_pids < 0) {
        snprintf(value, sizeof(value), "max");
    } else {
        snprintf(value, sizeof(value), "%ld", max_pids);
    }
    
    return write_file(path, value);
}
```

## Cgroup Management

### Creating a Cgroup

```c
int cgroup_create(const char *container_name, const cgroup_limits_t *limits) {
    char cgroup_path[PATH_MAX];
    
    // Create cgroup directory
    snprintf(cgroup_path, sizeof(cgroup_path), "%s/%s", 
             CGROUP_ROOT, container_name);
    
    if (mkdir(cgroup_path, 0755) < 0) {
        return -1;
    }
    
    // Apply limits
    cpu_set_limits(container_name, limits);
    memory_set_limits(container_name, limits);
    io_set_limits(container_name, limits);
    pids_set_limit(container_name, limits->pids_max);
    
    return 0;
}
```

### Adding Processes

```c
int cgroup_add_process(const char *container_name, pid_t pid) {
    char procs_path[PATH_MAX];
    
    snprintf(procs_path, sizeof(procs_path), "%s/%s/cgroup.procs",
             CGROUP_ROOT, container_name);
    
    char pid_str[32];
    snprintf(pid_str, sizeof(pid_str), "%d", pid);
    
    return write_file(procs_path, pid_str);
}
```

### Removing a Cgroup

```c
int cgroup_remove(const char *container_name) {
    char cgroup_path[PATH_MAX];
    
    snprintf(cgroup_path, sizeof(cgroup_path), "%s/%s",
             CGROUP_ROOT, container_name);
    
    // Can only remove empty cgroups
    return rmdir(cgroup_path);
}
```

## Enabling Controllers

To use controllers, they must be enabled in the parent cgroup:

```bash
# Enable controllers for child cgroups
echo "+cpu +memory +io +pids" > /sys/fs/cgroup/cgroup.subtree_control

# Check available controllers
cat /sys/fs/cgroup/cgroup.controllers
# cpu memory io pids

# Check enabled controllers for children
cat /sys/fs/cgroup/cgroup.subtree_control
# cpu memory io pids
```

In TinyDocker:
```c
int cgroup_init(void) {
    // Enable controllers at root
    const char *controllers = "+cpu +memory +io +pids";
    write_file("/sys/fs/cgroup/cgroup.subtree_control", controllers);
    
    // Create TinyDocker root cgroup
    mkdir(CGROUP_ROOT, 0755);
    
    return 0;
}
```

## Usage Examples

### Example 1: CPU-Limited Container

```bash
# Run with 50% CPU limit
tinydocker run -d --name cpu_limited \
  --cpu-shares 512 \
  --cpu-quota 50000 \
  --cpu-period 100000 \
  alpine stress --cpu 4

# Verify CPU usage stays around 50%
top -p $(pidof stress)
```

### Example 2: Memory-Limited Container

```bash
# Run with 512MB memory limit
tinydocker run -d --name mem_limited \
  --memory 512M \
  alpine stress --vm 1 --vm-bytes 1G

# Container will be OOM killed if it exceeds 512MB
```

### Example 3: Combined Limits

```bash
# Run with multiple resource limits
tinydocker run -d --name limited \
  --cpu-shares 512 \
  --memory 256M \
  --pids-limit 50 \
  alpine /bin/sh -c "while true; do echo hello; sleep 1; done"
```

## Monitoring Resource Usage

### CPU Usage

```bash
CGROUP="/sys/fs/cgroup/tinydocker/container1"

# Get CPU usage in microseconds
cat $CGROUP/cpu.stat
# usage_usec 1234567890

# Calculate CPU percentage
# (current_usage - previous_usage) / time_delta * 100
```

### Memory Usage

```bash
CGROUP="/sys/fs/cgroup/tinydocker/container1"

# Current memory usage
cat $CGROUP/memory.current
# 104857600  (100MB)

# Memory limit
cat $CGROUP/memory.max
# 536870912  (512MB)

# Memory statistics
cat $CGROUP/memory.stat
# anon 52428800
# file 52428800
# ...
```

### I/O Usage

```bash
CGROUP="/sys/fs/cgroup/tinydocker/container1"

# I/O statistics
cat $CGROUP/io.stat
# 8:0 rbytes=1048576 wbytes=2097152 rios=100 wios=200
```

### PIDs

```bash
CGROUP="/sys/fs/cgroup/tinydocker/container1"

# Current number of PIDs
cat $CGROUP/pids.current
# 42

# PIDs limit
cat $CGROUP/pids.max
# 100
```

## Cgroup v1 vs v2

| Feature | Cgroup v1 | Cgroup v2 |
|---------|-----------|-----------|
| Hierarchy | Multiple (per controller) | Single unified |
| Controllers | Separate trees | Single tree |
| Process Migration | Per-controller | Whole cgroup |
| Interface | Inconsistent | Consistent |
| Delegation | Limited | Better support |
| Performance | Good | Better |

## Common Issues

### Issue 1: Controllers Not Available

**Problem**: `No such file or directory` when writing to controller files

**Solution**:
```bash
# Check if cgroup v2 is mounted
mount | grep cgroup2

# Mount cgroup v2 if needed
mount -t cgroup2 none /sys/fs/cgroup

# Enable controllers
echo "+cpu +memory +io +pids" > /sys/fs/cgroup/cgroup.subtree_control
```

### Issue 2: Permission Denied

**Problem**: Cannot create cgroup or write to files

**Solution**:
- Run as root
- Check parent cgroup has controller enabled
- Verify SELinux/AppArmor permissions

### Issue 3: Cannot Remove Cgroup

**Problem**: `rmdir: Device or resource busy`

**Solution**:
```bash
# Cgroup must be empty
# Kill all processes first
cat /sys/fs/cgroup/tinydocker/container1/cgroup.procs | xargs kill

# Then remove
rmdir /sys/fs/cgroup/tinydocker/container1
```

## Best Practices

1. **Always set memory limits** to prevent containers from consuming all host memory
2. **Use cpu.weight** for relative shares, **cpu.max** for absolute limits
3. **Monitor cgroup.events** for limit violations
4. **Set pids.max** to prevent fork bombs
5. **Test limits** under load before production use
6. **Clean up cgroups** when containers are removed
7. **Use unified hierarchy** (cgroup v2) for new deployments

## References

- [Cgroup v2 Kernel Documentation](https://www.kernel.org/doc/html/latest/admin-guide/cgroup-v2.html)
- [Red Hat: Understanding Control Groups](https://access.redhat.com/documentation/en-us/red_hat_enterprise_linux/8/html/managing_monitoring_and_updating_the_kernel/using-cgroups-v2-to-control-distribution-of-cpu-time-for-applications_managing-monitoring-and-updating-the-kernel)
- [LWN: Control Groups v2](https://lwn.net/Articles/679786/)

