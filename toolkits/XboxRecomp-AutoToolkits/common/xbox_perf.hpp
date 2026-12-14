#pragma once
#include <chrono>
#include <cstdint>
#include <thread>

#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
#include <immintrin.h>
#define XBOX_CPU_RELAX() _mm_pause()
#elif defined(__aarch64__) || defined(_M_ARM64)
#define XBOX_CPU_RELAX() __asm__ __volatile__("yield" ::: "memory")
#else
#define XBOX_CPU_RELAX() std::this_thread::yield()
#endif

class XboxFramePacer {
    using Clock = std::chrono::high_resolution_clock;
    Clock::time_point last_ = Clock::now();
    double fps_ = 60.0;

public:
    explicit XboxFramePacer(double fps = 60.0) : fps_(fps) {}
    void set_fps(double fps) { fps_ = fps > 1.0 ? fps : 60.0; }
    void wait_next_frame() {
        auto deadline = last_ + std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(1.0 / fps_));
        if (deadline > Clock::now() + std::chrono::milliseconds(2)) {
            std::this_thread::sleep_until(deadline - std::chrono::milliseconds(2));
        }
        while (Clock::now() < deadline) {
            XBOX_CPU_RELAX();
        }
        last_ = Clock::now();
    }
};
