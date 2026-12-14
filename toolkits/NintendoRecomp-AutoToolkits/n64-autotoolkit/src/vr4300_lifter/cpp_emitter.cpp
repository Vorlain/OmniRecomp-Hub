#include "vr4300_lifter/cpp_emitter.hpp"
#include "vr4300_lifter/fpu_alu_ops.hpp"
#include "n64_analyzer/vr4300_decoder.hpp"
#include <bit>
#include <format>
#include <fstream>
#include <unordered_set>

namespace n64::lifter {

CppEmitter::CppEmitter(const RomImage& rom,
                       const AnalysisReport& report,
                       const std::vector<LibultraMatch>& os_matches,
                       FaultLogger& logger)
    : rom_(rom), report_(report), logger_(logger) {
    for (const auto& m : os_matches) {
        hooked_symbols_[m.vaddr] = m.symbol_name;
    }
}

void CppEmitter::write_runtime_header(const std::filesystem::path& out_dir) const {
    std::ofstream out(out_dir / "n64_recomp_ctx.hpp");
    out << R"(#pragma once
#include "n64_runtime/runtime_core.hpp"
#include <bit>
#include <cmath>
#include <cstring>

namespace n64_rt {

template <typename T>
inline T mem_read(CpuContext& ctx, uint32_t vaddr) {
    const uint32_t phys = vaddr & 0x1FFFFFFFu;
    T val{};
    if (phys + sizeof(T) <= 0x800000u && ctx.rdram) {
        std::memcpy(&val, ctx.rdram + phys, sizeof(T));
        if constexpr (sizeof(T) == 2) val = static_cast<T>((static_cast<uint16_t>(val) >> 8) | (static_cast<uint16_t>(val) << 8));
        else if constexpr (sizeof(T) == 4) val = static_cast<T>(_byteswap_ulong(static_cast<uint32_t>(val)));
        else if constexpr (sizeof(T) == 8) val = static_cast<T>(_byteswap_uint64(static_cast<uint64_t>(val)));
    }
    return val;
}

template <typename T>
inline void mem_write(CpuContext& ctx, uint32_t vaddr, T val) {
    const uint32_t phys = vaddr & 0x1FFFFFFFu;
    if (phys + sizeof(T) <= 0x800000u && ctx.rdram) {
        if constexpr (sizeof(T) == 2) val = static_cast<T>((static_cast<uint16_t>(val) >> 8) | (static_cast<uint16_t>(val) << 8));
        else if constexpr (sizeof(T) == 4) val = static_cast<T>(_byteswap_ulong(static_cast<uint32_t>(val)));
        else if constexpr (sizeof(T) == 8) val = static_cast<T>(_byteswap_uint64(static_cast<uint64_t>(val)));
        std::memcpy(ctx.rdram + phys, &val, sizeof(T));
    }
}

void call_vaddr(CpuContext& ctx, uint32_t vaddr);
void invoke_libultra_hook(CpuContext& ctx, const char* symbol_name, uint32_t vaddr);

} // namespace n64_rt
)";

    std::ofstream runner(out_dir / "src" / "main_runner.cpp");
    runner << R"(#include "n64_runtime/runtime_core.hpp"
#include <fstream>
#include <unordered_set>
#include <iostream>

extern const std::unordered_map<uint32_t, n64_rt::RecompFunc> kRecompFunctionTable;

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Usage: game_recomp.exe <path_to_rom>\n";
        return 1;
    }
    auto& rt = n64_rt::global_runtime();
    if (!rt.load_rom(argv[1])) {
        std::cerr << "Failed to load ROM into 8MB RDRAM.\n";
        return 1;
    }
    rt.register_function_table(kRecompFunctionTable);
    rt.boot_and_run_entry();

    std::ofstream log_file("runtime_trace.log");
    for (const auto& line : rt.trace_log()) log_file << line << "\n";
    std::cout << "Execution finished. Trace entries: " << rt.trace_log().size()
              << " | PI DMAs: " << rt.dma_log().size() << "\n";
    return 0;
}
)";
}

