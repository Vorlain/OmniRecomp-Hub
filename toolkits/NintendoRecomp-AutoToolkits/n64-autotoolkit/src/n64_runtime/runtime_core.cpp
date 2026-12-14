#include "n64_runtime/runtime_core.hpp"
#include "n64_analyzer/rom_loader.hpp"
#include "n64_analyzer/vr4300_decoder.hpp"
#include <algorithm>
#include <cstring>
#include <format>
#include <fstream>
#include <iostream>

namespace n64_rt {

void RuntimeEnvironment::log_trace(std::string msg) {
    trace_log_.push_back(msg);
    std::ofstream f("runtime_trace.log", std::ios::app);
    if (f) f << msg << "\n";
}

RuntimeEnvironment::RuntimeEnvironment() : rdram_(kRdramSize, 0) {
    std::ofstream f("runtime_trace.log", std::ios::trunc);
    cpu_.rdram = rdram_.data();
    cpu_.r[29] = 0xFFFFFFFF803FFFF0ull; // Default initial $sp
}

bool RuntimeEnvironment::load_rom(const std::filesystem::path& rom_path) {
    auto rom = n64::RomImage::load_from_file(rom_path);
    if (!rom) return false;

    rom_data_ = rom->data();
    entry_point_ = rom->header().entry_point;

    // Simulate IPL3 boot: copy first 1 MB after header (0x1000..) into RDRAM at entry_point
    const size_t boot_bytes = std::min<size_t>(0x100000, rom_data_.size() > 0x1000 ? rom_data_.size() - 0x1000 : 0);
    const uint32_t phys_entry = entry_point_ & 0x1FFFFFFFu;
    if (phys_entry + boot_bytes <= rdram_.size()) {
        std::memcpy(rdram_.data() + phys_entry, rom_data_.data() + 0x1000, boot_bytes);
    }

    // Write standard N64 OS global variables in low RDRAM (osMemSize = 8MB, osTvType = NTSC)
    const auto write_be32 = [&](uint32_t phys, uint32_t val) {
        rdram_[phys + 0] = static_cast<uint8_t>((val >> 24) & 0xFF);
        rdram_[phys + 1] = static_cast<uint8_t>((val >> 16) & 0xFF);
        rdram_[phys + 2] = static_cast<uint8_t>((val >> 8) & 0xFF);
        rdram_[phys + 3] = static_cast<uint8_t>(val & 0xFF);
    };
    write_be32(0x00000300, 1);          // osTvType = NTSC (1)
    write_be32(0x00000304, 0);          // osRomType = Cartridge
    write_be32(0x00000308, 0xB0000000); // osRomBase
    write_be32(0x0000030C, 0);          // osResetType = Cold
    write_be32(0x00000310, rom->header().cic == n64::CicChip::CIC_NUS_6105 ? 5 : 2);
    write_be32(0x00000318, static_cast<uint32_t>(kRdramSize)); // osMemSize = 8 MB

    log_trace(std::format("[BOOT] Loaded {} ({} MB) at entry {:#010x}",
                                     rom->header().internal_name, rom_data_.size() / (1024 * 1024), entry_point_));
    return true;
}

void RuntimeEnvironment::register_function_table(const std::unordered_map<uint32_t, RecompFunc>& table) {
    func_table_ = table;
}

void RuntimeEnvironment::pi_dma_read(uint32_t rom_offset, uint32_t rdram_vaddr, uint32_t length) {
    const uint32_t phys = rdram_vaddr & 0x1FFFFFFFu;
    if (rom_offset < rom_data_.size() && phys < rdram_.size()) {
        const size_t safe_len = std::min<size_t>({length, rom_data_.size() - rom_offset, rdram_.size() - phys});
        std::memcpy(rdram_.data() + phys, rom_data_.data() + rom_offset, safe_len);
        dma_log_.push_back(DmaLogEntry{rom_offset, rdram_vaddr, static_cast<uint32_t>(safe_len)});
        log_trace(std::format("[PI_DMA] ROM {:#08x} -> RDRAM {:#010x} ({} bytes)",
                                         rom_offset, rdram_vaddr, safe_len));
    }
}

void RuntimeEnvironment::call_vaddr(CpuContext& ctx, uint32_t vaddr) {
    if (vaddr == 0) return;
    if (++call_depth_ > 256) {
        log_trace(std::format("[CALL_DEPTH_LIMIT] Stopped recursion at {:#010x}", vaddr));
        --call_depth_;
        return;
    }
    struct DepthGuard { int& d; ~DepthGuard() { --d; } } guard{call_depth_};
    if (auto it = func_table_.find(vaddr); it != func_table_.end()) {
        it->second(ctx);
        return;
    }

    // Dynamic RDRAM fallback for uncompiled thread entries & unpacked overlays
    log_trace(std::format("[DYNAMIC_FALLBACK] Executing RDRAM function @ {:#010x}", vaddr));
    uint32_t pc = vaddr;
    const auto sext32 = [](uint32_t v) -> uint64_t { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); };
    const auto rd32 = [&](uint32_t addr) -> uint32_t {
        uint32_t p = addr & 0x1FFFFFFFu;
        if (p + 4 > rdram_.size()) return 0;
        return (uint32_t(rdram_[p]) << 24) | (uint32_t(rdram_[p+1]) << 16) | (uint32_t(rdram_[p+2]) << 8) | uint32_t(rdram_[p+3]);
    };
    const auto wr32 = [&](uint32_t addr, uint32_t val) {
        uint32_t p = addr & 0x1FFFFFFFu;
        if (p + 4 > rdram_.size()) return;
        rdram_[p] = (val >> 24) & 0xFF; rdram_[p+1] = (val >> 16) & 0xFF; rdram_[p+2] = (val >> 8) & 0xFF; rdram_[p+3] = val & 0xFF;
    };

