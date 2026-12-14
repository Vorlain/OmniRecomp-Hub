#pragma once
#include "nintendo_input.hpp"
#include "nintendo_core.hpp"
#include "nintendo_netplay.hpp"
#include "nintendo_save_manager.hpp"
#include "nintendo_amiibo.hpp"
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

class NintendoGuestRuntime {
public:
    std::vector<uint8_t> ram;
    NintendoInputManager input;
    NintendoFramePacer pacer;
    NintendoTraceLogger tracer;
    NintendoUdpBridge net;
    NintendoSaveStateManager saves;
    NintendoAmiiboManager amiibo;
    uint64_t frames = 0;

    explicit NintendoGuestRuntime(size_t ram_mb = 64, double fps = 60.0)
        : ram(ram_mb * 1024 * 1024, 0), pacer(fps) {}

    void step_vblank(const char* sys_tag) {
        input.poll_all();
        if (++frames == 1) std::printf("[%s EXEC] Guest code executing! VBlank & controller loop active.\n", sys_tag);
    }
};
