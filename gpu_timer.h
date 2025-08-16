/**
 * GPU Timer Utilities
 * Provides high-precision timing for CUDA operations
 */

#ifndef GPU_TIMER_H
#define GPU_TIMER_H

#include <cuda_runtime.h>
#include <chrono>

class GPUTimer
{
public:
    GPUTimer();
    ~GPUTimer();

    void start();
    void stop();
    float getElapsedTime() const; // Returns time in milliseconds

    void reset();
    bool isRunning() const { return m_running; }

private:
    cudaEvent_t m_startEvent;
    cudaEvent_t m_stopEvent;
    bool m_running;
    bool m_eventsCreated;
    float m_elapsedTime;
};

class CPUTimer
{
public:
    CPUTimer();

    void start();
    void stop();
    float getElapsedTime() const; // Returns time in milliseconds

    void reset();
    bool isRunning() const { return m_running; }

private:
    std::chrono::high_resolution_clock::time_point m_startTime;
    std::chrono::high_resolution_clock::time_point m_stopTime;
    bool m_running;
    float m_elapsedTime;
};

// Utility class for automatic timing
class ScopedTimer
{
public:
    ScopedTimer(const char *name, bool useGPU = true);
    ~ScopedTimer();

private:
    const char *m_name;
    GPUTimer m_gpuTimer;
    CPUTimer m_cpuTimer;
    bool m_useGPU;
};

// Macro for easy scoped timing
#define SCOPE_TIMER(name) ScopedTimer _timer(name)
#define SCOPE_TIMER_GPU(name) ScopedTimer _timer(name, true)
#define SCOPE_TIMER_CPU(name) ScopedTimer _timer(name, false)

#endif // GPU_TIMER_H