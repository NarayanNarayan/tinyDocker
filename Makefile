# TinyDocker Makefile
CC = gcc
CFLAGS = -Wall -Wextra -std=gnu11 -D_GNU_SOURCE -I./include
LDFLAGS = -lcap -lseccomp
DEBUG_FLAGS = -g -O0 -DDEBUG
RELEASE_FLAGS = -O2 -DNDEBUG

# Directories
SRC_DIR = src
BUILD_DIR = build
BIN_DIR = bin
INCLUDE_DIR = include
TEST_DIR = tests

# Source files
SOURCES = $(SRC_DIR)/main.c \
          $(SRC_DIR)/utils/logger.c \
          $(SRC_DIR)/utils/error.c \
          $(SRC_DIR)/utils/syscall_wrappers.c \
          $(SRC_DIR)/namespaces/ns_manager.c \
          $(SRC_DIR)/namespaces/pid_ns.c \
          $(SRC_DIR)/namespaces/mount_ns.c \
          $(SRC_DIR)/namespaces/net_ns.c \
          $(SRC_DIR)/namespaces/uts_ns.c \
          $(SRC_DIR)/namespaces/ipc_ns.c \
          $(SRC_DIR)/namespaces/user_ns.c \
          $(SRC_DIR)/cgroups/cgroup_manager.c \
          $(SRC_DIR)/cgroups/cpu_ctrl.c \
          $(SRC_DIR)/cgroups/memory_ctrl.c \
          $(SRC_DIR)/cgroups/io_ctrl.c \
          $(SRC_DIR)/cgroups/pids_ctrl.c \
          $(SRC_DIR)/image/image_manager.c \
          $(SRC_DIR)/image/layer.c \
          $(SRC_DIR)/image/overlay.c \
          $(SRC_DIR)/image/registry.c \
          $(SRC_DIR)/network/bridge.c \
          $(SRC_DIR)/network/veth.c \
          $(SRC_DIR)/network/iptables.c \
          $(SRC_DIR)/network/dns.c \
          $(SRC_DIR)/storage/volume.c \
          $(SRC_DIR)/storage/mount.c \
          $(SRC_DIR)/runtime/container.c \
          $(SRC_DIR)/runtime/process.c \
          $(SRC_DIR)/runtime/config.c \
          $(SRC_DIR)/cli/commands.c \
          $(SRC_DIR)/cli/parser.c

OBJECTS = $(SOURCES:$(SRC_DIR)/%.c=$(BUILD_DIR)/%.o)

# Test sources
TEST_SOURCES = $(TEST_DIR)/test_namespaces.c \
               $(TEST_DIR)/test_cgroups.c \
               $(TEST_DIR)/test_containers.c

TEST_OBJECTS = $(TEST_SOURCES:$(TEST_DIR)/%.c=$(BUILD_DIR)/tests/%.o)
TEST_BINS = $(TEST_SOURCES:$(TEST_DIR)/%.c=$(BIN_DIR)/%)

# Target binary
TARGET = $(BIN_DIR)/tinydocker

.PHONY: all clean install test debug release dirs

# Default target
all: release

# Create necessary directories
dirs:
	@mkdir -p $(BUILD_DIR)/{utils,namespaces,cgroups,image,network,storage,runtime,cli,tests}
	@mkdir -p $(BIN_DIR)
	@mkdir -p /var/lib/tinydocker/{containers,images,volumes,networks}

# Release build
release: CFLAGS += $(RELEASE_FLAGS)
release: dirs $(TARGET)

# Debug build
debug: CFLAGS += $(DEBUG_FLAGS)
debug: dirs $(TARGET)

# Link the binary
$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $@ $(LDFLAGS)
	@echo "Built tinydocker: $@"

# Compile source files
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# Build tests
test: dirs $(TEST_BINS)
	@echo "Running tests (requires root privileges)..."
	@for test in $(TEST_BINS); do \
		echo "Running $$test..."; \
		sudo $$test || exit 1; \
	done

$(BIN_DIR)/%: $(BUILD_DIR)/tests/%.o $(filter-out $(BUILD_DIR)/main.o,$(OBJECTS))
	$(CC) $^ -o $@ $(LDFLAGS)

$(BUILD_DIR)/tests/%.o: $(TEST_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# Install to system
install: release
	install -m 755 $(TARGET) /usr/local/bin/
	@echo "Installed tinydocker to /usr/local/bin/"

# Clean build artifacts
clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR)
	@echo "Cleaned build artifacts"

# Help target
help:
	@echo "TinyDocker Makefile"
	@echo "Targets:"
	@echo "  all      - Build release version (default)"
	@echo "  debug    - Build debug version with symbols"
	@echo "  release  - Build optimized release version"
	@echo "  test     - Build and run tests (requires root)"
	@echo "  install  - Install to /usr/local/bin/"
	@echo "  clean    - Remove build artifacts"
	@echo "  help     - Show this help message"

