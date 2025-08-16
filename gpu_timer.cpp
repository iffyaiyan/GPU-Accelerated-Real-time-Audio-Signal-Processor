/**
 * GPU Timer Implementation
 * High-precision timing utilities for CUDA operations
 */

#include "gpu_timer.h"
#include <iostream>
#include <stdexcept>

// GPUTimer Implementation
GPUTimer::GPUTimer() : m_running(false), m_eventsCreated(false), m_elapsedTime(0.0f)
{
    cudaError_t error;
    error = cudaEventCreate(&m_startEvent);
    if (error != cudaSuccess)
    {
        throw std::runtime_error("Failed to create CUDA start event");
    }

    error = cudaEventCreate(&m_stopEvent);
    if (error != cudaSuccess)
    {
        cudaEventDestroy(m_startEvent);
        throw std::runtime_error("Failed to create CUDA stop event");
    }

    m_eventsCreated = true;
}

GPUTimer::~GPUTimer()
{
    if (m_eventsCreated)
    {
        cudaEventDestroy(m_startEvent);
        cudaEventDestroy(m_stopEvent);
    }
}

void GPUTimer::start()
{
    if (m_running)
    {
        std::cerr << "Warning: GPUTimer already running" << std::endl;
        return;
    }

    cudaError_t error = cudaEventRecord(m_startEvent, 0);
    if (error != cudaSuccess)
    {
        throw std::runtime_error("Failed to record start event");
    }

    m_running = true;
}

void GPUTimer::stop()
{
    if (!m_running)
    {
        std::cerr << "Warning: GPUTimer not running" << std::endl;
        return;
    }

    cudaError_t error = cudaEventRecord(m_stopEvent, 0);
    if (error != cudaSuccess)
    {
        throw std::runtime_error("Failed to record stop event");
    }

    error = cudaEventSynchronize(m_stopEvent);
    if (error != cudaSuccess)
    {
        throw std::runtime_error("Failed to synchronize stop event");
    }

    error = cudaEventElapsedTime(&m_elapsedTime, m_startEvent, m_stopEvent);
    if (error != cudaSuccess)
    {
        throw std::runtime_error("Failed to calculate elapsed time");
    }

    m_running = false;
}

float GPUTimer::getElapsedTime() const
{
    return m_elapsedTime;
}

void GPUTimer::reset()
{
    m_running = false;
    m_elapsedTime = 0.0f;
}

// CPUTimer Implementation
CPUTimer::CPUTimer() : m_running(false), m_elapsedTime(0.0f)
{
}

void CPUTimer::start()
{
    if (m_running)
    {
        std::cerr << "Warning: CPUTimer already running" << std::endl;
        return;
    }

    m_startTime = std::chrono::high_resolution_clock::now();
    m_running = true;
}

void CPUTimer::stop()
{
    if (!m_running)
    {
        std::cerr << "Warning: CPUTimer not running" << std::endl;
        return;
    }

    m_stopTime = std::chrono::high_resolution_clock::now();

    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(m_stopTime - m_startTime);
    m_elapsedTime = duration.count() / 1000.0f; // Convert to milliseconds

    m_running = false;
}

float CPUTimer::getElapsedTime() const
{
    return m_elapsedTime;
}

void CPUTimer::reset()
{
    m_running = false;
    m_elapsedTime = 0.0f;
}

// ScopedTimer Implementation
ScopedTimer::ScopedTimer(const char *name, bool useGPU)
    : m_name(name), m_useGPU(useGPU)
{

    if (m_useGPU)
    {
        m_gpuTimer.start();
    }
    else
    {
        m_cpuTimer.start();
    }
}

ScopedTimer::~ScopedTimer()
{
    float elapsedTime;

    if (m_useGPU)
    {
        m_gpuTimer.stop();
        elapsedTime = m_gpuTimer.getElapsedTime();
        std::cout << "[GPU] " << m_name << ": " << elapsedTime << " ms" << std::endl;
    }
    else
    {
        m_cpuTimer.stop();
        elapsedTime = m_cpuTimer.getElapsedTime();
        std::cout << "[CPU] " << m_name << ": " << elapsedTime << " ms" << std::endl;
    }
}