#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <xinput.h>
#pragma comment(lib, "xinput.lib")
#endif

struct NintendoPadState {
    bool connected = false;
    uint32_t buttons = 0;
    float lx = 0.0f, ly = 0.0f;
    float cx = 0.0f, cy = 0.0f;
    float analog_l = 0.0f, analog_r = 0.0f;
    bool touch_down = false;
    float touch_x = 0.0f, touch_y = 0.0f;
    float pointer_x = 0.5f, pointer_y = 0.5f;
    float gyro[3]{0.0f, 0.0f, 0.0f};
    float accel[3]{0.0f, 0.0f, 0.0f};
    uint8_t rumble_low = 0;
    uint8_t rumble_high = 0;
};

class NintendoInputManager {
    std::array<NintendoPadState, 4> pads_{};

    static float norm_axis(int16_t v, int16_t dz) {
        if (v > -dz && v < dz) return 0.0f;
        float f = static_cast<float>(v) / 32767.0f;
        return f < -1.0f ? -1.0f : (f > 1.0f ? 1.0f : f);
    }

public:
    void poll_all() {
#ifdef _WIN32
        for (DWORD i = 0; i < 4; ++i) {
            XINPUT_STATE xs{};
            if (XInputGetState(i, &xs) == ERROR_SUCCESS) {
                auto& p = pads_[i];
                p.connected = true;
                uint32_t b = 0;
                WORD w = xs.Gamepad.wButtons;
                if (w & XINPUT_GAMEPAD_B) b |= (1u << 0);
                if (w & XINPUT_GAMEPAD_A) b |= (1u << 1);
                if (w & XINPUT_GAMEPAD_Y) b |= (1u << 2);
                if (w & XINPUT_GAMEPAD_X) b |= (1u << 3);
                if (w & XINPUT_GAMEPAD_LEFT_SHOULDER) b |= (1u << 4);
                if (w & XINPUT_GAMEPAD_RIGHT_SHOULDER) b |= (1u << 5);
                if (xs.Gamepad.bLeftTrigger > 40) b |= (1u << 6);
                if (xs.Gamepad.bRightTrigger > 40) b |= (1u << 7);
                if (w & XINPUT_GAMEPAD_BACK) b |= (1u << 8);
                if (w & XINPUT_GAMEPAD_START) b |= (1u << 9);
                if (w & XINPUT_GAMEPAD_LEFT_THUMB) b |= (1u << 10);
                if (w & XINPUT_GAMEPAD_RIGHT_THUMB) b |= (1u << 11);
                if (w & XINPUT_GAMEPAD_DPAD_UP) b |= (1u << 12);
                if (w & XINPUT_GAMEPAD_DPAD_DOWN) b |= (1u << 13);
                if (w & XINPUT_GAMEPAD_DPAD_LEFT) b |= (1u << 14);
                if (w & XINPUT_GAMEPAD_DPAD_RIGHT) b |= (1u << 15);
                p.buttons = b;
                p.lx = norm_axis(xs.Gamepad.sThumbLX, XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
                p.ly = norm_axis(xs.Gamepad.sThumbLY, XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
                p.cx = norm_axis(xs.Gamepad.sThumbRX, XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE);
                p.cy = norm_axis(xs.Gamepad.sThumbRY, XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE);
                p.analog_l = static_cast<float>(xs.Gamepad.bLeftTrigger) / 255.0f;
                p.analog_r = static_cast<float>(xs.Gamepad.bRightTrigger) / 255.0f;
                XINPUT_VIBRATION vib{static_cast<WORD>(p.rumble_low * 257), static_cast<WORD>(p.rumble_high * 257)};
                XInputSetState(i, &vib);
            } else {
                pads_[i].connected = false;
            }
        }
#endif
    }

    NintendoPadState& pad(size_t idx = 0) { return pads_[idx & 3]; }
};

