#!/bin/bash

# GPU Audio Signal Processor - Execution Script
# This script provides easy execution and demonstration of the audio processor

set -e  # Exit on any error

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Configuration
BINARY="./bin/audio_processor"
SAMPLES_DIR="samples"
RESULTS_DIR="results"

# Function to print colored output
print_status() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

print_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# Function to check if binary exists
check_binary() {
    if [ ! -f "$BINARY" ]; then
        print_error "Binary not found: $BINARY"
        print_status "Please run 'make' to build the project first"
        exit 1
    fi
}

# Function to create directories
setup_directories() {
    mkdir -p "$SAMPLES_DIR" "$RESULTS_DIR"
    print_success "Directories created: $SAMPLES_DIR, $RESULTS_DIR"
}

# Function to check CUDA installation
check_cuda() {
    print_status "Checking CUDA installation..."
    
    if command -v nvidia-smi &> /dev/null; then
        nvidia-smi --query-gpu=name,memory.total --format=csv,noheader,nounits | while read line; do
            print_success "GPU detected: $line"
        done
    else
        print_warning "nvidia-smi not found - cannot detect GPU"
    fi
    
    if command -v nvcc &> /dev/null; then
        NVCC_VERSION=$(nvcc --version | grep "release" | cut -d' ' -f5 | cut -d',' -f1)
        print_success "CUDA compiler found: $NVCC_VERSION"
    else
        print_error "nvcc not found - CUDA may not be properly installed"
    fi
}

# Function to run demo with test signals
run_demo() {
    print_status "Running audio processor demonstration..."
    
    # Generate test signals
    print_status "Generating test signals..."
    
    $BINARY --test-signal 440 --duration 3.0 -o "$SAMPLES_DIR/sine_440hz.wav"
    print_success "Generated: sine_440hz.wav (440Hz sine wave)"
    
    $BINARY --test-signal 880 --duration 2.0 -o "$SAMPLES_DIR/sine_880hz.wav"
    print_success "Generated: sine_880hz.wav (880Hz sine wave)"
    
    # Apply different presets
    print_status "Applying audio effects with presets..."
    
    $BINARY --test-signal 220 --duration 4.0 --preset rock -o "$RESULTS_DIR/rock_processed.wav"
    print_success "Generated: rock_processed.wav (rock preset)"
    
    $BINARY --test-signal 1000 --duration 3.0 --preset classical -o "$RESULTS_DIR/classical_processed.wav"
    print_success "Generated: classical_processed.wav (classical preset)"
    
    $BINARY --test-signal 500 --duration 3.0 --preset electronic -o "$RESULTS_DIR/electronic_processed.wav"
    print_success "Generated: electronic_processed.wav (electronic preset)"
    
    # Custom effects
    print_status "Applying custom effects..."
    
    $BINARY --test-signal 330 --duration 4.0 --compression 4.0 --distortion 0.8 --reverb 0.5 -o "$RESULTS_DIR/heavy_effects.wav"
    print_success "Generated: heavy_effects.wav (heavy processing)"
}

# Function to run performance benchmark
run_benchmark() {
    print_status "Running performance benchmark..."
    
    # Short benchmark
    print_status "Short benchmark (2 seconds of audio)..."
    $BINARY --test-signal 440 --duration 2.0 --preset electronic --report -o "$RESULTS_DIR/benchmark_short.wav"
    
    # Medium benchmark
    print_status "Medium benchmark (10 seconds of audio)..."
    $BINARY --test-signal 440 --duration 10.0 --preset rock --report -o "$RESULTS_DIR/benchmark_medium.wav"
    
    # Long benchmark
    print_status "Long benchmark (30 seconds of audio)..."
    $BINARY --test-signal 440 --duration 30.0 --preset classical --report -o "$RESULTS_DIR/benchmark_long.wav"
    
    if [ -f "performance_report.txt" ]; then
        print_success "Performance report generated: performance_report.txt"
        echo
        echo "=== Performance Summary ==="
        grep -E "(Real-time Ratio|Processing Time|Status)" performance_report.txt || true
        echo "=========================="
    fi
}

