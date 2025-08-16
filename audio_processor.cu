/**
 * GPU Audio Processor - CUDA Implementation
 * High-performance audio signal processing kernels
 */

#include "audio_processor.h"
#include <iostream>
#include <cmath>
#include <algorithm>
#include <cassert>

#define CUDA_CHECK(call) checkCudaError((call), #call)
#define CUFFT_CHECK(call) checkCufftError((call), #call)

// CUDA Kernels
__global__ void equalizerKernel(cufftComplex* freqData, cufftComplex* filterResponse, size_t dataSize) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx < dataSize) {
        // Complex multiplication: (a + bi) * (c + di) = (ac - bd) + (ad + bc)i
        float real = freqData[idx].x * filterResponse[idx].x - freqData[idx].y * filterResponse[idx].y;
        float imag = freqData[idx].x * filterResponse[idx].y + freqData[idx].y * filterResponse[idx].x;
        
        freqData[idx].x = real;
        freqData[idx].y = imag;
    }
}

__global__ void compressionKernel(float* audioData, size_t dataSize, float ratio, float threshold) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx < dataSize) {
        float sample = audioData[idx];
        float amplitude = fabsf(sample);
        
        if (amplitude > threshold) {
            float excess = amplitude - threshold;
            float compressedExcess = excess / ratio;
            float newAmplitude = threshold + compressedExcess;
            audioData[idx] = (sample >= 0) ? newAmplitude : -newAmplitude;
        }
    }
}

__global__ void distortionKernel(float* audioData, size_t dataSize, float amount) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx < dataSize) {
        float sample = audioData[idx];
        float sign = (sample >= 0) ? 1.0f : -1.0f;
        float distorted = sign * (1.0f - expf(-amount * fabsf(sample)));
        audioData[idx] = distorted;
    }
}

__global__ void reverbKernel(float* audioData, float* impulseResponse, 
                            size_t audioSize, size_t impulseSize) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx < audioSize) {
        float convolutionSum = 0.0f;
        
        for (int i = 0; i < impulseSize && (idx - i) >= 0; ++i) {
            convolutionSum += audioData[idx - i] * impulseResponse[i];
        }
        
        audioData[idx] = convolutionSum;
    }
}

__global__ void normalizeKernel(float* audioData, size_t dataSize, float maxVal) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx < dataSize) {
        audioData[idx] /= maxVal;
    }
}

// AudioProcessor Implementation
AudioProcessor::AudioProcessor(int sampleRate, size_t blockSize)
    : m_sampleRate(sampleRate), m_blockSize(blockSize), m_lastProcessingTime(0.0f),
      m_reverbAmount(0.0f), m_compressionRatio(1.0f), m_distortionAmount(0.0f) {
    
    // Calculate FFT size (next power of 2)
    m_fftSize = 1;
    while (m_fftSize < blockSize * 2) {
        m_fftSize <<= 1;
    }
    
    // Initialize EQ with flat response
    m_eqGains.resize(m_fftSize / 2 + 1, 1.0f);
    
    if (!initializeCudaResources()) {
        throw std::runtime_error("Failed to initialize CUDA resources");
    }
}

AudioProcessor::~AudioProcessor() {
    cleanupCudaResources();
}

bool AudioProcessor::initializeCudaResources() {
    try {
        // Create CUDA stream
        CUDA_CHECK(cudaStreamCreate(&m_stream));
        
        // Create CUDA events for timing
        CUDA_CHECK(cudaEventCreate(&m_startEvent));
        CUDA_CHECK(cudaEventCreate(&m_stopEvent));
        
        // Allocate device memory
        CUDA_CHECK(cudaMalloc(&d_inputBuffer, m_fftSize * sizeof(float)));
        CUDA_CHECK(cudaMalloc(&d_outputBuffer, m_fftSize * sizeof(float)));
        CUDA_CHECK(cudaMalloc(&d_tempBuffer, m_fftSize * sizeof(float)));
        CUDA_CHECK(cudaMalloc(&d_freqDomain, m_fftSize * sizeof(cufftComplex)));
        CUDA_CHECK(cudaMalloc(&d_filterResponse, m_fftSize * sizeof(cufftComplex)));
        
        // Create FFT plans
        CUFFT_CHECK(cufftPlan1d(&m_fftPlan, m_fftSize, CUFFT_R2C, 1));
        CUFFT_CHECK(cufftPlan1d(&m_ifftPlan, m_fftSize, CUFFT_C2R, 1));
        
        // Set stream for FFT plans
        CUFFT_CHECK(cufftSetStream(m_fftPlan, m_stream));
        CUFFT_CHECK(cufftSetStream(m_ifftPlan, m_stream));
        
        // Initialize filter response
        updateFilterResponse();
        
        return true;
    } catch (const std::exception& e) {
        std::cerr << "CUDA initialization error: " << e.what() << std::endl;
        return false;
    }
}

