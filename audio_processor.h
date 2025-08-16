/**
 * GPU Audio Processor - Header File
 * Implements real-time audio effects using CUDA acceleration
 */

#ifndef AUDIO_PROCESSOR_H
#define AUDIO_PROCESSOR_H

#include <vector>
#include <memory>
#include <cuda_runtime.h>
#include <cufft.h>

struct AudioData
{
    std::vector<float> samples;
    int sampleRate;
    int channels;
    size_t numSamples;
};

class AudioProcessor
{
public:
    AudioProcessor(int sampleRate, size_t blockSize);
    ~AudioProcessor();

    // Main processing function
    bool processBlock(const std::vector<float> &input, std::vector<float> &output);

    // Effect configuration
    void setEqualizerGains(const std::vector<float> &gains);
    void setReverbAmount(float amount);
    void setCompressionRatio(float ratio);
    void setDistortionAmount(float amount);

    // Performance monitoring
    float getLastProcessingTime() const { return m_lastProcessingTime; }
    size_t getGPUMemoryUsage() const;

private:
    // Core parameters
    int m_sampleRate;
    size_t m_blockSize;
    size_t m_fftSize;

    // CUDA resources
    cudaStream_t m_stream;
    cufftHandle m_fftPlan;
    cufftHandle m_ifftPlan;

    // Device memory pointers
    float *d_inputBuffer;
    float *d_outputBuffer;
    float *d_tempBuffer;
    cufftComplex *d_freqDomain;
    cufftComplex *d_filterResponse;

    // Host memory for filter coefficients
    std::vector<float> m_eqGains;
    std::vector<cufftComplex> h_filterResponse;

    // Effect parameters
    float m_reverbAmount;
    float m_compressionRatio;
    float m_distortionAmount;

    // Performance tracking
    cudaEvent_t m_startEvent, m_stopEvent;
    float m_lastProcessingTime;

    // Private methods
    bool initializeCudaResources();
    void cleanupCudaResources();
    bool updateFilterResponse();
    void generateReverbImpulse();

    // Effect processing kernels
    void applyEqualizer(cufftComplex *freqData, size_t dataSize);
    void applyReverb(float *audioData, size_t dataSize);
    void applyCompression(float *audioData, size_t dataSize);
    void applyDistortion(float *audioData, size_t dataSize);
};

// Utility functions
bool initializeCudaDevice();
void checkCudaError(cudaError_t error, const char *operation);
void checkCufftError(cufftResult result, const char *operation);

// Kernel declarations
extern "C"
{
    void launchEqualizerKernel(cufftComplex *freqData, cufftComplex *filterResponse,
                               size_t dataSize, cudaStream_t stream);

    void launchCompressionKernel(float *audioData, size_t dataSize,
                                 float ratio, float threshold, cudaStream_t stream);

    void launchDistortionKernel(float *audioData, size_t dataSize,
                                float amount, cudaStream_t stream);

    void launchReverbKernel(float *audioData, float *impulseResponse,
                            size_t audioSize, size_t impulseSize, cudaStream_t stream);
}

#endif // AUDIO_PROCESSOR_H