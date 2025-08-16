/**
 * GPU-Accelerated Real-time Audio Signal Processor
 * Author: [iffy (irfan) Name]
 * Description: High-performance audio equalizer and effects processor using CUDA
 */

#include <iostream>
#include <vector>
#include <chrono>
#include <string>
#include <memory>
#include "audio_processor.h" // Include this first for AudioData definition
#include "wav_reader.h"
#include "gpu_timer.h"
#include "command_line.h"

int main(int argc, char *argv[])
{
    try
    {
        // Parse command line arguments
        CommandLineArgs args = parseCommandLine(argc, argv);

        if (args.showHelp)
        {
            printUsage();
            return 0;
        }

        std::cout << "GPU Audio Signal Processor v1.0\n";
        std::cout << "================================\n\n";

        // Initialize CUDA device
        if (!initializeCudaDevice())
        {
            std::cerr << "Failed to initialize CUDA device\n";
            return -1;
        }

        // Load audio file or generate test signal
        WavReader wavReader;
        AudioData audioData;

        if (args.generateTestSignal)
        {
            std::cout << "Generating test signal: " << args.testSignalFrequency << " Hz, "
                      << args.testSignalDuration << " seconds\n";

            if (!wavReader.generateTestSignal(audioData, 44100, args.testSignalDuration,
                                              args.testSignalFrequency))
            {
                std::cerr << "Failed to generate test signal\n";
                return -1;
            }
        }
        else
        {
            std::cout << "Loading audio file: " << args.inputFile << "\n";
            if (!wavReader.loadWavFile(args.inputFile, audioData))
            {
                std::cerr << "Failed to load audio file\n";
                return -1;
            }
        }

        std::cout << "Audio loaded successfully:\n";
        std::cout << "  Sample Rate: " << audioData.sampleRate << " Hz\n";
        std::cout << "  Channels: " << audioData.channels << "\n";
        std::cout << "  Samples: " << audioData.numSamples << "\n";
        std::cout << "  Duration: " << (float)audioData.numSamples / audioData.sampleRate << " seconds\n\n";

        // Initialize GPU audio processor
        std::unique_ptr<AudioProcessor> processor =
            std::make_unique<AudioProcessor>(audioData.sampleRate, args.blockSize);

        // Configure effects based on command line arguments
        processor->setEqualizerGains(args.eqGains);
        processor->setReverbAmount(args.reverbAmount);
        processor->setCompressionRatio(args.compressionRatio);

        // Process audio in blocks
        std::cout << "Processing audio with GPU acceleration...\n";

        GPUTimer timer;
        timer.start();

        std::vector<float> processedAudio;
        processedAudio.reserve(audioData.numSamples);

        size_t totalBlocks = (audioData.numSamples + args.blockSize - 1) / args.blockSize;
        size_t processedBlocks = 0;

        for (size_t offset = 0; offset < audioData.numSamples; offset += args.blockSize)
        {
            size_t currentBlockSize = std::min(args.blockSize, audioData.numSamples - offset);

            // Extract block
            std::vector<float> inputBlock(audioData.samples.begin() + offset,
                                          audioData.samples.begin() + offset + currentBlockSize);

            // Process block on GPU
            std::vector<float> outputBlock;
            processor->processBlock(inputBlock, outputBlock);

            // Append to output
            processedAudio.insert(processedAudio.end(), outputBlock.begin(), outputBlock.end());

            processedBlocks++;
            if (processedBlocks % 100 == 0 || processedBlocks == totalBlocks)
            {
                std::cout << "Progress: " << (100 * processedBlocks / totalBlocks) << "%\r" << std::flush;
            }
        }

        timer.stop();
        std::cout << "\nProcessing completed!\n";

        // Performance metrics
        float processingTime = timer.getElapsedTime();
        float audioLength = (float)audioData.numSamples / audioData.sampleRate;
        float realTimeRatio = audioLength / (processingTime / 1000.0f);

        std::cout << "\nPerformance Metrics:\n";
        std::cout << "  Processing Time: " << processingTime << " ms\n";
        std::cout << "  Audio Length: " << audioLength << " seconds\n";
        std::cout << "  Real-time Ratio: " << realTimeRatio << "x\n";
        std::cout << "  Throughput: " << (audioData.numSamples / 1000000.0f) / (processingTime / 1000.0f)
                  << " MSamples/sec\n\n";

        // Save processed audio
        std::cout << "Saving processed audio to: " << args.outputFile << "\n";
        AudioData outputData = audioData;
        outputData.samples = processedAudio;

        if (!wavReader.saveWavFile(args.outputFile, outputData))
        {
            std::cerr << "Failed to save output file\n";
            return -1;
        }

        // Generate performance report
        if (args.generateReport)
        {
            generatePerformanceReport(args, processingTime, realTimeRatio);
        }

        std::cout << "Processing completed successfully!\n";

        // Cleanup CUDA resources
        cudaDeviceReset();
    }
    catch (const std::exception &e)
    {
        std::cerr << "Error: " << e.what() << "\n";
        return -1;
    }

    return 0;
}