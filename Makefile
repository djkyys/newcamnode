# ============================================================================
# Camera Node Makefile
# ============================================================================

# Configuration
TARGET = camera-node
PREFIX = /usr/local
SYSTEMD_DIR = /etc/systemd/system

# Compiler settings
CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=c11 -I./include
LDFLAGS = 
LIBS = -lmicrohttpd -ljansson -lpthread

# Directories
SRC_DIR = src
BUILD_DIR = build
OBJ_DIR = $(BUILD_DIR)/obj
BIN_DIR = $(BUILD_DIR)/bin

# Source files
SOURCES = $(wildcard $(SRC_DIR)/*.c)
OBJECTS = $(SOURCES:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)
DEPS = $(OBJECTS:.o=.d)

# Colors for output
GREEN = 
YELLOW = 
NC = 

.PHONY: all clean install uninstall run setup help test

# Default target
all: $(BIN_DIR)/$(TARGET)

# Help
help:
	@echo "Camera Node Build System"
	@echo ""
	@echo "Targets:"
	@echo "  all         - Build the camera node (default)"
	@echo "  clean       - Remove build artifacts"
	@echo "  install     - Install to $(PREFIX)/bin and systemd"
	@echo "  uninstall   - Remove installed files"
	@echo "  run         - Build and run locally"
	@echo "  test        - Test API endpoints"
	@echo "  setup       - Install dependencies"
	@echo "  help        - Show this help"

# Build executable
$(BIN_DIR)/$(TARGET): $(OBJECTS) | $(BIN_DIR)
	@echo "Linking $@"
	@$(CC) $(LDFLAGS) -o $@ $^ $(LIBS)
	@echo "Build complete"

# Compile source files with dependency generation
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	@echo "Compiling $<"
	@$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

# Create directories
$(OBJ_DIR) $(BIN_DIR):
	@mkdir -p $@

# Include dependencies
-include $(DEPS)

# Clean
clean:
	@echo "Cleaning..."
	@rm -rf $(BUILD_DIR)
	@echo "Clean complete"

# Install dependencies
setup:
	@echo "Installing dependencies..."
	sudo apt-get update
	sudo apt-get install -y \
		libmicrohttpd-dev \
		libjansson-dev \
		ffmpeg \
		build-essential
	@echo "Dependencies installed"

# Install
install: all
	@echo "Installing $(TARGET)..."
	sudo install -D -m 755 $(BIN_DIR)/$(TARGET) $(PREFIX)/bin/$(TARGET)
	@echo "Installing systemd service..."
	sudo install -D -m 644 camera-node.service $(SYSTEMD_DIR)/camera-node.service
	sudo systemctl daemon-reload
	@echo "Installation complete"
	@echo ""
	@echo "Start with: sudo systemctl start camera-node"
	@echo "Enable on boot: sudo systemctl enable camera-node"

# Uninstall
uninstall:
	@echo "Uninstalling..."
	-sudo systemctl stop camera-node
	-sudo systemctl disable camera-node
	sudo rm -f $(PREFIX)/bin/$(TARGET)
	sudo rm -f $(SYSTEMD_DIR)/camera-node.service
	sudo systemctl daemon-reload
	@echo "Uninstall complete"

# Run locally
run: all
	@echo "Running $(TARGET)..."
	@DATA_PATH=./test_data $(BIN_DIR)/$(TARGET)

# Test API
test:
	@bash scripts/test-api.sh
