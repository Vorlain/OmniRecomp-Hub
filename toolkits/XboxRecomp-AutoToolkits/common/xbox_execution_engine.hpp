#pragma once
#include "xbox_input_impulse.hpp"
#include "xbox_perf.hpp"
#include "xbox_trace.hpp"
#include "xbox_netplay.hpp"
#include <cstdint>
#include <cstdio>
#include <vector>

class XboxGuestRuntime {
public:
    std::vector<uint8_t> ram;
    XboxInputManager input;
    XboxFramePacer pacer;
    XboxTraceLogger tracer;
    XboxUdpNetplayBridge net;
    uint64_t frames = 0;

    explicit XboxGuestRuntime(size_t ram_mb = 512, double fps = 60.0)
        : ram(ram_mb * 1024 * 1024, 0), pacer(fps) {}

    void step_present(const char* tag) {
        input.poll_all();
        if (++frames == 1) std::printf("[%s EXEC] Guest code executing! Present & Impulse Trigger loop active.\n", tag);
    }
};
