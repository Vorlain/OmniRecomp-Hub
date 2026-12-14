#pragma once
#include <array>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <string>

// Virtual Amiibo NFC Tag Emulator (3DS / Wii U / Switch / Switch 2 nn::nfp)
class NintendoAmiiboManager {
    std::array<uint8_t, 540> tag_data_{};
    bool tag_loaded_ = false;
    bool tag_in_range_ = false;
    std::string active_name_ = "None";

public:
    bool load_amiibo_bin(const char* path) {
        std::ifstream f(path, std::ios::binary);
        if (!f) return false;
        f.read(reinterpret_cast<char*>(tag_data_.data()), tag_data_.size());
        tag_loaded_ = f.gcount() >= 532;
        if (tag_loaded_) {
            active_name_ = path;
            tag_in_range_ = true;
            std::printf("[AMIIBO NFC] Loaded & placed tag: %s\n", path);
        }
        return tag_loaded_;
    }

    void generate_virtual_tag(uint32_t character_id, uint32_t variant_id) {
        tag_data_.fill(0);
        tag_data_[0] = 0x04; // NTAG215 UID prefix
        tag_data_[0x54] = static_cast<uint8_t>((character_id >> 8) & 0xFF);
        tag_data_[0x55] = static_cast<uint8_t>(character_id & 0xFF);
        tag_data_[0x56] = static_cast<uint8_t>(variant_id & 0xFF);
        tag_loaded_ = true;
        tag_in_range_ = true;
        active_name_ = "VirtualTag_" + std::to_string(character_id);
        std::printf("[AMIIBO NFC] Generated virtual NTAG215 (Char=0x%04X, Var=0x%02X)\n", character_id, variant_id);
    }

    void toggle_tap() {
        if (!tag_loaded_) generate_virtual_tag(0x0000, 0x01);
        tag_in_range_ = !tag_in_range_;
        std::printf("[AMIIBO NFC] Tag %s (%s)\n", tag_in_range_ ? "TAPPED ON READER" : "REMOVED", active_name_.c_str());
    }

    bool is_tag_present() const { return tag_loaded_ && tag_in_range_; }
    const uint8_t* raw_ntag215() const { return tag_data_.data(); }
};