void AudioProcessor::cleanupCudaResources() {
    if (d_inputBuffer) cudaFree(d_inputBuffer);
    if (d_outputBuffer) cudaFree(d_outputBuffer);
    if (d_tempBuffer) cudaFree(d_tempBuffer);
    if (d_freqDomain) cudaFree(d_freqDomain);
    if (d_filterResponse) cudaFree(d_filterResponse);
    
    if (m_fftPlan) cufftDestroy(m_fftPlan);
    if (m_ifftPlan) cufftDestroy(m_ifftPlan);
    
    if (m_startEvent) cudaEventDestroy(m_startEvent);
    if (m_stopEvent) cudaEventDestroy(m_stopEvent);
    if (m_stream) cudaStreamDestroy(m_stream);
}

bool AudioProcessor::processBlock(const std::vector<float>& input, std::vector<float>& output) {
    if (input.size() > m_blockSize) {
        std::cerr << "Input block size exceeds maximum block size" << std::endl;
        return false;
    }
    
    // Start timing
    CUDA_CHECK(cudaEventRecord(m_startEvent, m_stream));
    
    // Prepare input buffer (zero-pad if necessary)
    std::vector<float> paddedInput(m_fftSize, 0.0f);
    std::copy(input.begin(), input.end(), paddedInput.begin());
    
    // Copy input to device
    CUDA_CHECK(cudaMemcpyAsync(d_inputBuffer, paddedInput.data(), 
                              m_fftSize * sizeof(float), cudaMemcpyHostToDevice, m_stream));
    
    // Forward FFT
    CUFFT_CHECK(cufftExecR2C(m_fftPlan, d_inputBuffer, d_freqDomain));
    
    // Apply equalizer in frequency domain
    if (m_eqGains.size() > 1) {
        applyEqualizer(d_freqDomain, m_fftSize / 2 + 1);
    }
    
    // Inverse FFT
    CUFFT_CHECK(cufftExecC2R(m_ifftPlan, d_freqDomain, d_outputBuffer));
    
    // Copy back to host
    std::vector<float> hostOutput(m_fftSize);
    CUDA_CHECK(cudaMemcpyAsync(hostOutput.data(), d_outputBuffer, 
                              m_fftSize * sizeof(float), cudaMemcpyDeviceToHost, m_stream));
    
    // Apply time-domain effects
    if (m_compressionRatio > 1.0f || m_distortionAmount > 0.0f) {
        // Copy back to device for time-domain processing
        CUDA_CHECK(cudaMemcpyAsync(d_tempBuffer, hostOutput.data(), 
                                  m_fftSize * sizeof(float), cudaMemcpyHostToDevice, m_stream));
        
        if (m_compressionRatio > 1.0f) {
            applyCompression(d_tempBuffer, input.size());
        }
        
        if (m_distortionAmount > 0.0f) {
            applyDistortion(d_tempBuffer, input.size());
        }
        
        // Copy processed data back
        CUDA_CHECK(cudaMemcpyAsync(hostOutput.data(), d_tempBuffer, 
                                  m_fftSize * sizeof(float), cudaMemcpyDeviceToHost, m_stream));
    }
    
    // Wait for completion and record timing
    CUDA_CHECK(cudaEventRecord(m_stopEvent, m_stream));
    CUDA_CHECK(cudaStreamSynchronize(m_stream));
    CUDA_CHECK(cudaEventElapsedTime(&m_lastProcessingTime, m_startEvent, m_stopEvent));
    
    // Normalize and extract output
    float normalizationFactor = 1.0f / m_fftSize;
    output.resize(input.size());
    for (size_t i = 0; i < input.size(); ++i) {
        output[i] = hostOutput[i] * normalizationFactor;
    }
    
    return true;
}

void AudioProcessor::setEqualizerGains(const std::vector<float>& gains) {
    m_eqGains = gains;
    if (m_eqGains.size() != m_fftSize / 2 + 1) {
        m_eqGains.resize(m_fftSize / 2 + 1, 1.0f);
    }
    updateFilterResponse();
}

void AudioProcessor::setReverbAmount(float amount) {
    m_reverbAmount = std::max(0.0f, std::min(1.0f, amount));
}

void AudioProcessor::setCompressionRatio(float ratio) {
    m_compressionRatio = std::max(1.0f, ratio);
}

void AudioProcessor::setDistortionAmount(float amount) {
    m_distortionAmount = std::max(0.0f, std::min(10.0f, amount));
}

