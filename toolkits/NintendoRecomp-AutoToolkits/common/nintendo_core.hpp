#pragma once
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <mutex>
#include <thread>
#include <unordered_set>

#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
#include <immintrin.h>
using NinVec128 = __m128;
inline NinVec128 nin_vadd_f32(NinVec128 a, NinVec128 b) { return _mm_add_ps(a, b); }
inline NinVec128 nin_vmul_f32(NinVec128 a, NinVec128 b) { return _mm_mul_ps(a, b); }
#define NIN_CPU_PAUSE() _mm_pause()
#elif defined(__aarch64__) || defined(_M_ARM64)
#include <arm_neon.h>
using NinVec128 = float32x4_t;
inline NinVec128 nin_vadd_f32(NinVec128 a, NinVec128 b) { return vaddq_f32(a, b); }
inline NinVec128 nin_vmul_f32(NinVec128 a, NinVec128 b) { return vmulq_f32(a, b); }
#define NIN_CPU_PAUSE() __asm__ __volatile__("yield" ::: "memory")
#else
struct NinVec128 { float f[4]{}; };
inline NinVec128 nin_vadd_f32(NinVec128 a, NinVec128 b) { return {{a.f[0]+b.f[0], a.f[1]+b.f[1], a.f[2]+b.f[2], a.f[3]+b.f[3]}}; }
inline NinVec128 nin_vmul_f32(NinVec128 a, NinVec128 b) { return {{a.f[0]*b.f[0], a.f[1]*b.f[1], a.f[2]*b.f[2], a.f[3]*b.f[3]}}; }
#define NIN_CPU_PAUSE() std::this_thread::yield()
#endif

class NintendoFramePacer {
    using Clock = std::chrono::high_resolution_clock;
    Clock::time_point last_ = Clock::now();
    double fps_ = 60.0;

public:
    explicit NintendoFramePacer(double fps = 60.0) : fps_(fps) {}
    void wait_next_frame() {
        auto deadline = last_ + std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(1.0 / fps_));
        if (deadline > Clock::now() + std::chrono::milliseconds(2)) {
            std::this_thread::sleep_until(deadline - std::chrono::milliseconds(2));
        }
        while (Clock::now() < deadline) {
            NIN_CPU_PAUSE();
        }
        last_ = Clock::now();
    }
};

class NintendoTraceLogger {
    std::mutex mtx_;
    std::unordered_set<uint64_t> seen_;
    std::ofstream out_;

public:
    explicit NintendoTraceLogger(const char* path = "nintendo_trace_misses.jsonl")
        : out_(path, std::ios::app) {}

    void log_miss(const char* system, const char* kind, uint64_t pc, uint64_t detail) {
        std::lock_guard<std::mutex> lock(mtx_);
        uint64_t key = (pc << 16) ^ detail;
        if (seen_.insert(key).second && out_) {
            char buf[256];
            std::snprintf(buf, sizeof(buf),
                "{\"system\":\"%s\",\"kind\":\"%s\",\"pc\":\"0x%llX\",\"detail\":\"0x%llX\"}\n",
                system, kind, static_cast<unsigned long long>(pc), static_cast<unsigned long long>(detail));
            out_ << buf;
            out_.flush();
        }
    }
};
