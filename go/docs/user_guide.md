# TinyDocker User Guide

## Installation

### Prerequisites
- Linux system (kernel 4.0+)
- Go 1.21+
- Root privileges (for namespace/cgroup operations)
- Required kernel features:
  - Namespaces (PID, Mount, Network, UTS, IPC, User)
  - Cgroups v2
  - OverlayFS

### Build from Source

```bash
# Clone repository
cd go

# Build
make build

# Install (optional)
sudo make install

# Or just use the binary
sudo ./bin/tinydocker
```

### Initialize System

```bash
# Initialize TinyDocker (creates directories, networks)
sudo tinydocker init
```

## Basic Usage

### Running Containers

#### Simple Container
```bash
# Run a container
sudo tinydocker run --name my_container alpine /bin/sh
```

#### Detached Container
```bash
# Run in background
sudo tinydocker run -d --name background alpine /bin/sleep 300
```

#### Interactive Container
```bash
# Interactive with TTY
sudo tinydocker run -it --name interactive alpine /bin/sh
```

### Container Management

#### List Containers
```bash
# List running containers
sudo tinydocker ps

# List all containers
sudo tinydocker ps -a
```

#### Stop Container
```bash
sudo tinydocker stop my_container
```

#### Remove Container
```bash
# Remove stopped container
sudo tinydocker rm my_container

# Force remove running container
sudo tinydocker rm -f my_container
```

### Image Management

#### List Images
```bash
sudo tinydocker images
```

#### Import Image
```bash
# From local tar
sudo tinydocker pull /path/to/alpine.tar alpine

# From URL
sudo tinydocker pull http://example.com/alpine.tar.gz alpine
```

## Advanced Features

### Resource Limits

#### CPU Limits
```bash
sudo tinydocker run --cpu 512 --name limited alpine /workload
```

#### Memory Limits
```bash
# 512MB memory limit
sudo tinydocker run --memory 536870912 --name limited alpine /workload
```

#### PIDs Limit
```bash
# Max 100 processes
sudo tinydocker run --pids 100 --name limited alpine /workload
```

### Networking

#### Port Mapping
```bash
# Map host port 8080 to container port 80
sudo tinydocker run -p 8080:80/tcp --name web alpine /webserver
```

#### Custom IP (not yet supported, uses auto-allocation)
Containers automatically get IPs from the bridge network (172.17.0.0/16)

### Volumes and Mounts

#### Bind Mount
```bash
# Mount host directory into container
sudo tinydocker run -m /host/path:/container/path alpine /bin/sh
```

#### Read-Only Mount
```bash
sudo tinydocker run -m /host/path:/container/path:ro alpine /bin/sh
```

#### Named Volume
```bash
# Create and use named volume
sudo tinydocker run -m myvolume:/data alpine /bin/sh
```

### Environment Variables

```bash
sudo tinydocker run -e KEY1=value1 -e KEY2=value2 alpine env
```

### Working Directory

```bash
sudo tinydocker run -w /app alpine pwd
```

## Running the API Daemon

### Start Daemon
```bash
# Start on default port (8080)
sudo tinydocker daemon

# Custom port
sudo tinydocker daemon --listen 0.0.0.0:9000
```

### API Usage
See [API Reference](api.md) for full API documentation.

```bash
# List containers via API
curl http://localhost:8080/containers

# Create container via API
curl -X POST http://localhost:8080/containers/create \
  -H "Content-Type: application/json" \
  -d '{"name":"api_container","image":"alpine","command":"/bin/sleep","args":["300"]}'
```

## Examples

### Web Server Container
```bash
# Prepare rootfs with web server
# (Assumes you have an alpine rootfs with a web server)

# Run web server
sudo tinydocker run -d \
  --name webserver \
  -p 8080:80/tcp \
  -m /var/www:/usr/share/nginx/html:ro \
  alpine /usr/sbin/nginx -g 'daemon off;'

# Test
curl http://localhost:8080
```

### Multi-Container Setup
```bash
# Start database container
sudo tinydocker run -d \
  --name db \
  --memory 268435456 \
  alpine /bin/sleep 3600

# Start app container
sudo tinydocker run -d \
  --name app \
  -p 3000:3000/tcp \
  alpine /app/server

# Start proxy container
sudo tinydocker run -d \
  --name proxy \
  -p 80:80/tcp \
  alpine /usr/sbin/nginx
```

### Development Container
```bash
# Mount project directory
sudo tinydocker run -it \
  --name dev \
  -m $(pwd):/workspace \
  -w /workspace \
  alpine /bin/sh
```

## Troubleshooting

### Check Container Logs
```bash
# Logs are stored in container directory
sudo cat /var/lib/tinydocker/containers/my_container/container.log
```

### Debug Mode
```bash
# Enable debug logging
sudo tinydocker -d run alpine /bin/sh
```

### Common Issues

#### "Operation not permitted"
- Solution: Ensure you're running as root: `sudo tinydocker ...`

#### "Image not found"
- Solution: Import the image first: `sudo tinydocker pull /path/to/image.tar imagename`

#### "Network already exists"
- Solution: This is usually fine, the bridge network is reused

#### Container won't start
- Check: Kernel supports required features (namespaces, cgroups)
- Check: Image rootfs is valid
- Check: Command exists in container

### System Requirements Check
```bash
# Check namespace support
ls /proc/self/ns/

# Check cgroup v2
mount | grep cgroup2

# Check overlay support
modprobe overlay
```

## Best Practices

1. **Always use detached mode for long-running containers**: `-d` flag
2. **Set resource limits**: `--cpu`, `--memory`, `--pids`
3. **Use named containers**: `--name my_container`
4. **Clean up stopped containers**: `tinydocker rm`
5. **Use volumes for persistent data**: `-m volume:/data`
6. **Monitor logs**: Check `/var/lib/tinydocker/containers/{name}/container.log`

## Limitations

- **No OCI registry support**: Pull from tar files only
- **Basic networking**: Single bridge network
- **No container networking**: Containers can't communicate directly (use host network)
- **No exec support**: Can't exec into running container yet
- **No logs streaming**: Logs are file-based only
- **No resource monitoring**: No built-in stats command

## Next Steps

- Read [Architecture](architecture.md) to understand internals
- Check [API Reference](api.md) for programmatic access
- See [Development Guide](development.md) for contributing

