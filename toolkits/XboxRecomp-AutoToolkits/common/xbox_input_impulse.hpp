#pragma once
#include <array>
#include <cstdint>
#include <cstring>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <xinput.h>
#pragma comment(lib, "xinput.lib")
#endif

enum class XboxPadBackend : uint8_t {
    None = 0,
    Windows_XInput_WGI = 1,
    Linux_Evdev_HID = 2,
    MacOS_GameController_HID = 3,
};

struct XboxPadState {
    XboxPadBackend backend = XboxPadBackend::None;
    bool connected = false;
    uint32_t buttons = 0;
    float lx = 0.0f, ly = 0.0f;
    float rx = 0.0f, ry = 0.0f;
    float lt = 0.0f, rt = 0.0f;
    uint8_t rumble_left = 0;
    uint8_t rumble_right = 0;
    uint8_t impulse_lt = 0;
    uint8_t impulse_rt = 0;
};

class XboxInputManager {
    std::array<XboxPadState, 4> pads_{};

    static float norm_stick(int16_t v, int16_t deadzone) {
        if (v > -deadzone && v < deadzone) return 0.0f;
        float f = static_cast<float>(v) / 32767.0f;
        return f < -1.0f ? -1.0f : (f > 1.0f ? 1.0f : f);
    }

public:
    static void build_xbox_gip_rumble(const XboxPadState& p, uint8_t pkt[9]) {
        pkt[0] = 0x09; pkt[1] = 0x00; pkt[2] = 0x00;
        pkt[3] = 0x09; pkt[4] = 0x00; pkt[5] = 0x0F;
        pkt[6] = static_cast<uint8_t>((p.impulse_lt * 100) / 255);
        pkt[7] = static_cast<uint8_t>((p.impulse_rt * 100) / 255);
        pkt[8] = static_cast<uint8_t>((p.rumble_left * 100) / 255);
    }

    void poll_all() {
#ifdef _WIN32
        for (DWORD i = 0; i < 4; ++i) {
            XINPUT_STATE xs{};
            if (XInputGetState(i, &xs) == ERROR_SUCCESS) {
                auto& p = pads_[i];
                p.backend = XboxPadBackend::Windows_XInput_WGI;
                p.connected = true;
                uint32_t b = 0;
                WORD w = xs.Gamepad.wButtons;
                if (w & XINPUT_GAMEPAD_A) b |= (1u << 0);
                if (w & XINPUT_GAMEPAD_B) b |= (1u << 1);
                if (w & XINPUT_GAMEPAD_X) b |= (1u << 2);
                if (w & XINPUT_GAMEPAD_Y) b |= (1u << 3);
                if (w & XINPUT_GAMEPAD_LEFT_SHOULDER) b |= (1u << 4);
                if (w & XINPUT_GAMEPAD_RIGHT_SHOULDER) b |= (1u << 5);
                if (w & XINPUT_GAMEPAD_BACK) b |= (1u << 6);
                if (w & XINPUT_GAMEPAD_START) b |= (1u << 7);
                if (w & XINPUT_GAMEPAD_LEFT_THUMB) b |= (1u << 8);
                if (w & XINPUT_GAMEPAD_RIGHT_THUMB) b |= (1u << 9);
                if (w & XINPUT_GAMEPAD_DPAD_UP) b |= (1u << 10);
                if (w & XINPUT_GAMEPAD_DPAD_DOWN) b |= (1u << 11);
                if (w & XINPUT_GAMEPAD_DPAD_LEFT) b |= (1u << 12);
                if (w & XINPUT_GAMEPAD_DPAD_RIGHT) b |= (1u << 13);
                p.buttons = b;
                p.lx = norm_stick(xs.Gamepad.sThumbLX, XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
                p.ly = norm_stick(xs.Gamepad.sThumbLY, XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
                p.rx = norm_stick(xs.Gamepad.sThumbRX, XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE);
                p.ry = norm_stick(xs.Gamepad.sThumbRY, XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE);
                p.lt = static_cast<float>(xs.Gamepad.bLeftTrigger) / 255.0f;
                p.rt = static_cast<float>(xs.Gamepad.bRightTrigger) / 255.0f;
                XINPUT_VIBRATION vib{static_cast<WORD>(p.rumble_left * 257), static_cast<WORD>(p.rumble_right * 257)};
                XInputSetState(i, &vib);
            } else {
                pads_[i].connected = false;
            }
        }
#elif defined(__APPLE__)
        pads_[0].backend = XboxPadBackend::MacOS_GameController_HID;
#elif defined(__linux__)
        pads_[0].backend = XboxPadBackend::Linux_Evdev_HID;
#endif
    }

    XboxPadState& pad(size_t i = 0) { return pads_[i & 3]; }
};