    for (int steps = 0; steps < 50000; ++steps) {
        ctx.r[0] = 0;
        const auto inst = n64::mips::decode_instruction(rd32(pc), pc);
        if (inst.op == n64::mips::Opcode::Invalid) break;

        uint32_t next_pc = pc + 4;
        auto exec_one = [&](const n64::mips::Instruction& ins) {
            ctx.r[0] = 0;
            using Op = n64::mips::Opcode;
            switch (ins.op) {
                case Op::Addiu: case Op::Addi: ctx.r[ins.rt] = sext32(uint32_t(ctx.r[ins.rs]) + int32_t(ins.imm)); break;
                case Op::Addu:  case Op::Add:  ctx.r[ins.rd] = sext32(uint32_t(ctx.r[ins.rs]) + uint32_t(ctx.r[ins.rt])); break;
                case Op::Subu:  case Op::Sub:  ctx.r[ins.rd] = sext32(uint32_t(ctx.r[ins.rs]) - uint32_t(ctx.r[ins.rt])); break;
                case Op::Lui:   ctx.r[ins.rt] = sext32(uint32_t(ins.uimm) << 16); break;
                case Op::Ori:   ctx.r[ins.rt] = ctx.r[ins.rs] | ins.uimm; break;
                case Op::Andi:  ctx.r[ins.rt] = ctx.r[ins.rs] & ins.uimm; break;
                case Op::Or:    ctx.r[ins.rd] = ctx.r[ins.rs] | ctx.r[ins.rt]; break;
                case Op::And:   ctx.r[ins.rd] = ctx.r[ins.rs] & ctx.r[ins.rt]; break;
                case Op::Sll:   ctx.r[ins.rd] = sext32(uint32_t(ctx.r[ins.rt]) << ins.sa); break;
                case Op::Srl:   ctx.r[ins.rd] = sext32(uint32_t(ctx.r[ins.rt]) >> ins.sa); break;
                case Op::Slt:   ctx.r[ins.rd] = (int64_t(ctx.r[ins.rs]) < int64_t(ctx.r[ins.rt])) ? 1 : 0; break;
                case Op::Sltu:  ctx.r[ins.rd] = (ctx.r[ins.rs] < ctx.r[ins.rt]) ? 1 : 0; break;
                case Op::Sltiu: ctx.r[ins.rt] = (ctx.r[ins.rs] < uint64_t(int64_t(ins.imm))) ? 1 : 0; break;
                case Op::Lw:    ctx.r[ins.rt] = sext32(rd32(uint32_t(ctx.r[ins.rs]) + ins.imm)); break;
                case Op::Sw:    wr32(uint32_t(ctx.r[ins.rs]) + ins.imm, uint32_t(ctx.r[ins.rt])); break;
                default: break;
            }
            ctx.r[0] = 0;
        };

        if (inst.has_delay_slot) {
            const auto delay = n64::mips::decode_instruction(rd32(pc + 4), pc + 4);
            if (inst.op == n64::mips::Opcode::Jal) {
                log_trace(std::format("[DYN_JAL] {:#010x} -> {:#010x} (a0={:#x}, a1={:#x}, a2={:#x})", pc, inst.target, uint32_t(ctx.r[4]), uint32_t(ctx.r[5]), uint32_t(ctx.r[6])));
                ctx.r[31] = sext32(pc + 8);
                exec_one(delay);
                call_vaddr(ctx, inst.target);
                next_pc = pc + 8;
            } else if (inst.op == n64::mips::Opcode::Jalr) {
                uint32_t t = uint32_t(ctx.r[inst.rs]);
                ctx.r[inst.rd] = sext32(pc + 8);
                exec_one(delay);
                call_vaddr(ctx, t);
                next_pc = pc + 8;
            } else if (inst.op == n64::mips::Opcode::Jr) {
                uint32_t t = uint32_t(ctx.r[inst.rs]);
                exec_one(delay);
                if (inst.is_return) return;
                next_pc = t;
            } else if (inst.op == n64::mips::Opcode::J) {
                exec_one(delay);
                next_pc = inst.target;
            } else if (inst.is_branch) {
                bool take = false;
                if (inst.op == n64::mips::Opcode::Beq || inst.op == n64::mips::Opcode::Beql) take = (ctx.r[inst.rs] == ctx.r[inst.rt]);
                else if (inst.op == n64::mips::Opcode::Bne || inst.op == n64::mips::Opcode::Bnel) take = (ctx.r[inst.rs] != ctx.r[inst.rt]);
                else if (inst.op == n64::mips::Opcode::Blez || inst.op == n64::mips::Opcode::Blezl) take = (int64_t(ctx.r[inst.rs]) <= 0);
                else if (inst.op == n64::mips::Opcode::Bgtz || inst.op == n64::mips::Opcode::Bgtzl) take = (int64_t(ctx.r[inst.rs]) > 0);
                else if (inst.op == n64::mips::Opcode::Bltz || inst.op == n64::mips::Opcode::Bltzl) take = (int64_t(ctx.r[inst.rs]) < 0);
                else if (inst.op == n64::mips::Opcode::Bgez || inst.op == n64::mips::Opcode::Bgezl) take = (int64_t(ctx.r[inst.rs]) >= 0);
                if (take || !inst.is_likely) exec_one(delay);
                next_pc = take ? inst.target : (pc + 8);
            }
        } else {
            exec_one(inst);
        }
        pc = next_pc;
    }
}

