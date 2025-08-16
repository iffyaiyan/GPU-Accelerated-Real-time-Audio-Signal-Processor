/**
 * Command Line Argument Parser - Header File
 */

#ifndef COMMAND_LINE_H
#define COMMAND_LINE_H

#include <string>
#include <vector>
#include <chrono>

struct CommandLineArgs
{
    std::string inputFile;
    std::string outputFile;
    size_t blockSize;
    std::vector<float> eqGains;
    float reverbAmount;
    float compressionRatio;
    float distortionAmount;
    bool generateReport;
    bool showHelp;
    bool generateTestSignal;
    float testSignalDuration;
    float testSignalFrequency;
};

// Parse command line arguments
CommandLineArgs parseCommandLine(int argc, char *argv[]);

// Utility functions
std::vector<float> parseFloatList(const std::string &str);
void applyPreset(CommandLineArgs &args, const std::string &presetName);
void printUsage();
void generatePerformanceReport(const CommandLineArgs &args, float processingTime, float realTimeRatio);

#endif // COMMAND_LINE_H