# Function to process user audio file
process_audio_file() {
    local input_file="$1"
    local preset="$2"
    
    if [ ! -f "$input_file" ]; then
        print_error "Input file not found: $input_file"
        return 1
    fi
    
    local filename=$(basename "$input_file" .wav)
    local output_file="$RESULTS_DIR/${filename}_processed.wav"
    
    print_status "Processing: $input_file"
    print_status "Output: $output_file"
    print_status "Preset: $preset"
    
    $BINARY -i "$input_file" -o "$output_file" --preset "$preset" --report
    
    print_success "Processing complete: $output_file"
}

# Function to show usage
show_usage() {
    echo "GPU Audio Signal Processor - Run Script"
    echo "======================================="
    echo
    echo "Usage: $0 [command] [options]"
    echo
    echo "Commands:"
    echo "  demo                    - Run complete demonstration"
    echo "  benchmark               - Run performance benchmarks"
    echo "  check                   - Check system requirements"
    echo "  process <file> <preset> - Process audio file with preset"
    echo "  interactive             - Interactive mode"
    echo "  help                    - Show this help message"
    echo
    echo "Presets: rock, classical, vocal, electronic"
    echo
    echo "Examples:"
    echo "  $0 demo                              # Run full demo"
    echo "  $0 benchmark                         # Performance test"
    echo "  $0 process music.wav rock            # Process with rock preset"
    echo "  $0 check                             # Check CUDA setup"
}

# Interactive mode
interactive_mode() {
    echo "GPU Audio Signal Processor - Interactive Mode"
    echo "============================================="
    echo
    
    while true; do
        echo
        echo "Available options:"
        echo "1) Generate test signals"
        echo "2) Apply audio presets"
        echo "3) Run performance benchmark"
        echo "4) Process your audio file"
        echo "5) Check system status"
        echo "6) Exit"
        echo
        
        read -p "Select option (1-6): " choice
        
        case $choice in
            1)
                echo "Generating test signals..."
                setup_directories
                $BINARY --test-signal 440 --duration 3.0 -o "$SAMPLES_DIR/test_sine.wav"
                print_success "Test signal generated: $SAMPLES_DIR/test_sine.wav"
                ;;
            2)
                echo "Available presets: rock, classical, vocal, electronic"
                read -p "Enter preset name: " preset
                $BINARY --test-signal 440 --duration 4.0 --preset "$preset" -o "$RESULTS_DIR/preset_test.wav"
                print_success "Preset applied: $RESULTS_DIR/preset_test.wav"
                ;;
            3)
                run_benchmark
                ;;
            4)
                read -p "Enter path to your WAV file: " audio_file
                if [ -f "$audio_file" ]; then
                    echo "Available presets: rock, classical, vocal, electronic"
                    read -p "Enter preset (or press Enter for 'rock'): " preset
                    preset=${preset:-rock}
                    process_audio_file "$audio_file" "$preset"
                else
                    print_error "File not found: $audio_file"
                fi
                ;;
            5)
                check_cuda
                ;;
            6)
                echo "Goodbye!"
                exit 0
                ;;
            *)
                print_error "Invalid option. Please select 1-6."
                ;;
        esac
    done
}

# Main script logic
main() {
    # Check if binary exists
    check_binary
    
    # Parse command line arguments
    case "${1:-demo}" in
        "demo")
            setup_directories
            check_cuda
            run_demo
            print_success "Demo completed successfully!"
            print_status "Check the $SAMPLES_DIR and $RESULTS_DIR directories for generated files"
            ;;
        "benchmark")
            setup_directories
            run_benchmark
            ;;
        "check")
            check_cuda
            ;;
        "process")
            if [ $# -ne 3 ]; then
                print_error "Usage: $0 process <input_file> <preset>"
                exit 1
            fi
            setup_directories
            process_audio_file "$2" "$3"
            ;;
        "interactive")
            check_binary
            setup_directories
            interactive_mode
            ;;
        "help"|"--help"|"-h")
            show_usage
            ;;
        *)
            print_error "Unknown command: $1"
            show_usage
            exit 1
            ;;
    esac
}

# Execute main function with all arguments
main "$@"