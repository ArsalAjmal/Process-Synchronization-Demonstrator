# Compiler and flags
CXX = g++
CXXFLAGS = -std=c++17 -pthread -Wall -Wextra -O2
INCLUDES = -Iinclude

# Directories
SRC_DIR = src
INCLUDE_DIR = include
BUILD_DIR = build
LOG_DIR = logs

# Source files
SOURCES = $(wildcard $(SRC_DIR)/*.cpp)
OBJECTS = $(SOURCES:$(SRC_DIR)/%.cpp=$(BUILD_DIR)/%.o)

# Target executable
TARGET = $(BUILD_DIR)/os_sync_simulator

# Default target
all: directories $(TARGET)

# Create necessary directories
directories:
	@mkdir -p $(BUILD_DIR)
	@mkdir -p $(LOG_DIR)

# Link object files to create executable
$(TARGET): $(OBJECTS)
	@echo "Linking..."
	$(CXX) $(CXXFLAGS) $(OBJECTS) -o $(TARGET)
	@echo "Build complete! Executable: $(TARGET)"

# Compile source files to object files
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp
	@echo "Compiling $<..."
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# Run the simulation
run: all
	@echo "Running simulation..."
	@$(TARGET)

# Clean build files
clean:
	@echo "Cleaning build files..."
	@rm -rf $(BUILD_DIR)/*.o $(TARGET)
	@echo "Clean complete!"

# Clean everything including logs
cleanall: clean
	@echo "Cleaning log files..."
	@rm -rf $(LOG_DIR)/*.log
	@echo "All cleaned!"

# Install dependencies (for reference)
install-deps:
	@echo "This project uses standard C++17 and POSIX threads."
	@echo "On Ubuntu/Debian: sudo apt-get install build-essential"
	@echo "On macOS: xcode-select --install"
	@echo "On Fedora: sudo dnf install gcc-c++"

# Help target
help:
	@echo "Available targets:"
	@echo "  make           - Build the project"
	@echo "  make all       - Build the project"
	@echo "  make run       - Build and run the simulation"
	@echo "  make clean     - Remove build files"
	@echo "  make cleanall  - Remove build files and logs"
	@echo "  make help      - Display this help message"

.PHONY: all directories run clean cleanall install-deps help