size_t AudioProcessor::getGPUMemoryUsage() const {
    size_t free_mem, total_mem;
    cudaMemGetInfo(&free_mem, &total_mem);
    return total_mem - free_mem;
}

bool AudioProcessor::updateFilterResponse() {
    h_filterResponse.resize(m_fftSize);
    
    // Convert gains to complex filter response
    for (size_t i = 0; i < m_fftSize / 2 + 1; ++i) {
        float gain = (i < m_eqGains.size()) ? m_eqGains[i] : 1.0f;
        h_filterResponse[i].x = gain;
        h_filterResponse[i].y = 0.0f;
    }
    
    // Mirror for negative frequencies
    for (size_t i = 1; i < m_fftSize / 2; ++i) {
        h_filterResponse[m_fftSize - i] = h_filterResponse[i];
    }
    
    // Copy to device
    CUDA_CHECK(cudaMemcpyAsync(d_filterResponse, h_filterResponse.data(),
                              m_fftSize * sizeof(cufftComplex), 
                              cudaMemcpyHostToDevice, m_stream));
    
    return true;
}

void AudioProcessor::applyEqualizer(cufftComplex* freqData, size_t dataSize) {
    int blockSize = 256;
    int gridSize = (dataSize + blockSize - 1) / blockSize;
    equalizerKernel<<<gridSize, blockSize, 0, m_stream>>>(freqData, d_filterResponse, dataSize);
}

void AudioProcessor::applyCompression(float* audioData, size_t dataSize) {
    int blockSize = 256;
    int gridSize = (dataSize + blockSize - 1) / blockSize;
    float threshold = 0.7f;
    compressionKernel<<<gridSize, blockSize, 0, m_stream>>>(audioData, dataSize, 
                                                            m_compressionRatio, threshold);
}

void AudioProcessor::applyDistortion(float* audioData, size_t dataSize) {
    int blockSize = 256;
    int gridSize = (dataSize + blockSize - 1) / blockSize;
    distortionKernel<<<gridSize, blockSize, 0, m_stream>>>(audioData, dataSize, m_distortionAmount);
}

// Utility functions
bool initializeCudaDevice() {
    int deviceCount;
    CUDA_CHECK(cudaGetDeviceCount(&deviceCount));
    
    if (deviceCount == 0) {
        std::cerr << "No CUDA devices found" << std::endl;
        return false;
    }
    
    cudaDeviceProp prop;
    CUDA_CHECK(cudaGetDeviceProperties(&prop, 0));
    
    std::cout << "Using CUDA Device: " << prop.name << std::endl;
    std::cout << "Compute Capability: " << prop.major << "." << prop.minor << std::endl;
    std::cout << "Global Memory: " << prop.totalGlobalMem / (1024*1024) << " MB" << std::endl;
    
    return true;
}

void checkCudaError(cudaError_t error, const char* operation) {
    if (error != cudaSuccess) {
        throw std::runtime_error(std::string("CUDA error in ") + operation + 
                                ": " + cudaGetErrorString(error));
    }
}

void checkCufftError(cufftResult result, const char* operation) {
    if (result != CUFFT_SUCCESS) {
        throw std::runtime_error(std::string("cuFFT error in ") + operation + 
                                ": " + std::to_string(result));
    }
}

// Extern "C" kernel wrapper functions
extern "C" {
    void launchEqualizerKernel(cufftComplex* freqData, cufftComplex* filterResponse, 
                              size_t dataSize, cudaStream_t stream) {
        int blockSize = 256;
        int gridSize = (dataSize + blockSize - 1) / blockSize;
        equalizerKernel<<<gridSize, blockSize, 0, stream>>>(freqData, filterResponse, dataSize);
    }
    
    void launchCompressionKernel(float* audioData, size_t dataSize, 
                                float ratio, float threshold, cudaStream_t stream) {
        int blockSize = 256;
        int gridSize = (dataSize + blockSize - 1) / blockSize;
        compressionKernel<<<gridSize, blockSize, 0, stream>>>(audioData, dataSize, ratio, threshold);
    }
    
    void launchDistortionKernel(float* audioData, size_t dataSize, 
                               float amount, cudaStream_t stream) {
        int blockSize = 256;
        int gridSize = (dataSize + blockSize - 1) / blockSize;
        distortionKernel<<<gridSize, blockSize, 0, stream>>>(audioData, dataSize, amount);
    }
    
    void launchReverbKernel(float* audioData, float* impulseResponse, 
                           size_t audioSize, size_t impulseSize, cudaStream_t stream) {
        int blockSize = 256;
        int gridSize = (audioSize + blockSize - 1) / blockSize;
        reverbKernel<<<gridSize, blockSize, 0, stream>>>(audioData, impulseResponse, 
                                                        audioSize, impulseSize);
    }
}