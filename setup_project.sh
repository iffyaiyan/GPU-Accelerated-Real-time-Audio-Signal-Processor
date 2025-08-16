#!/bin/bash

# Project Setup Script
# This script helps organize the project files properly

set -e

echo "GPU Audio Signal Processor - Project Setup"
echo "=========================================="
echo

# Colors for output
GREEN='\033[0;32m'
BLUE='\033[0;34m'
NC='\033[0m'

print_status() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

print_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

# Check if we're in the right directory
if [ ! -f "Makefile" ]; then
    echo "Error: Makefile not found. Please run this script in the project directory."
    exit 1
fi

print_status "Setting up project structure..."

# Create directories
mkdir -p build bin samples results

# Check which files we need to create
FILES_TO_CHECK=(
    "main.cpp"
    "audio_processor.cu" 
    "audio_processor.h"
    "wav_reader.cpp"
    "wav_reader.h"
    "command_line.cpp"
    "command_line.h"
    "gpu_timer.cpp"
    "gpu_timer.h"
    "run.sh"
)

MISSING_FILES=()

for file in "${FILES_TO_CHECK[@]}"; do
    if [ ! -f "$file" ]; then
        MISSING_FILES+=("$file")
    fi
done

if [ ${#MISSING_FILES[@]} -gt 0 ]; then
    echo "Missing files detected. You need to create these files:"
    for file in "${MISSING_FILES[@]}"; do
        echo "  - $file"
    done
    echo
    echo "Please copy the code from the artifacts into these files."
    echo "You can find all the code in the conversation above."
    exit 1
fi

print_success "All source files found!"

# Make scripts executable
chmod +x run.sh
print_success "Made scripts executable"

# Test compilation
print_status "Testing compilation..."
if make clean && make; then
    print_success "Compilation successful!"
else
    echo "Compilation failed. Please check the error messages above."
    exit 1
fi

print_success "Project setup complete!"
echo
echo "You can now run:"
echo "  ./run.sh demo      # Run demonstration"
echo "  ./run.sh benchmark # Run benchmarks"
echo "  make test          # Run tests"