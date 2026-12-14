#pragma once
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_set>
#include <vector>

#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
#include <immintrin.h>
using SegaVec128 = __m128;
inline SegaVec128 sega_vadd_f32(SegaVec128 a, SegaVec128 b) { return _mm_add_ps(a, b); }
inline SegaVec128 sega_vmul_f32(SegaVec128 a, SegaVec128 b) { return _mm_mul_ps(a, b); }
#define SEGA_CPU_PAUSE() _mm_pause()
#elif defined(__aarch64__) || defined(_M_ARM64)
#include <arm_neon.h>
using SegaVec128 = float32x4_t;
inline SegaVec128 sega_vadd_f32(SegaVec128 a, SegaVec128 b) { return vaddq_f32(a, b); }
inline SegaVec128 sega_vmul_f32(SegaVec128 a, SegaVec128 b) { return vmulq_f32(a, b); }
#define SEGA_CPU_PAUSE() __asm__ __volatile__("yield" ::: "memory")
#else
struct SegaVec128 { float f[4]{}; };
inline SegaVec128 sega_vadd_f32(SegaVec128 a, SegaVec128 b) { return {{a.f[0]+b.f[0], a.f[1]+b.f[1], a.f[2]+b.f[2], a.f[3]+b.f[3]}}; }
inline SegaVec128 sega_vmul_f32(SegaVec128 a, SegaVec128 b) { return {{a.f[0]*b.f[0], a.f[1]*b.f[1], a.f[2]*b.f[2], a.f[3]*b.f[3]}}; }
#define SEGA_CPU_PAUSE() std::this_thread::yield()
#endif

struct SegaPadState {
    bool connected = false;
    uint32_t buttons = 0;
    float lx = 0.0f, ly = 0.0f;
    float analog_l = 0.0f, analog_r = 0.0f;
    uint8_t purupuru_rumble = 0;
    std::array<uint8_t, 192> vmu_lcd_bitmap{};
};

class SegaFramePacer {
    using Clock = std::chrono::high_resolution_clock;
    Clock::time_point last_ = Clock::now();
    double fps_ = 60.0;

public:
    explicit SegaFramePacer(double fps = 60.0) : fps_(fps) {}
    void wait_next_frame() {
        auto deadline = last_ + std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(1.0 / fps_));
        if (deadline > Clock::now() + std::chrono::milliseconds(2)) {
            std::this_thread::sleep_until(deadline - std::chrono::milliseconds(2));
        }
        while (Clock::now() < deadline) {
            SEGA_CPU_PAUSE();
        }
        last_ = Clock::now();
    }
};

class SegaTraceLogger {
    std::mutex mtx_;
    std::unordered_set<uint64_t> seen_;
    std::ofstream out_;

public:
    explicit SegaTraceLogger(const char* path = "sega_trace_misses.jsonl")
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

class SegaSaveStateManager {
    std::deque<std::vector<uint8_t>> rewind_ring_;

public:
    bool save_state(const std::string& path, const std::vector<uint8_t>& ram) {
        std::filesystem::create_directories(std::filesystem::path(path).parent_path());
        std::ofstream out(path, std::ios::binary);
        if (!out) return false;
        out.write("SEGASTAT", 8);
        uint32_t sz = static_cast<uint32_t>(ram.size());
        out.write(reinterpret_cast<const char*>(&sz), 4);
        if (!ram.empty()) out.write(reinterpret_cast<const char*>(ram.data()), ram.size());
        return true;
    }

    void push_rewind(const std::vector<uint8_t>& ram) {
        if (ram.empty() || ram.size() > 32 * 1024 * 1024) return;
        if (rewind_ring_.size() >= 180) rewind_ring_.pop_front();
        rewind_ring_.push_back(ram);
    }
};
