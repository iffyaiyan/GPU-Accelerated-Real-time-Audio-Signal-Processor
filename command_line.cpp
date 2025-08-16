/**
 * Command Line Argument Parser
 * Handles all command line options for the audio processor
 */

#include "command_line.h"
#include <iostream>
#include <sstream>
#include <fstream>
#include <chrono>

CommandLineArgs parseCommandLine(int argc, char *argv[])
{
    CommandLineArgs args;

    // Default values
    args.inputFile = "";
    args.outputFile = "output.wav";
    args.blockSize = 4096;
    args.eqGains = std::vector<float>(10, 1.0f); // 10-band EQ, flat response
    args.reverbAmount = 0.0f;
    args.compressionRatio = 1.0f;
    args.distortionAmount = 0.0f;
    args.generateReport = false;
    args.showHelp = false;
    args.generateTestSignal = false;
    args.testSignalDuration = 5.0f;
    args.testSignalFrequency = 440.0f;

    for (int i = 1; i < argc; ++i)
    {
        std::string arg = argv[i];

        if (arg == "-h" || arg == "--help")
        {
            args.showHelp = true;
        }
        else if (arg == "-i" || arg == "--input")
        {
            if (i + 1 < argc)
            {
                args.inputFile = argv[++i];
            }
            else
            {
                std::cerr << "Error: --input requires a filename" << std::endl;
            }
        }
        else if (arg == "-o" || arg == "--output")
        {
            if (i + 1 < argc)
            {
                args.outputFile = argv[++i];
            }
            else
            {
                std::cerr << "Error: --output requires a filename" << std::endl;
            }
        }
        else if (arg == "-b" || arg == "--block-size")
        {
            if (i + 1 < argc)
            {
                args.blockSize = std::stoi(argv[++i]);
                // Validate block size - cast to size_t for comparison
                if (args.blockSize < 64 || args.blockSize > 32768)
                {
                    std::cerr << "Warning: Block size should be between 64 and 32768" << std::endl;
                    args.blockSize = std::max(static_cast<size_t>(64),
                                              std::min(static_cast<size_t>(32768), args.blockSize));
                }
            }
        }
        else if (arg == "--eq")
        {
            if (i + 1 < argc)
            {
                std::string gainsStr = argv[++i];
                args.eqGains = parseFloatList(gainsStr);
                if (args.eqGains.empty())
                {
                    std::cerr << "Error: Invalid EQ gains format" << std::endl;
                    args.eqGains = std::vector<float>(10, 1.0f);
                }
            }
        }
        else if (arg == "--reverb")
        {
            if (i + 1 < argc)
            {
                args.reverbAmount = std::stof(argv[++i]);
                args.reverbAmount = std::max(0.0f, std::min(1.0f, args.reverbAmount));
            }
        }
        else if (arg == "--compression")
        {
            if (i + 1 < argc)
            {
                args.compressionRatio = std::stof(argv[++i]);
                args.compressionRatio = std::max(1.0f, args.compressionRatio);
            }
        }
        else if (arg == "--distortion")
        {
            if (i + 1 < argc)
            {
                args.distortionAmount = std::stof(argv[++i]);
                args.distortionAmount = std::max(0.0f, std::min(10.0f, args.distortionAmount));
            }
        }
        else if (arg == "--report")
        {
            args.generateReport = true;
        }
        else if (arg == "--test-signal")
        {
            args.generateTestSignal = true;
            if (i + 1 < argc && argv[i + 1][0] != '-')
            {
                args.testSignalFrequency = std::stof(argv[++i]);
            }
        }
        else if (arg == "--duration")
        {
            if (i + 1 < argc)
            {
                args.testSignalDuration = std::stof(argv[++i]);
                args.testSignalDuration = std::max(0.1f, std::min(60.0f, args.testSignalDuration));
            }
        }
        else if (arg == "--preset")
        {
            if (i + 1 < argc)
            {
                std::string preset = argv[++i];
                applyPreset(args, preset);
            }
        }
        else
        {
            std::cerr << "Warning: Unknown argument: " << arg << std::endl;
        }
    }

    // Validation
    if (!args.showHelp && !args.generateTestSignal && args.inputFile.empty())
    {
        std::cerr << "Error: Input file required (use -i or --input)" << std::endl;
        args.showHelp = true;
    }

    return args;
}

std::vector<float> parseFloatList(const std::string &str)
{
    std::vector<float> result;
    std::stringstream ss(str);
    std::string item;

    while (std::getline(ss, item, ','))
    {
        try
        {
            float value = std::stof(item);
            result.push_back(value);
        }
        catch (const std::exception &e)
        {
            std::cerr << "Error parsing float: " << item << std::endl;
            return std::vector<float>();
        }
    }

    return result;
}

