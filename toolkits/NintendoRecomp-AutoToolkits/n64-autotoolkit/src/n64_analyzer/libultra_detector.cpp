#include "n64_analyzer/libultra_detector.hpp"
#include "n64_analyzer/vr4300_decoder.hpp"
#include <format>

namespace n64 {

LibultraDetector::LibultraDetector(const RomImage& rom, FaultLogger& logger)
    : rom_(rom), logger_(logger) {}

std::vector<LibultraMatch> LibultraDetector::detect_symbols(AnalysisReport& report) const {
    std::vector<LibultraMatch> matches;

    for (auto& [vaddr, fn] : report.functions) {
        if (fn.rom_offset == 0 || fn.end_vaddr <= fn.start_vaddr) continue;

        bool touches_pi = false, touches_vi = false, touches_ai = false, touches_si = false;
        bool writes_pi_len = false, writes_ai_len = false, reads_vi_line = false;
        bool has_eret = false, touches_cop0_status = false;
        bool sw_off_08 = false, sw_off_38 = false, sw_off_98 = false, sw_off_118 = false;
        bool lw_off_08 = false, sh_off_04 = false;
        uint32_t lui_val[32] = {0};

        for (uint32_t pc = fn.start_vaddr; pc < fn.end_vaddr; pc += 4) {
            const size_t off = fn.rom_offset + (pc - fn.start_vaddr);
            if (off + 4 > rom_.size()) break;

            const auto inst = mips::decode_instruction(rom_.read_u32(off), pc);
            if (inst.op == mips::Opcode::Lui) {
                lui_val[inst.rt] = static_cast<uint32_t>(inst.uimm) << 16;
            } else if (inst.op == mips::Opcode::Sw || inst.op == mips::Opcode::Lw || inst.op == mips::Opcode::Sh) {
                const uint32_t addr = lui_val[inst.rs] + static_cast<int32_t>(inst.imm);
                if (inst.op == mips::Opcode::Sw) {
                    if (inst.imm == 0x08) sw_off_08 = true;
                    if (inst.imm == 0x38) sw_off_38 = true;
                    if (inst.imm == 0x98) sw_off_98 = true;
                    if (inst.imm == 0x118) sw_off_118 = true;
                } else if (inst.op == mips::Opcode::Lw && inst.imm == 0x08) {
                    lw_off_08 = true;
                } else if (inst.op == mips::Opcode::Sh && inst.imm == 0x04) {
                    sh_off_04 = true;
                }

                if (addr >= 0xA4600000u && addr < 0xA4600040u) {
                    touches_pi = true;
                    if (inst.op == mips::Opcode::Sw && (addr == 0xA4600008u || addr == 0xA460000Cu)) writes_pi_len = true;
                } else if (addr >= 0xA4400000u && addr < 0xA4400040u) {
                    touches_vi = true;
                    if (inst.op == mips::Opcode::Lw && addr == 0xA4400010u) reads_vi_line = true;
                } else if (addr >= 0xA4500000u && addr < 0xA4500020u) {
                    touches_ai = true;
                    if (inst.op == mips::Opcode::Sw && addr == 0xA4500004u) writes_ai_len = true;
                } else if (addr >= 0xA4800000u && addr < 0xA4800020u) {
                    touches_si = true;
                }
            } else if (inst.op == mips::Opcode::Eret) {
                has_eret = true;
            } else if ((inst.op == mips::Opcode::Mfc0 || inst.op == mips::Opcode::Mtc0) && inst.rd == 12) {
                touches_cop0_status = true;
            }
        }

        const auto record = [&](std::string sym, std::string reason) {
            fn.name = std::format("{}_{:08X}", sym, vaddr);
            matches.push_back(LibultraMatch{vaddr, std::move(sym), std::move(reason)});
        };

        if (sw_off_38 && sw_off_118) record("osCreateThread", "Initializes OSThread context offsets (+0x08/38/98/118)");
        else if (lw_off_08 && sh_off_04 && (fn.end_vaddr - fn.start_vaddr) <= 0x120) record("osStartThread", "Transitions OSThread state (+0x04) and reads priority (+0x08)");
        else if (writes_pi_len && touches_pi) record("osPiRawStartDma", "Writes PI_RD_LEN / PI_WR_LEN (0xA4600008/0C)");
        else if (writes_ai_len && touches_ai) record("osAiSetNextBuffer", "Writes AI_LEN_REG (0xA4500004)");
        else if (reads_vi_line && touches_vi) record("osViGetCurrentLine", "Reads VI_CURRENT_REG (0xA4400010)");
        else if (touches_si) record("osSiRawStartDma_or_Cont", "Accesses SI MMIO (0xA4800000)");
        else if (has_eret && touches_cop0_status) record("__osDispatchThread", "Restores COP0 Status and executes ERET");
    }

    logger_.log(FaultSeverity::Info, "LIBULTRA_SCAN", 0, 0, 0,
                std::format("Auto-identified {} libultra hardware/OS functions.", matches.size()));
    return matches;
}

} // namespace n64

