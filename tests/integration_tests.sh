#!/bin/bash
#
# TinyDocker Integration Tests
# Requires root privileges and a test rootfs
#

set -e

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo "=== TinyDocker Integration Tests ==="
echo

# Check if running as root
if [ "$EUID" -ne 0 ]; then 
    echo -e "${RED}Error: This script must be run as root${NC}"
    exit 1
fi

# Check if tinydocker is installed
if ! command -v tinydocker &> /dev/null; then
    echo -e "${RED}Error: tinydocker not found in PATH${NC}"
    exit 1
fi

echo -e "${GREEN}✓${NC} Running as root"
echo -e "${GREEN}✓${NC} tinydocker found"
echo

# Test 1: Version
echo "Test 1: Version command"
tinydocker version
echo -e "${GREEN}✓${NC} Version command passed"
echo

# Test 2: Help
echo "Test 2: Help command"
tinydocker help > /dev/null
echo -e "${GREEN}✓${NC} Help command passed"
echo

# Test 3: List images (may be empty)
echo "Test 3: List images"
tinydocker images
echo -e "${GREEN}✓${NC} Images command passed"
echo

# Test 4: List containers (may be empty)
echo "Test 4: List containers"
tinydocker ps
echo -e "${GREEN}✓${NC} PS command passed"
echo

# Check if test rootfs exists
TEST_IMAGE="alpine"
if ! tinydocker images | grep -q "$TEST_IMAGE"; then
    echo -e "${YELLOW}⚠${NC} Test image '$TEST_IMAGE' not found"
    echo "  To run full integration tests, import a rootfs:"
    echo "  wget https://dl-cdn.alpinelinux.org/alpine/v3.19/releases/x86_64/alpine-minirootfs-3.19.0-x86_64.tar.gz"
    echo "  sudo tinydocker pull alpine-minirootfs-3.19.0-x86_64.tar.gz alpine"
    echo
    echo -e "${YELLOW}Skipping container runtime tests${NC}"
else
    echo -e "${GREEN}✓${NC} Test image found: $TEST_IMAGE"
    echo
    
    # Test 5: Run a simple container
    echo "Test 5: Run detached container"
    CONTAINER_NAME="test_$(date +%s)"
    tinydocker run -d --name "$CONTAINER_NAME" "$TEST_IMAGE" /bin/sleep 10
    echo -e "${GREEN}✓${NC} Container created and started"
    echo
    
    # Test 6: List running containers
    echo "Test 6: Verify container is running"
    if tinydocker ps | grep -q "$CONTAINER_NAME"; then
        echo -e "${GREEN}✓${NC} Container found in ps output"
    else
        echo -e "${RED}✗${NC} Container not found"
        exit 1
    fi
    echo
    
    # Test 7: Stop container
    echo "Test 7: Stop container"
    tinydocker stop "$CONTAINER_NAME"
    echo -e "${GREEN}✓${NC} Container stopped"
    echo
    
    # Test 8: Remove container
    echo "Test 8: Remove container"
    tinydocker rm "$CONTAINER_NAME"
    echo -e "${GREEN}✓${NC} Container removed"
    echo
    
    # Test 9: Run with resource limits
    echo "Test 9: Run with resource limits"
    CONTAINER_NAME="test_limits_$(date +%s)"
    tinydocker run -d --name "$CONTAINER_NAME" \
        --memory 128M \
        --cpu-shares 512 \
        "$TEST_IMAGE" /bin/sleep 5
    echo -e "${GREEN}✓${NC} Container with limits started"
    
    # Wait and cleanup
    sleep 1
    tinydocker stop "$CONTAINER_NAME" 2>/dev/null || true
    tinydocker rm "$CONTAINER_NAME" 2>/dev/null || true
    echo
    
    # Test 10: Run with volumes
    echo "Test 10: Run with volume"
    CONTAINER_NAME="test_volume_$(date +%s)"
    tinydocker run -d --name "$CONTAINER_NAME" \
        -v /tmp:/mnt \
        "$TEST_IMAGE" /bin/sleep 5
    echo -e "${GREEN}✓${NC} Container with volume started"
    
    # Cleanup
    sleep 1
    tinydocker stop "$CONTAINER_NAME" 2>/dev/null || true
    tinydocker rm "$CONTAINER_NAME" 2>/dev/null || true
    echo
fi

echo "=== Integration Tests Complete ==="
echo -e "${GREEN}All tests passed!${NC}"
echo

