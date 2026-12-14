#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

struct NintendoSaveHeader {
    char magic[8] = {'N', 'I', 'N', 'S', 'T', 'A', 'T', 'E'};
    uint32_t version = 1;
    uint32_t ram_bytes = 0;
    uint32_t sram_bytes = 0;
    uint64_t checksum = 0;
};

class NintendoSaveStateManager {
    std::deque<std::vector<uint8_t>> rewind_ring_;
    size_t max_rewind_frames_ = 180; // ~60s at 3 snapshots/sec

    static uint64_t fnv1a_64(const uint8_t* data, size_t len) {
        uint64_t h = 14695981039346656037ull;
        for (size_t i = 0; i < len; ++i) {
            h ^= data[i];
            h *= 1099511628211ull;
        }
        return h;
    }

public:
    bool save_state(const std::string& path, const std::vector<uint8_t>& ram, const std::vector<uint8_t>& sram = {}) {
        std::filesystem::create_directories(std::filesystem::path(path).parent_path());
        std::ofstream out(path, std::ios::binary);
        if (!out) return false;

        NintendoSaveHeader hdr{};
        hdr.ram_bytes = static_cast<uint32_t>(ram.size());
        hdr.sram_bytes = static_cast<uint32_t>(sram.size());
        hdr.checksum = fnv1a_64(ram.data(), ram.size());

        out.write(reinterpret_cast<const char*>(&hdr), sizeof(hdr));
        if (!ram.empty()) out.write(reinterpret_cast<const char*>(ram.data()), ram.size());
        if (!sram.empty()) out.write(reinterpret_cast<const char*>(sram.data()), sram.size());
        std::printf("[SAVE STATE] Saved slot -> %s (RAM=%uB, SRAM=%uB)\n", path.c_str(), hdr.ram_bytes, hdr.sram_bytes);
        return true;
    }

    bool load_state(const std::string& path, std::vector<uint8_t>& ram, std::vector<uint8_t>& sram) {
        std::ifstream in(path, std::ios::binary);
        if (!in) return false;

        NintendoSaveHeader hdr{};
        in.read(reinterpret_cast<char*>(&hdr), sizeof(hdr));
        if (std::memcmp(hdr.magic, "NINSTATE", 8) != 0) return false;

        ram.resize(hdr.ram_bytes);
        sram.resize(hdr.sram_bytes);
        if (hdr.ram_bytes > 0) in.read(reinterpret_cast<char*>(ram.data()), hdr.ram_bytes);
        if (hdr.sram_bytes > 0) in.read(reinterpret_cast<char*>(sram.data()), hdr.sram_bytes);

        if (fnv1a_64(ram.data(), ram.size()) != hdr.checksum) {
            std::printf("[SAVE STATE] Checksum mismatch in %s\n", path.c_str());
            return false;
        }
        std::printf("[SAVE STATE] Restored slot <- %s\n", path.c_str());
        return true;
    }

    void push_rewind_snapshot(const std::vector<uint8_t>& ram) {
        if (ram.empty() || ram.size() > 64 * 1024 * 1024) return;
        if (rewind_ring_.size() >= max_rewind_frames_) rewind_ring_.pop_front();
        rewind_ring_.push_back(ram);
    }

    bool pop_rewind_snapshot(std::vector<uint8_t>& ram) {
        if (rewind_ring_.empty()) return false;
        ram = std::move(rewind_ring_.back());
        rewind_ring_.pop_back();
        return true;
    }
};
