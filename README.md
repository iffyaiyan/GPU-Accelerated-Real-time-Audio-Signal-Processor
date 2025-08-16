# GPU-Accelerated Real-time Audio Signal Processor

A high-performance audio signal processor that leverages CUDA GPU acceleration to apply real-time audio effects including equalization, compression, distortion, and reverb. This project demonstrates advanced GPU programming concepts including FFT-based signal processing, memory management, and performance optimization.

## 🎯 Project Overview

This project implements a complete audio signal processing pipeline that:
- Processes WAV audio files using GPU-accelerated algorithms
- Applies multiple audio effects simultaneously
- Achieves real-time performance ratios (often >10x real-time)
- Demonstrates practical GPU computing applications
- Provides comprehensive performance analysis and reporting

## 🚀 Key Features

### GPU-Accelerated Effects
- **Parametric Equalizer**: FFT-based frequency domain filtering with customizable bands
- **Dynamic Range Compression**: Real-time amplitude control with configurable ratio
- **Harmonic Distortion**: Nonlinear waveshaping for audio coloration
- **Reverb Processing**: Convolution-based spatial audio effects

### Performance Optimization
- **CUDA Streams**: Asynchronous processing for maximum throughput
- **cuFFT Integration**: Optimized Fast Fourier Transform operations
- **Memory Coalescing**: Efficient GPU memory access patterns
- **Batch Processing**: Block-based processing for reduced latency

### Professional Features
- **Command Line Interface**: Full control over all processing parameters
- **Audio Presets**: Pre-configured settings for different musical styles
- **Performance Monitoring**: Detailed timing and throughput analysis
- **Test Signal Generation**: Built-in signal generators for testing

## 🛠 Technical Implementation

### Architecture
```
┌─────────────────┐    ┌──────────────────┐    ┌─────────────────┐
│   WAV Reader    │───▶│  Audio Processor │───▶│   WAV Writer    │
│  (File I/O)     │    │   (GPU Kernels)  │    │   (File I/O)    │
└─────────────────┘    └──────────────────┘    └─────────────────┘
                                │
                                ▼
                       ┌──────────────────┐
                       │ Performance      │
                       │ Monitoring       │
                       └──────────────────┘
```

### CUDA Kernels
1. **Equalizer Kernel**: Complex multiplication in frequency domain
2. **Compression Kernel**: Dynamic range processing with threshold detection
3. **Distortion Kernel**: Nonlinear transfer function application
4. **Normalization Kernel**: Audio level management

### Memory Management
- Device memory allocation for audio buffers
- Pinned host memory for faster transfers
- Stream-based asynchronous processing
- Automatic resource cleanup

## 📋 Requirements

### Hardware
- NVIDIA GPU with CUDA Compute Capability 5.0+
- Minimum 2GB GPU memory recommended
- 64-bit x86 processor

### Software
- CUDA Toolkit 10.0+ (tested with 11.0+)
- GCC 7.0+ or compatible C++ compiler
- CMake 3.10+ (optional, Makefile provided)
- Linux/Unix environment (Ubuntu 18.04+ recommended)

### Development Environment Setup
```bash
# Install CUDA (Ubuntu/Debian)
wget https://developer.download.nvidia.com/compute/cuda/repos/ubuntu2004/x86_64/cuda-keyring_1.0-1_all.deb
sudo dpkg -i cuda-keyring_1.0-1_all.deb
sudo apt-get update
sudo apt-get install cuda

# Verify installation
nvidia-smi
nvcc --version
```

## 🔧 Building the Project

### Quick Start
```bash
# Clone the repository
git clone <repository-url>
cd gpu-audio-processor

# Check CUDA installation
make check-cuda

# Build the project
make

# Run tests
make test
```

### Build Options
```bash
make debug      # Build with debug symbols
make release    # Optimized release build
make clean      # Clean build files
make install    # Install to system PATH
```

### Custom CUDA Path
```bash
make CUDA_PATH=/usr/local/cuda-11.2
```

## 🎵 Usage Examples

### Basic Audio Processing
```bash
# Process audio file with rock preset
./bin/audio_processor -i input.wav -o output.wav --preset rock

# Apply custom equalizer
./bin/audio_processor -i music.wav --eq 1.2,1.0,0.8,1.1,1.3,1.0,0.9,1.1,1.2,1.4

# Add compression and reverb
./bin/audio_processor -i vocal.wav --compression 3.0 --reverb 0.4
```