void applyPreset(CommandLineArgs &args, const std::string &presetName)
{
    if (presetName == "rock")
    {
        // Rock EQ: Boost bass and treble, slight mid cut
        args.eqGains = {1.5f, 1.3f, 1.0f, 0.8f, 0.8f, 0.9f, 1.1f, 1.3f, 1.4f, 1.5f};
        args.compressionRatio = 3.0f;
        args.distortionAmount = 0.5f;
    }
    else if (presetName == "classical")
    {
        // Classical EQ: Natural, slight bass and treble enhancement
        args.eqGains = {1.1f, 1.0f, 0.95f, 0.9f, 0.9f, 0.95f, 1.0f, 1.05f, 1.1f, 1.15f};
        args.reverbAmount = 0.3f;
        args.compressionRatio = 1.5f;
    }
    else if (presetName == "vocal")
    {
        // Vocal EQ: Enhance midrange for voice clarity
        args.eqGains = {0.8f, 0.9f, 1.1f, 1.3f, 1.4f, 1.3f, 1.1f, 0.9f, 0.8f, 0.8f};
        args.compressionRatio = 4.0f;
    }
    else if (presetName == "electronic")
    {
        // Electronic EQ: Strong bass and treble
        args.eqGains = {2.0f, 1.8f, 1.2f, 0.8f, 0.7f, 0.8f, 1.2f, 1.6f, 1.8f, 2.0f};
        args.distortionAmount = 0.3f;
        args.compressionRatio = 2.5f;
    }
    else
    {
        std::cerr << "Unknown preset: " << presetName << std::endl;
        std::cerr << "Available presets: rock, classical, vocal, electronic" << std::endl;
    }
}

void printUsage()
{
    std::cout << "GPU Audio Signal Processor v1.0\n";
    std::cout << "Usage: audio_processor [options]\n\n";

    std::cout << "Input/Output Options:\n";
    std::cout << "  -i, --input <file>        Input WAV file\n";
    std::cout << "  -o, --output <file>       Output WAV file (default: output.wav)\n";
    std::cout << "  -b, --block-size <size>   Processing block size (default: 4096)\n\n";

    std::cout << "Audio Effects:\n";
    std::cout << "  --eq <gains>              EQ gains as comma-separated values\n";
    std::cout << "                            Example: --eq 1.0,1.2,0.8,1.0,1.1,1.0,0.9,1.2,1.3,1.1\n";
    std::cout << "  --reverb <amount>         Reverb amount (0.0-1.0, default: 0.0)\n";
    std::cout << "  --compression <ratio>     Compression ratio (1.0+, default: 1.0)\n";
    std::cout << "  --distortion <amount>     Distortion amount (0.0-10.0, default: 0.0)\n\n";

    std::cout << "Presets:\n";
    std::cout << "  --preset <name>           Apply audio preset (rock, classical, vocal, electronic)\n\n";

    std::cout << "Test Signal Generation:\n";
    std::cout << "  --test-signal [freq]      Generate test sine wave (default: 440Hz)\n";
    std::cout << "  --duration <seconds>      Test signal duration (default: 5.0)\n\n";

    std::cout << "Other Options:\n";
    std::cout << "  --report                  Generate performance report\n";
    std::cout << "  -h, --help                Show this help message\n\n";

    std::cout << "Examples:\n";
    std::cout << "  audio_processor -i input.wav -o output.wav --preset rock\n";
    std::cout << "  audio_processor --test-signal 1000 --duration 3.0 -o test.wav\n";
    std::cout << "  audio_processor -i music.wav --eq 1.2,1.0,0.8,1.1,1.3,1.0,0.9,1.1,1.2,1.4\n";
}

void generatePerformanceReport(const CommandLineArgs &args, float processingTime, float realTimeRatio)
{
    std::ofstream report("performance_report.txt");

    if (!report.is_open())
    {
        std::cerr << "Failed to create performance report" << std::endl;
        return;
    }

    report << "GPU Audio Processor Performance Report\n";
    report << "======================================\n\n";

    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    report << "Generated: " << std::ctime(&time_t) << "\n";

    report << "Configuration:\n";
    report << "  Input File: " << args.inputFile << "\n";
    report << "  Output File: " << args.outputFile << "\n";
    report << "  Block Size: " << args.blockSize << "\n";

    report << "\nEffects Applied:\n";
    report << "  EQ Bands: " << args.eqGains.size() << "\n";
    report << "  Reverb Amount: " << args.reverbAmount << "\n";
    report << "  Compression Ratio: " << args.compressionRatio << "\n";
    report << "  Distortion Amount: " << args.distortionAmount << "\n";

    report << "\nPerformance Metrics:\n";
    report << "  Processing Time: " << processingTime << " ms\n";
    report << "  Real-time Ratio: " << realTimeRatio << "x\n";

    if (realTimeRatio >= 1.0f)
    {
        report << "  Status: Real-time capable\n";
    }
    else
    {
        report << "  Status: Not real-time capable\n";
    }

    report << "\nRecommendations:\n";
    if (realTimeRatio < 1.0f)
    {
        report << "  - Consider reducing block size for lower latency\n";
        report << "  - Reduce number of effects for better performance\n";
        report << "  - Use a more powerful GPU for real-time processing\n";
    }
    else if (realTimeRatio > 10.0f)
    {
        report << "  - Consider increasing block size for better efficiency\n";
        report << "  - Current configuration has plenty of headroom\n";
    }

    report.close();
    std::cout << "Performance report saved to: performance_report.txt\n";
}