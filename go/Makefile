.PHONY: build test test-integration install clean fmt lint

# Build the project
build:
	@echo "Building TinyDocker..."
	@mkdir -p ../bin
	@cd cmd/tinydocker && go build -o ../../bin/tinydocker .
	@echo "Build complete: bin/tinydocker"

# Run unit tests
test:
	@echo "Running unit tests..."
	@go test -v ./test/unit/...

# Run integration tests (requires root)
test-integration:
	@echo "Running integration tests..."
	@go test -v -tags=integration ./test/integration/...

# Run all tests
test-all: test
	@sudo -E go test -v -tags=integration ./test/integration/...

# Install to system
install: build
	@echo "Installing to /usr/local/bin..."
	@sudo cp ../bin/tinydocker /usr/local/bin/
	@echo "Installation complete"

# Clean build artifacts
clean:
	@echo "Cleaning..."
	@rm -rf ../bin
	@go clean
	@echo "Clean complete"

# Format code
fmt:
	@echo "Formatting code..."
	@go fmt ./...
	@echo "Format complete"

# Lint code
lint:
	@echo "Linting code..."
	@golint ./...
	@go vet ./...
	@echo "Lint complete"

# Download dependencies
deps:
	@echo "Downloading dependencies..."
	@go mod download
	@echo "Dependencies downloaded"

# Tidy dependencies
tidy:
	@echo "Tidying dependencies..."
	@go mod tidy
	@echo "Dependencies tidied"

# Run
run: build
	@sudo ../bin/tinydocker

# Help
help:
	@echo "TinyDocker Makefile"
	@echo ""
	@echo "Targets:"
	@echo "  build             - Build the binary"
	@echo "  test              - Run unit tests"
	@echo "  test-integration  - Run integration tests (requires root)"
	@echo "  test-all          - Run all tests"
	@echo "  install           - Install to /usr/local/bin"
	@echo "  clean             - Clean build artifacts"
	@echo "  fmt               - Format code"
	@echo "  lint              - Lint code"
	@echo "  deps              - Download dependencies"
	@echo "  tidy              - Tidy dependencies"
	@echo "  run               - Build and run"
	@echo "  help              - Show this help"