void RuntimeEnvironment::handle_libultra_hook(CpuContext& ctx, const char* symbol_name, uint32_t vaddr) {
    const std::string_view sym(symbol_name);
    if (sym == "osCreateThread") {
        // $a0 = OSThread*, $a1 = id, $a2 = entry_pc, $a3 = arg, sp+0x10 = stack_top, sp+0x14 = priority
        const uint32_t th = static_cast<uint32_t>(ctx.r[4]);
        const uint32_t entry = static_cast<uint32_t>(ctx.r[6]);
        const uint32_t arg = static_cast<uint32_t>(ctx.r[7]);
        const uint32_t sp_phys = (static_cast<uint32_t>(ctx.r[29]) + 0x10) & 0x1FFFFFFFu;
        uint32_t stk = 0; int32_t prio = 10;
        if (sp_phys + 8 <= rdram_.size()) {
            stk = (rdram_[sp_phys] << 24) | (rdram_[sp_phys+1] << 16) | (rdram_[sp_phys+2] << 8) | rdram_[sp_phys+3];
            prio = static_cast<int32_t>((rdram_[sp_phys+4] << 24) | (rdram_[sp_phys+5] << 16) | (rdram_[sp_phys+6] << 8) | rdram_[sp_phys+7]);
        }
        scheduler_.register_thread(th, entry, arg, stk, prio);
        uint32_t th_phys = th & 0x1FFFFFFFu;
        if (th_phys + 0x20 <= rdram_.size()) {
            rdram_[th_phys + 0x04] = (prio >> 24) & 0xFF; rdram_[th_phys + 0x05] = (prio >> 16) & 0xFF;
            rdram_[th_phys + 0x06] = (prio >> 8) & 0xFF;  rdram_[th_phys + 0x07] = prio & 0xFF;
            rdram_[th_phys + 0x10] = 0; rdram_[th_phys + 0x11] = 1; // OS_STATE_STOPPED = 1
        }
        th_phys = th & 0x1FFFFFFFu;
        if (th_phys + 0x20 <= rdram_.size()) {
            rdram_[th_phys + 0x04] = (prio >> 24) & 0xFF; rdram_[th_phys + 0x05] = (prio >> 16) & 0xFF;
            rdram_[th_phys + 0x06] = (prio >> 8) & 0xFF;  rdram_[th_phys + 0x07] = prio & 0xFF;
            rdram_[th_phys + 0x10] = 0; rdram_[th_phys + 0x11] = 1; // OS_STATE_STOPPED = 1
        }
        log_trace(std::format("[OS_THREAD] Created thread {:#010x} -> entry {:#010x} (prio {})", th, entry, prio));
    } else if (sym == "osStartThread") {
        const uint32_t th = static_cast<uint32_t>(ctx.r[4]);
        scheduler_.start_thread(th);
        log_trace(std::format("[OS_THREAD] Started thread {:#010x}", th));
        scheduler_.dispatch_next(*this, ctx);
    } else if (sym == "__osDispatchThread") {
        log_trace(std::format("[OS_SCHED] __osDispatchThread @ {:#010x}", vaddr));
        scheduler_.dispatch_next(*this, ctx);
    } else if (sym == "osPiRawStartDma") {
        // $a0 = direction (0=READ), $a1 = devAddr (ROM offset), $a2 = vAddr (RDRAM), $a3 = nbytes
        const uint32_t dir = static_cast<uint32_t>(ctx.r[4]);
        const uint32_t rom_off = static_cast<uint32_t>(ctx.r[5]) & 0x0FFFFFFFu;
        const uint32_t vaddr_dst = static_cast<uint32_t>(ctx.r[6]);
        const uint32_t len = static_cast<uint32_t>(ctx.r[7]);
        if (dir == 0) pi_dma_read(rom_off, vaddr_dst, len);
        ctx.r[2] = 0; // Return 0 (success)
    } else if (sym == "osViGetCurrentLine") {
        static uint32_t fake_line = 0;
        fake_line = (fake_line + 2) % 262;
        ctx.r[2] = fake_line;
    } else if (sym == "osAiSetNextBuffer") {
        ctx.r[2] = 0;
    } else {
        log_trace(std::format("[LIBULTRA] Called {} @ {:#010x}", sym, vaddr));
        ctx.r[2] = 0;
    }
}

void RuntimeEnvironment::boot_and_run_entry() {
    log_trace(std::format("[EXEC] Jumping to entry point {:#010x}...", entry_point_));
    call_vaddr(cpu_, entry_point_);
}

RuntimeEnvironment& global_runtime() {
    static RuntimeEnvironment env;
    return env;
}

// Bridge functions called directly by emitted C++20 game code
void call_vaddr(CpuContext& ctx, uint32_t vaddr) {
    global_runtime().call_vaddr(ctx, vaddr);
}

void invoke_libultra_hook(CpuContext& ctx, const char* symbol_name, uint32_t vaddr) {
    global_runtime().handle_libultra_hook(ctx, symbol_name, vaddr);
}

} // namespace n64_rt