### Test Signal Generation
```bash
# Generate 440Hz sine wave
./bin/audio_processor --test-signal 440 --duration 5.0 -o sine_440.wav

# Generate frequency sweep
./bin/audio_processor --test-signal 20 --duration 10.0 -o sweep.wav
```

### Performance Analysis
```bash
# Generate performance report
./bin/audio_processor -i large_file.wav --report --preset electronic

# Run benchmark
make benchmark
```

### Available Presets
- **rock**: Enhanced bass and treble, compression, light distortion
- **classical**: Natural response with subtle enhancements
- **vocal**: Midrange focus for speech clarity
- **electronic**: Strong bass/treble emphasis with effects

## 📊 Performance Results

### Benchmark Results (RTX 3080)
- **Processing Speed**: 15-25x real-time performance
- **Throughput**: 120+ MSamples/second
- **Memory Usage**: ~200MB for typical audio files
- **Latency**: <10ms for 4096-sample blocks

### Optimization Techniques Demonstrated
1. **Memory Coalescing**: Optimized memory access patterns
2. **Stream Processing**: Overlapped computation and I/O
3. **Occupancy Optimization**: Balanced threads per block
4. **Fast Math**: Utilizing GPU fast math operations

## 📁 Project Structure

```
gpu-audio-processor/
├── src/
│   ├── main.cpp              # Main application entry point
│   ├── audio_processor.cu    # Core GPU processing kernels
│   ├── audio_processor.h     # GPU processor interface
│   ├── wav_reader.cpp        # Audio file I/O implementation
│   ├── wav_reader.h          # Audio file I/O interface
│   ├── command_line.cpp      # CLI argument parsing
│   ├── command_line.h        # CLI interface
│   ├── gpu_timer.cpp         # Performance timing utilities
│   └── gpu_timer.h           # Timing interface
├── build/                    # Build artifacts (generated)
├── bin/                      # Executable output (generated)
├── samples/                  # Sample audio files (generated)
├── Makefile                  # Build system
├── README.md                 # This file
└── run.sh                    # Execution script
```

## 🔬 Code Quality Features

### Google C++ Style Compliance
- Consistent naming conventions
- Comprehensive documentation
- RAII resource management
- Exception safety guarantees

### Error Handling
- CUDA error checking macros
- Graceful failure recovery
- Informative error messages
- Resource cleanup on failure

### Performance Monitoring
- GPU event-based timing
- Memory usage tracking
- Throughput calculation
- Real-time performance ratios

## 🧪 Testing and Validation

### Automated Tests
```bash
make test        # Run basic functionality tests
make samples     # Generate test audio samples
make benchmark   # Performance testing
```

### Manual Testing
1. Process various audio formats and lengths
2. Verify audio quality and effects application
3. Monitor GPU memory usage and performance
4. Test error handling with invalid inputs

## 📈 Performance Analysis

The application generates detailed performance reports including:
- Processing time breakdown
- Memory usage statistics
- Real-time capability assessment
- GPU utilization metrics
- Optimization recommendations

## 🔮 Future Enhancements

### Planned Features
- **Multi-channel Processing**: Support for surround sound
- **Real-time Streaming**: Live audio processing capabilities
- **Advanced Effects**: Chorus, flanger, phase shifter
- **GPU Memory Optimization**: Dynamic buffer management
- **Cross-platform Support**: Windows and macOS compatibility

### Research Applications
- Machine learning-based audio enhancement
- Spatial audio processing algorithms
- Real-time audio analysis and visualization
- Integration with audio production software

## 🤝 Contributing

Contributions are welcome! Please:
1. Fork the repository
2. Create a feature branch
3. Follow Google C++ Style Guide
4. Add comprehensive tests
5. Submit a pull request

## 📄 License

This project is licensed under the MIT License - see the LICENSE file for details.

## 🙏 Acknowledgments

- NVIDIA CUDA Documentation and Examples
- cuFFT Library Documentation
- WAV File Format Specifications
- GPU Computing Best Practices Guide
- Audio Signal Processing Literature

---

**Note**: This project was developed as part of a GPU Programming course to demonstrate practical applications of CUDA in real-time signal processing. It showcases advanced GPU programming concepts while solving real-world audio processing challenges.


## Author
irfan

## Connect
[![LinkedIn](https://img.shields.io/badge/LinkedIn-Connect-blue?style=flat&logo=linkedin)](https://www.linkedin.com/in/irfan-mansuri-130687180/)
