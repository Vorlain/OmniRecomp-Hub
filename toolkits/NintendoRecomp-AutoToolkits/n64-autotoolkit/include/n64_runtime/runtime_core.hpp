#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <string>
#include <unordered_map>
#include "n64_runtime/os_scheduler.hpp"
#include <vector>

namespace n64_rt {

struct CpuContext {
    std::array<uint64_t, 32> r{};
    std::array<double, 32> f{};
    uint64_t hi = 0;
    uint64_t lo = 0;
    uint32_t fcr31 = 0;
    bool cp1_cond = false;
    uint8_t* rdram = nullptr;
};

using RecompFunc = void(*)(CpuContext&);

struct DmaLogEntry {
    uint32_t rom_offset = 0;
    uint32_t rdram_vaddr = 0;
    uint32_t length = 0;
};

class RuntimeEnvironment {
public:
    static constexpr size_t kRdramSize = 8 * 1024 * 1024; // 8 MB Expansion Pak

    RuntimeEnvironment();

    bool load_rom(const std::filesystem::path& rom_path);
    void register_function_table(const std::unordered_map<uint32_t, RecompFunc>& table);
    void boot_and_run_entry();

    // Hardware DMA & Memory helpers
    void pi_dma_read(uint32_t rom_offset, uint32_t rdram_vaddr, uint32_t length);
    void call_vaddr(CpuContext& ctx, uint32_t vaddr);
    void handle_libultra_hook(CpuContext& ctx, const char* symbol_name, uint32_t vaddr);

    [[nodiscard]] CpuContext& cpu() noexcept { return cpu_; }
    [[nodiscard]] const std::vector<DmaLogEntry>& dma_log() const noexcept { return dma_log_; }
    [[nodiscard]] const std::vector<std::string>& trace_log() const noexcept { return trace_log_; }

private:
    std::vector<uint8_t> rdram_;
    std::vector<uint8_t> rom_data_;
    CpuContext cpu_{};
    uint32_t entry_point_ = 0x80000400u;
    std::unordered_map<uint32_t, RecompFunc> func_table_;
    std::vector<DmaLogEntry> dma_log_;
    public: std::vector<std::string> trace_log_;
    void log_trace(std::string msg);
    int call_depth_ = 0; private:
    OsScheduler scheduler_;
};

RuntimeEnvironment& global_runtime();

} // namespace n64_rt



