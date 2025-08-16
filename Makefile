# GPU Audio Signal Processor Makefile
# Supports both CUDA and CPU compilation

# Compiler settings
CXX = g++
NVCC = nvcc
TARGET = audio_processor

# Directories
SRC_DIR = src
BUILD_DIR = build
BIN_DIR = bin

# CUDA settings
CUDA_PATH ?= /usr/local/cuda
CUDA_ARCH ?= sm_50,sm_60,sm_70,sm_75,sm_80,sm_86

# Compiler flags
CXXFLAGS = -std=c++14 -O3 -Wall -Wextra
NVCCFLAGS = -std=c++14 -O3 -use_fast_math -Wno-deprecated-gpu-targets \
            --generate-code arch=compute_60,code=sm_60 \
            --generate-code arch=compute_70,code=sm_70 \
            --generate-code arch=compute_75,code=sm_75

# Include directories
INCLUDES = -I$(CUDA_PATH)/include -I.

# Library directories and libraries
LIBDIRS = -L$(CUDA_PATH)/lib64
LIBS = -lcudart -lcufft -lm

# Source files (all in current directory)
CPP_SOURCES = main.cpp wav_reader.cpp command_line.cpp gpu_timer.cpp
CU_SOURCES = audio_processor.cu
HEADERS = audio_processor.h wav_reader.h command_line.h gpu_timer.h

# Object files
CPP_OBJECTS = $(addprefix $(BUILD_DIR)/,$(CPP_SOURCES:.cpp=.o))
CU_OBJECTS = $(addprefix $(BUILD_DIR)/,$(CU_SOURCES:.cu=.o))
ALL_OBJECTS = $(CPP_OBJECTS) $(CU_OBJECTS)

# Default target
all: directories $(BIN_DIR)/$(TARGET)

# Create directories
directories:
	@mkdir -p $(BUILD_DIR) $(BIN_DIR)

# Link executable
$(BIN_DIR)/$(TARGET): $(ALL_OBJECTS)
	@echo "Linking $(TARGET)..."
	$(NVCC) $(ALL_OBJECTS) -o $@ $(LIBDIRS) $(LIBS)
	@echo "Build complete: $@"

# Compile C++ source files
$(BUILD_DIR)/%.o: %.cpp
	@echo "Compiling $<..."
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# Compile CUDA source files
$(BUILD_DIR)/%.o: %.cu
	@echo "Compiling $<..."
	@mkdir -p $(BUILD_DIR)
	$(NVCC) $(NVCCFLAGS) $(INCLUDES) -c $< -o $@

# Clean build files
clean:
	@echo "Cleaning build files..."
	rm -rf $(BUILD_DIR) $(BIN_DIR)

# Clean and rebuild
rebuild: clean all

# Install target (optional)
install: $(BIN_DIR)/$(TARGET)
	@echo "Installing to /usr/local/bin..."
	sudo cp $(BIN_DIR)/$(TARGET) /usr/local/bin/
	@echo "Installation complete"

# Uninstall target
uninstall:
	@echo "Removing from /usr/local/bin..."
	sudo rm -f /usr/local/bin/$(TARGET)

# Run tests
test: $(BIN_DIR)/$(TARGET)
	@echo "Running tests..."
	./$(BIN_DIR)/$(TARGET) --test-signal 440 --duration 2.0 -o test_sine.wav
	./$(BIN_DIR)/$(TARGET) --test-signal 1000 --duration 1.0 --preset rock -o test_rock.wav
	@echo "Test files generated: test_sine.wav, test_rock.wav"

# Performance benchmark
benchmark: $(BIN_DIR)/$(TARGET)
	@echo "Running performance benchmark..."
	./$(BIN_DIR)/$(TARGET) --test-signal 440 --duration 10.0 --preset electronic --report -o benchmark.wav
	@echo "Benchmark complete - check performance_report.txt"

# Generate sample files for demo
samples: $(BIN_DIR)/$(TARGET)
	@echo "Generating sample audio files..."
	./$(BIN_DIR)/$(TARGET) --test-signal 440 --duration 3.0 -o samples/sine_440hz.wav
	./$(BIN_DIR)/$(TARGET) --test-signal 880 --duration 3.0 -o samples/sine_880hz.wav
	./$(BIN_DIR)/$(TARGET) --test-signal 220 --duration 3.0 --preset rock -o samples/rock_bass.wav
	./$(BIN_DIR)/$(TARGET) --test-signal 1000 --duration 3.0 --preset classical -o samples/classical_mid.wav
	@echo "Sample files created in samples/ directory"

# Debug build
debug: CXXFLAGS += -g -DDEBUG
debug: NVCCFLAGS += -g -G -DDEBUG
debug: directories $(BIN_DIR)/$(TARGET)

# Release build (default optimizations)
release: CXXFLAGS += -DNDEBUG
release: NVCCFLAGS += -DNDEBUG
release: directories $(BIN_DIR)/$(TARGET)

# Check CUDA installation
check-cuda:
	@echo "Checking CUDA installation..."
	@which nvcc > /dev/null && echo "NVCC found: $(which nvcc)" || echo "ERROR: nvcc not found"
	@test -d $(CUDA_PATH) && echo "CUDA path exists: $(CUDA_PATH)" || echo "ERROR: CUDA path not found"
	@nvidia-smi > /dev/null 2>&1 && echo "NVIDIA driver OK" || echo "WARNING: nvidia-smi failed"

# Display help
help:
	@echo "GPU Audio Signal Processor Build System"
	@echo "======================================="
	@echo ""
	@echo "Targets:"
	@echo "  all        - Build the application (default)"
	@echo "  clean      - Remove build files"
	@echo "  rebuild    - Clean and rebuild"
	@echo "  debug      - Build with debug symbols"
	@echo "  release    - Build optimized release version"
	@echo "  install    - Install to /usr/local/bin"
	@echo "  uninstall  - Remove from /usr/local/bin"
	@echo "  test       - Build and run basic tests"
	@echo "  benchmark  - Run performance benchmark"
	@echo "  samples    - Generate sample audio files"
	@echo "  check-cuda - Verify CUDA installation"
	@echo "  help       - Show this help message"
	@echo ""
	@echo "Variables:"
	@echo "  CUDA_PATH  - Path to CUDA installation (default: /usr/local/cuda)"
	@echo "  CUDA_ARCH  - Target GPU architectures (default: sm_50,sm_60,sm_70,sm_75,sm_80,sm_86)"
	@echo ""
	@echo "Examples:"
	@echo "  make                    # Build with default settings"
	@echo "  make debug              # Build with debug info"
	@echo "  make CUDA_PATH=/opt/cuda # Build with custom CUDA path"
	@echo "  make test               # Build and run tests"

# Dependencies
$(BUILD_DIR)/main.o: main.cpp audio_processor.h wav_reader.h gpu_timer.h command_line.h
$(BUILD_DIR)/audio_processor.o: audio_processor.cu audio_processor.h
$(BUILD_DIR)/wav_reader.o: wav_reader.cpp wav_reader.h
$(BUILD_DIR)/command_line.o: command_line.cpp command_line.h
$(BUILD_DIR)/gpu_timer.o: gpu_timer.cpp gpu_timer.h

# Phony targets
.PHONY: all clean rebuild debug release install uninstall test benchmark samples check-cuda help directories