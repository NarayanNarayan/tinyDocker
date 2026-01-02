# TinyDocker REST API Reference

## Base URL
```
http://localhost:8080
```

## Authentication
No authentication required (development version)

## Endpoints

### Containers

#### List Containers
```
GET /containers
```

**Response:**
```json
[
  {
    "id": "abc123def456",
    "name": "my_container",
    "image": "alpine",
    "state": "running",
    "created": "2024-01-15T10:00:00Z",
    "ip_address": "172.17.0.2"
  }
]
```

#### Create Container
```
POST /containers/create
Content-Type: application/json
```

**Request Body:**
```json
{
  "name": "my_container",
  "image": "alpine",
  "command": "/bin/sh",
  "args": ["-c", "echo hello"],
  "env": {
    "KEY": "value"
  }
}
```

**Response:**
```json
{
  "id": "abc123def456",
  "name": "my_container",
  "message": "Container created successfully"
}
```

#### Get Container
```
GET /containers/{id}
```

**Response:**
```json
{
  "id": "abc123def456",
  "name": "my_container",
  "image": "alpine",
  "state": "running",
  "pid": 12345,
  "created": "2024-01-15T10:00:00Z",
  "started": "2024-01-15T10:01:00Z",
  "ip_address": "172.17.0.2",
  "rootfs": "/var/lib/tinydocker/containers/my_container/merged"
}
```

#### Start Container
```
POST /containers/{id}/start
```

**Response:**
```json
{
  "message": "Container started"
}
```

#### Stop Container
```
POST /containers/{id}/stop
```

**Response:**
```json
{
  "message": "Container stopped"
}
```

#### Remove Container
```
DELETE /containers/{id}?force=true
```

**Query Parameters:**
- `force` (boolean): Force remove running container

**Response:**
```json
{
  "message": "Container removed"
}
```

### Images

#### List Images
```
GET /images
```

**Response:**
```json
[
  {
    "id": "xyz789abc123",
    "name": "alpine",
    "created": "2024-01-15T09:00:00Z",
    "size": 5242880
  }
]
```

#### Pull Image
```
POST /images/pull
Content-Type: application/json
```

**Request Body:**
```json
{
  "url": "http://example.com/alpine.tar.gz",
  "name": "alpine"
}
```

**Response:**
```json
{
  "message": "Image pulled successfully"
}
```

### System

#### Version
```
GET /version
```

**Response:**
```json
{
  "version": "0.1.0",
  "api_version": "1.0",
  "go_version": "1.21"
}
```

#### Info
```
GET /info
```

**Response:**
```json
{
  "containers": 5,
  "containers_running": 3,
  "containers_stopped": 2,
  "server_time": "2024-01-15T10:30:00Z"
}
```

### Events

#### Stream Events
```
GET /events
```

**Response:** Server-Sent Events (SSE)
```
data: {"type":"create","container":"my_container","timestamp":"2024-01-15T10:00:00Z","message":"Container created"}

data: {"type":"start","container":"my_container","timestamp":"2024-01-15T10:01:00Z","message":"Container started"}
```

## Error Responses

All errors return JSON:
```json
{
  "error": "Error message here"
}
```

HTTP Status Codes:
- `200 OK` - Success
- `201 Created` - Resource created
- `400 Bad Request` - Invalid request
- `404 Not Found` - Resource not found
- `500 Internal Server Error` - Server error

## Examples

### Create and start a container
```bash
# Create
curl -X POST http://localhost:8080/containers/create \
  -H "Content-Type: application/json" \
  -d '{
    "name": "test",
    "image": "alpine",
    "command": "/bin/sleep",
    "args": ["300"]
  }'

# Start
curl -X POST http://localhost:8080/containers/test/start

# Check status
curl http://localhost:8080/containers/test
```

### Stream events
```bash
curl http://localhost:8080/events
```

### Stop and remove container
```bash
# Stop
curl -X POST http://localhost:8080/containers/test/stop

# Remove
curl -X DELETE http://localhost:8080/containers/test?force=true
```

