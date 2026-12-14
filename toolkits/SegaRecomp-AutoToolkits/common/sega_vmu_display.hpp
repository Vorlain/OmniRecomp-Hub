#pragma once
#include <array>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

// Dreamcast 128KB VMU Flash & 48x32 Monochrome LCD Display Manager
class DreamcastVmuUnit {
    std::array<uint8_t, 128 * 1024> flash_{};
    std::array<uint8_t, 192> lcd_48x32_{};

public:
    DreamcastVmuUnit() { flash_.fill(0xFF); }

    bool load_vmu_bin(const std::string& path) {
        std::ifstream f(path, std::ios::binary);
        if (!f) return false;
        f.read(reinterpret_cast<char*>(flash_.data()), flash_.size());
        return true;
    }

    bool save_vmu_bin(const std::string& path) const {
        std::filesystem::create_directories(std::filesystem::path(path).parent_path());
        std::ofstream f(path, std::ios::binary);
        if (!f) return false;
        f.write(reinterpret_cast<const char*>(flash_.data()), flash_.size());
        return true;
    }

    void write_lcd_icon(const uint8_t bitmap_192[192]) {
        for (size_t i = 0; i < 192; ++i) lcd_48x32_[i] = bitmap_192[i];
    }

    void print_lcd_preview() const {
        std::printf("[DREAMCAST VMU 48x32 LCD] Active Icon Frame Ready\n");
    }
};
