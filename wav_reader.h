/**
 * WAV File Reader/Writer - Header File
 * Provides functionality for loading and saving WAV audio files
 */

#ifndef WAV_READER_H
#define WAV_READER_H

#include <string>
#include <vector>
#include <cstdint>

// Forward declaration - actual definition is in audio_processor.h
struct AudioData;

class WavReader
{
public:
    WavReader();
    ~WavReader();

    // Load WAV file into AudioData structure
    bool loadWavFile(const std::string &filename, AudioData &audioData);

    // Save AudioData to WAV file
    bool saveWavFile(const std::string &filename, const AudioData &audioData);

    // Generate test signals for demonstration
    bool generateTestSignal(AudioData &audioData, int sampleRate = 44100,
                            float duration = 1.0f, float frequency = 440.0f);

    bool generateSweepSignal(AudioData &audioData, int sampleRate = 44100,
                             float duration = 5.0f, float startFreq = 20.0f, float endFreq = 20000.0f);

    // Utility functions
    static float calculateRMS(const std::vector<float> &samples);
    static float findPeakAmplitude(const std::vector<float> &samples);
    static void normalizeAudio(std::vector<float> &samples, float targetLevel = 0.9f);

private:
    // Helper functions for different bit depths
    bool readSamples16Bit(std::ifstream &file, AudioData &audioData, size_t numSamples);
    bool readSamples32Bit(std::ifstream &file, AudioData &audioData, size_t numSamples);

    bool writeSamples16Bit(std::ofstream &file, const AudioData &audioData);
    bool writeSamples32Bit(std::ofstream &file, const AudioData &audioData);
};

#endif // WAV_READER_H