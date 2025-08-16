/**
 * WAV File Reader/Writer Implementation
 * Supports loading and saving WAV audio files
 */

#include "wav_reader.h"
#include "audio_processor.h" // For AudioData definition
#include <fstream>
#include <iostream>
#include <cstring>
#include <algorithm>
#include <cmath>

#pragma pack(push, 1)
struct WavHeader
{
    char riff[4];           // "RIFF"
    uint32_t fileSize;      // File size - 8 bytes
    char wave[4];           // "WAVE"
    char fmt[4];            // "fmt "
    uint32_t fmtSize;       // Format chunk size
    uint16_t audioFormat;   // Audio format (1 = PCM)
    uint16_t numChannels;   // Number of channels
    uint32_t sampleRate;    // Sample rate
    uint32_t byteRate;      // Byte rate
    uint16_t blockAlign;    // Block align
    uint16_t bitsPerSample; // Bits per sample
    char data[4];           // "data"
    uint32_t dataSize;      // Data size
};
#pragma pack(pop)

WavReader::WavReader() = default;
WavReader::~WavReader() = default;

bool WavReader::loadWavFile(const std::string &filename, AudioData &audioData)
{
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open())
    {
        std::cerr << "Failed to open file: " << filename << std::endl;
        return false;
    }

    // Read WAV header
    WavHeader header;
    file.read(reinterpret_cast<char *>(&header), sizeof(header));

    if (!file.good())
    {
        std::cerr << "Failed to read WAV header" << std::endl;
        return false;
    }

    // Validate WAV format
    if (std::strncmp(header.riff, "RIFF", 4) != 0 ||
        std::strncmp(header.wave, "WAVE", 4) != 0 ||
        std::strncmp(header.fmt, "fmt ", 4) != 0 ||
        std::strncmp(header.data, "data", 4) != 0)
    {
        std::cerr << "Invalid WAV file format" << std::endl;
        return false;
    }

    if (header.audioFormat != 1)
    {
        std::cerr << "Only PCM format is supported" << std::endl;
        return false;
    }

    if (header.bitsPerSample != 16 && header.bitsPerSample != 32)
    {
        std::cerr << "Only 16-bit and 32-bit samples are supported" << std::endl;
        return false;
    }

    // Set audio data properties
    audioData.sampleRate = header.sampleRate;
    audioData.channels = header.numChannels;
    audioData.numSamples = header.dataSize / (header.bitsPerSample / 8) / header.numChannels;

    // Read audio samples
    audioData.samples.resize(audioData.numSamples * audioData.channels);

    if (header.bitsPerSample == 16)
    {
        std::vector<int16_t> rawSamples(audioData.numSamples * audioData.channels);
        file.read(reinterpret_cast<char *>(rawSamples.data()),
                  audioData.numSamples * audioData.channels * sizeof(int16_t));

        if (!file.good())
        {
            std::cerr << "Failed to read audio samples" << std::endl;
            return false;
        }

        // Convert to float [-1.0, 1.0]
        for (size_t i = 0; i < rawSamples.size(); ++i)
        {
            audioData.samples[i] = static_cast<float>(rawSamples[i]) / 32768.0f;
        }
    }
    else if (header.bitsPerSample == 32)
    {
        std::vector<int32_t> rawSamples(audioData.numSamples * audioData.channels);
        file.read(reinterpret_cast<char *>(rawSamples.data()),
                  audioData.numSamples * audioData.channels * sizeof(int32_t));

        if (!file.good())
        {
            std::cerr << "Failed to read audio samples" << std::endl;
            return false;
        }

        // Convert to float [-1.0, 1.0]
        for (size_t i = 0; i < rawSamples.size(); ++i)
        {
            audioData.samples[i] = static_cast<float>(rawSamples[i]) / 2147483648.0f;
        }
    }

    file.close();
    return true;
}

bool WavReader::saveWavFile(const std::string &filename, const AudioData &audioData)
{
    std::ofstream file(filename, std::ios::binary);
    if (!file.is_open())
    {
        std::cerr << "Failed to create output file: " << filename << std::endl;
        return false;
    }

    // Prepare header
    WavHeader header;
    std::memcpy(header.riff, "RIFF", 4);
    std::memcpy(header.wave, "WAVE", 4);
    std::memcpy(header.fmt, "fmt ", 4);
    std::memcpy(header.data, "data", 4);

    header.fmtSize = 16;
    header.audioFormat = 1;
    header.numChannels = audioData.channels;
    header.sampleRate = audioData.sampleRate;
    header.bitsPerSample = 16;
    header.blockAlign = header.numChannels * (header.bitsPerSample / 8);
    header.byteRate = header.sampleRate * header.blockAlign;
    header.dataSize = audioData.samples.size() * sizeof(int16_t);
    header.fileSize = sizeof(WavHeader) - 8 + header.dataSize;

    // Write header
    file.write(reinterpret_cast<const char *>(&header), sizeof(header));

    if (!file.good())
    {
        std::cerr << "Failed to write WAV header" << std::endl;
        return false;
    }

    // Convert float samples to 16-bit integers and write
    std::vector<int16_t> intSamples(audioData.samples.size());
    for (size_t i = 0; i < audioData.samples.size(); ++i)
    {
        // Clamp to [-1.0, 1.0] and convert to 16-bit
        float clampedSample = std::max(-1.0f, std::min(1.0f, audioData.samples[i]));
        intSamples[i] = static_cast<int16_t>(clampedSample * 32767.0f);
    }

    file.write(reinterpret_cast<const char *>(intSamples.data()),
               intSamples.size() * sizeof(int16_t));

    if (!file.good())
    {
        std::cerr << "Failed to write audio samples" << std::endl;
        return false;
    }

    file.close();
    return true;
}

bool WavReader::generateTestSignal(AudioData &audioData, int sampleRate,
                                   float duration, float frequency)
{
    audioData.sampleRate = sampleRate;
    audioData.channels = 1;
    audioData.numSamples = static_cast<size_t>(sampleRate * duration);
    audioData.samples.resize(audioData.numSamples);

    const float twoPi = 2.0f * 3.14159265359f;
    const float phaseIncrement = twoPi * frequency / sampleRate;

    for (size_t i = 0; i < audioData.numSamples; ++i)
    {
        float phase = phaseIncrement * i;
        audioData.samples[i] = 0.5f * std::sin(phase);
    }

    return true;
}

bool WavReader::generateSweepSignal(AudioData &audioData, int sampleRate,
                                    float duration, float startFreq, float endFreq)
{
    audioData.sampleRate = sampleRate;
    audioData.channels = 1;
    audioData.numSamples = static_cast<size_t>(sampleRate * duration);
    audioData.samples.resize(audioData.numSamples);

    const float twoPi = 2.0f * 3.14159265359f;
    float phase = 0.0f;

    for (size_t i = 0; i < audioData.numSamples; ++i)
    {
        float t = static_cast<float>(i) / sampleRate;
        float frequency = startFreq + (endFreq - startFreq) * (t / duration);
        float phaseIncrement = twoPi * frequency / sampleRate;

        audioData.samples[i] = 0.5f * std::sin(phase);
        phase += phaseIncrement;

        // Keep phase in reasonable range
        if (phase > twoPi)
        {
            phase -= twoPi;
        }
    }

    return true;
}