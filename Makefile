# AI Command Assistant - Makefile

# Compiler and flags
CC = gcc
CFLAGS = -Wall -Wextra -O2 `pkg-config --cflags gtk4 libcurl json-c vte-2.91-gtk4`
LDFLAGS = `pkg-config --libs gtk4 libcurl json-c vte-2.91-gtk4`
DEBUG_FLAGS = -g -DDEBUG

# Directories
SRC_DIR = src
BUILD_DIR = build
ASSETS_DIR = assets

# Source files
SOURCES = $(SRC_DIR)/main.c \
          $(SRC_DIR)/chatbot.c \
          $(SRC_DIR)/executor.c \
          $(SRC_DIR)/ui.c \
          $(SRC_DIR)/platform.c \
          $(SRC_DIR)/command_parser.c \
          $(SRC_DIR)/api_client.c \
          $(SRC_DIR)/terminal.c \
          $(SRC_DIR)/splash.c

# Object files
OBJECTS = $(SOURCES:$(SRC_DIR)/%.c=$(BUILD_DIR)/%.o)

# Target executable
TARGET = chatbot

# Default target
all: $(TARGET)

# Create build directory
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# Compile source files
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# Link executable
$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) $(LDFLAGS) -o $(TARGET)
	@echo "Build complete! Run with: ./$(TARGET)"

# Debug build
debug: CFLAGS += $(DEBUG_FLAGS)
debug: clean $(TARGET)

# Clean build artifacts
clean:
	rm -rf $(BUILD_DIR) $(TARGET)
	@echo "Clean complete"

# Install (optional)
install: $(TARGET)
	install -d $(DESTDIR)/usr/local/bin
	install -m 755 $(TARGET) $(DESTDIR)/usr/local/bin/
	install -d $(DESTDIR)/usr/local/share/$(TARGET)
	install -m 644 $(ASSETS_DIR)/style.css $(DESTDIR)/usr/local/share/$(TARGET)/
	@echo "Installation complete"

# Uninstall
uninstall:
	rm -f $(DESTDIR)/usr/local/bin/$(TARGET)
	rm -rf $(DESTDIR)/usr/local/share/$(TARGET)
	@echo "Uninstall complete"

# Run the application
run: $(TARGET)
	./$(TARGET)

# Check dependencies
check-deps:
	@echo "Checking for required dependencies..."
	@pkg-config --exists gtk4 && echo "✓ GTK4 found" || (echo "✗ GTK4 not found. Install with: sudo apt install libgtk-4-dev" && exit 1)
	@pkg-config --exists libcurl && echo "✓ libcurl found" || (echo "✗ libcurl not found. Install with: sudo apt install libcurl4-openssl-dev" && exit 1)
	@pkg-config --exists json-c && echo "✓ json-c found" || (echo "✗ json-c not found. Install with: sudo apt install libjson-c-dev" && exit 1)
	@pkg-config --exists vte-2.91-gtk4 && echo "✓ VTE found" || (echo "✗ VTE not found. Install with: sudo apt install libvte-2.91-gtk4-dev" && exit 1)
# Help
help:
	@echo "AI Command Assistant - Build System"
	@echo ""
	@echo "Available targets:"
	@echo "  make          - Build the application"
	@echo "  make debug    - Build with debug symbols"
	@echo "  make clean    - Remove build artifacts"
	@echo "  make run      - Build and run the application"
	@echo "  make install  - Install to system (requires sudo)"
	@echo "  make uninstall- Remove from system (requires sudo)"
	@echo "  make check-deps - Check for required dependencies"
	@echo "  make help     - Show this help message"

.PHONY: all debug clean install uninstall run check-deps help
