#pragma once
#include "nintendo_input.hpp"
#include <vector>

#ifdef _WIN32
#include <setupapi.h>
#pragma comment(lib, "setupapi.lib")

struct NinHiddAttributes {
    ULONG Size;
    USHORT VendorID;
    USHORT ProductID;
    USHORT VersionNumber;
};

using NinHidD_GetHidGuid_t = void(__stdcall*)(GUID*);
using NinHidD_GetAttributes_t = BOOLEAN(__stdcall*)(HANDLE, NinHiddAttributes*);

enum class NintendoHardwarePad : uint8_t {
    None = 0,
    Switch_Pro = 1,
    JoyCon_L = 2,
    JoyCon_R = 3,
    Switch2_Pro_Or_JoyCon2 = 4,
    GameCube_Adapter_4Port = 5,
};

class NintendoHidDriver {
    HANDLE dev_ = INVALID_HANDLE_VALUE;
    NintendoHardwarePad hw_type_ = NintendoHardwarePad::None;
    uint8_t pkt_counter_ = 0;

public:
    ~NintendoHidDriver() { close(); }

    void close() {
        if (dev_ != INVALID_HANDLE_VALUE) {
            CloseHandle(dev_);
            dev_ = INVALID_HANDLE_VALUE;
        }
    }

    bool open_first_nintendo_device() {
        if (dev_ != INVALID_HANDLE_VALUE) return true;
        HMODULE hid = LoadLibraryA("hid.dll");
        if (!hid) return false;

        auto get_guid = reinterpret_cast<NinHidD_GetHidGuid_t>(GetProcAddress(hid, "HidD_GetHidGuid"));
        auto get_attr = reinterpret_cast<NinHidD_GetAttributes_t>(GetProcAddress(hid, "HidD_GetAttributes"));
        if (!get_guid || !get_attr) return false;

        GUID guid{};
        get_guid(&guid);
        HDEVINFO info = SetupDiGetClassDevsA(&guid, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
        if (info == INVALID_HANDLE_VALUE) return false;

        SP_DEVICE_INTERFACE_DATA if_data{};
        if_data.cbSize = sizeof(SP_DEVICE_INTERFACE_DATA);

        for (DWORD i = 0; SetupDiEnumDeviceInterfaces(info, nullptr, &guid, i, &if_data); ++i) {
            DWORD req = 0;
            SetupDiGetDeviceInterfaceDetailA(info, &if_data, nullptr, 0, &req, nullptr);
            if (req == 0) continue;

            std::vector<uint8_t> buf(req, 0);
            auto* detail = reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_A*>(buf.data());
            detail->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_A);
            if (!SetupDiGetDeviceInterfaceDetailA(info, &if_data, detail, req, nullptr, nullptr)) continue;

            HANDLE h = CreateFileA(detail->DevicePath, GENERIC_READ | GENERIC_WRITE,
                                   FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, nullptr);
            if (h == INVALID_HANDLE_VALUE) continue;

            NinHiddAttributes attr{};
            attr.Size = sizeof(NinHiddAttributes);
            if (get_attr(h, &attr) && attr.VendorID == 0x057E) {
                if (attr.ProductID == 0x2009) hw_type_ = NintendoHardwarePad::Switch_Pro;
                else if (attr.ProductID == 0x2006) hw_type_ = NintendoHardwarePad::JoyCon_L;
                else if (attr.ProductID == 0x2007) hw_type_ = NintendoHardwarePad::JoyCon_R;
                else if (attr.ProductID == 0x2066 || attr.ProductID == 0x2067 || attr.ProductID == 0x2069)
                    hw_type_ = NintendoHardwarePad::Switch2_Pro_Or_JoyCon2;
                else if (attr.ProductID == 0x0337) hw_type_ = NintendoHardwarePad::GameCube_Adapter_4Port;

                if (hw_type_ != NintendoHardwarePad::None) {
                    dev_ = h;
                    SetupDiDestroyDeviceInfoList(info);
                    return true;
                }
            }
            CloseHandle(h);
        }
        SetupDiDestroyDeviceInfoList(info);
        return false;
    }

    // Sends standard Switch Pro / Joy-Con / Joy-Con 2 HD Rumble USB/BT Output Report (Report ID 0x10)
    void send_hd_rumble(const NintendoPadState& pad) {
        if (!open_first_nintendo_device()) return;
        OVERLAPPED ov{};
        DWORD written = 0;

        if (hw_type_ == NintendoHardwarePad::GameCube_Adapter_4Port) {
            uint8_t gc_rumble[5] = {0x11, static_cast<uint8_t>(pad.rumble_low > 20 ? 1 : 0), 0, 0, 0};
            WriteFile(dev_, gc_rumble, sizeof(gc_rumble), &written, &ov);
            return;
        }

        uint8_t report[49]{};
        report[0] = 0x10; // HD Rumble Only output report
        report[1] = (pkt_counter_++) & 0x0F;
        // Neutral HD Rumble data when idle, modulated amplitude when active
        if (pad.rumble_low == 0 && pad.rumble_high == 0) {
            report[2] = 0x00; report[3] = 0x01; report[4] = 0x40; report[5] = 0x40;
            report[6] = 0x00; report[7] = 0x01; report[8] = 0x40; report[9] = 0x40;
        } else {
            report[2] = 0x10; report[3] = static_cast<uint8_t>(pad.rumble_high >> 1);
            report[4] = 0x80; report[5] = static_cast<uint8_t>(pad.rumble_low >> 1);
            std::memcpy(&report[6], &report[2], 4);
        }
        WriteFile(dev_, report, sizeof(report), &written, &ov);
    }

    NintendoHardwarePad active_hardware() const { return hw_type_; }
};
#endif