void CppEmitter::write_project_cmake(const std::filesystem::path& out_dir) const {
    std::ofstream out(out_dir / "CMakeLists.txt");
    out << std::format(R"(cmake_minimum_required(VERSION 3.24)
project({0}_Recomp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(TOOLKIT_DIR "D:/Recompile Projects/N64AutoRecomp")
include_directories("${{TOOLKIT_DIR}}/include" .)

add_library(n64_rom_analyzer STATIC
    "${{TOOLKIT_DIR}}/src/n64_analyzer/rom_loader.cpp"
    "${{TOOLKIT_DIR}}/src/n64_analyzer/vr4300_decoder.cpp"
    "${{TOOLKIT_DIR}}/src/n64_analyzer/fault_logger.cpp"
    "${{TOOLKIT_DIR}}/src/n64_analyzer/code_analyzer.cpp"
    "${{TOOLKIT_DIR}}/src/n64_analyzer/zlib_inflate.cpp"
    "${{TOOLKIT_DIR}}/src/n64_analyzer/overlay_scanner.cpp"
    "${{TOOLKIT_DIR}}/src/n64_analyzer/libultra_detector.cpp"
)

add_library(n64_native_runtime STATIC
    "${{TOOLKIT_DIR}}/src/n64_runtime/runtime_core.cpp"
    "${{TOOLKIT_DIR}}/src/n64_runtime/os_scheduler.cpp"
)
target_link_libraries(n64_native_runtime PUBLIC n64_rom_analyzer)

file(GLOB RECOMP_SOURCES "src/*.cpp")
add_executable({0}_Recomp ${{RECOMP_SOURCES}})
target_link_libraries({0}_Recomp PRIVATE n64_native_runtime)
)", rom_.header().game_code);
}
std::string CppEmitter::emit_function_cpp(const DiscoveredFunction& fn, EmitStats& stats) const {
    if (auto it = hooked_symbols_.find(fn.start_vaddr); it != hooked_symbols_.end()) {
        stats.libultra_hooks_emitted++;
        return std::format("void {}(n64_rt::CpuContext& ctx) {{\n    n64_rt::invoke_libultra_hook(ctx, \"{}\", {:#010x}u);\n}}\n",
                           fn.name, it->second, fn.start_vaddr);
    }

    std::unordered_set<uint32_t> valid_labels;
    for (uint32_t scan_pc = fn.start_vaddr; scan_pc < fn.end_vaddr; scan_pc += 4) {
        const size_t scan_off = fn.rom_offset + (scan_pc - fn.start_vaddr);
        if (scan_off + 4 > rom_.size()) break;
        valid_labels.insert(scan_pc);
        const auto scan_inst = mips::decode_instruction(rom_.read_u32(scan_off), scan_pc);
        if (scan_inst.has_delay_slot && scan_off + 8 <= rom_.size()) scan_pc += 4;
    }

    std::string out = std::format("void {}(n64_rt::CpuContext& ctx) {{\n    ctx.r[0] = 0;\n", fn.name);
    for (uint32_t pc = fn.start_vaddr; pc < fn.end_vaddr; pc += 4) {
        const size_t off = fn.rom_offset + (pc - fn.start_vaddr);
        if (off + 4 > rom_.size()) break;

        out += std::format("L_{:08X}:;\n", pc);
        const auto inst = mips::decode_instruction(rom_.read_u32(off), pc);

        if (inst.has_delay_slot && off + 8 <= rom_.size()) {
            const auto delay_inst = mips::decode_instruction(rom_.read_u32(off + 4), pc + 4);
            const std::string delay_cpp = translate_single_instruction(delay_inst, stats);

            if (inst.op == mips::Opcode::Jal) {
                out += delay_cpp + "\n";
                out += std::format("    n64_rt::call_vaddr(ctx, {:#010x}u);\n", inst.target);
            } else if (inst.op == mips::Opcode::Jalr) {
                out += std::format("    {{ uint32_t target = static_cast<uint32_t>(ctx.r[{}]);\n{}\n    n64_rt::call_vaddr(ctx, target); }}\n", inst.rs, delay_cpp);
            } else if (inst.op == mips::Opcode::Jr && inst.is_return) {
                out += delay_cpp + "\n    return;\n";
            } else if (inst.op == mips::Opcode::Jr && !inst.is_return) {
                out += std::format("    {{ uint32_t target = static_cast<uint32_t>(ctx.r[{}]);\n{}\n    n64_rt::call_vaddr(ctx, target); return; }}\n", inst.rs, delay_cpp);
            } else if (inst.op == mips::Opcode::J) {
                out += delay_cpp + "\n";
                if (valid_labels.contains(inst.target)) out += std::format("    goto L_{:08X};\n", inst.target);
                else
                    out += std::format("    n64_rt::call_vaddr(ctx, {:#010x}u); return;\n", inst.target);
            } else if (inst.is_branch && valid_labels.contains(inst.target)) {
                std::string cond = "false";
                if (inst.op == mips::Opcode::Beq || inst.op == mips::Opcode::Beql) cond = std::format("ctx.r[{}] == ctx.r[{}]", inst.rs, inst.rt);
                else if (inst.op == mips::Opcode::Bne || inst.op == mips::Opcode::Bnel) cond = std::format("ctx.r[{}] != ctx.r[{}]", inst.rs, inst.rt);
                else if (inst.op == mips::Opcode::Blez || inst.op == mips::Opcode::Blezl) cond = std::format("static_cast<int64_t>(ctx.r[{}]) <= 0", inst.rs);
                else if (inst.op == mips::Opcode::Bgtz || inst.op == mips::Opcode::Bgtzl) cond = std::format("static_cast<int64_t>(ctx.r[{}]) > 0", inst.rs);
                else if (inst.op == mips::Opcode::Bltz || inst.op == mips::Opcode::Bltzl) cond = std::format("static_cast<int64_t>(ctx.r[{}]) < 0", inst.rs);
                else if (inst.op == mips::Opcode::Bgez || inst.op == mips::Opcode::Bgezl) cond = std::format("static_cast<int64_t>(ctx.r[{}]) >= 0", inst.rs);
                else if (inst.op == mips::Opcode::Bc1t || inst.op == mips::Opcode::Bc1tl) cond = "ctx.cp1_cond";
                else if (inst.op == mips::Opcode::Bc1f || inst.op == mips::Opcode::Bc1fl) cond = "!ctx.cp1_cond";

                if (inst.is_likely) {
                    out += std::format("    if ({}) {{\n{}\n        goto L_{:08X};\n    }}\n", cond, delay_cpp, inst.target);
                } else {
                    out += std::format("    {{ bool take = ({});\n{}\n    if (take) goto L_{:08X}; }}\n", cond, delay_cpp, inst.target);
                }
            } else {
                out += delay_cpp + "\n";
            }
            pc += 4; // Skip delay slot on next iteration
        } else {
            out += translate_single_instruction(inst, stats) + "\n";
        }
    }
    out += "}\n";
    return out;
}

EmitStats CppEmitter::emit_project(const std::filesystem::path& out_dir) const {
    EmitStats stats{};
    std::filesystem::create_directories(out_dir / "src");
    write_runtime_header(out_dir);
    write_project_cmake(out_dir);

    std::ofstream manifest(out_dir / "src" / "recomp_manifest.cpp");
    manifest << "#include \"n64_recomp_ctx.hpp\"\n#include <unordered_map>\n\n";

    std::ofstream funcs_cpp(out_dir / "src" / "boot_segment_00.cpp");
    funcs_cpp << "#include \"n64_recomp_ctx.hpp\"\n\n";

    for (const auto& [vaddr, fn] : report_.functions) {
        manifest << std::format("void {}(n64_rt::CpuContext& ctx);\n", fn.name);
        funcs_cpp << emit_function_cpp(fn, stats) << "\n";
        stats.functions_emitted++;
    }

    manifest << "\nextern const std::unordered_map<uint32_t, n64_rt::RecompFunc> kRecompFunctionTable = {\n";
    for (const auto& [vaddr, fn] : report_.functions) {
        manifest << std::format("    {{ {:#010x}u, &{} }},\n", vaddr, fn.name);
    }
    manifest << "};\n";

    logger_.log(FaultSeverity::Info, "CPP_EMIT", report_.boot_vaddr_start, 0x1000, 0,
                std::format("Emitted {} C++20 functions ({} libultra hooks, {} instructions).",
                            stats.functions_emitted, stats.libultra_hooks_emitted, stats.instructions_translated));
    return stats;
}

} // namespace n64::lifter












