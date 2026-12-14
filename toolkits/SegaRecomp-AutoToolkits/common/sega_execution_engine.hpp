#pragma once
#include "sega_core.hpp"
#include "sega_netplay.hpp"
#include "sega_hid_controllers.hpp"
#include "sega_vmu_display.hpp"
#include <cstdint>
#include <cstdio>
#include <vector>

class SegaGuestRuntime {
public:
    std::vector<uint8_t> ram;
    SegaInputManager input;
    SegaFramePacer pacer;
    SegaTraceLogger tracer;
    SegaUdpNetplayBridge net;
    DreamcastVmuUnit vmu;
    uint64_t frames = 0;

    explicit SegaGuestRuntime(size_t ram_mb = 32, double fps = 60.0)
        : ram(ram_mb * 1024 * 1024, 0), pacer(fps) {}

    void step_vblank(const char* tag) {
        input.poll_all();
        if (++frames == 1) std::printf("[%s EXEC] Guest code executing! VBlank & Sega HID/VMU loop active.\n", tag);
    }
};
