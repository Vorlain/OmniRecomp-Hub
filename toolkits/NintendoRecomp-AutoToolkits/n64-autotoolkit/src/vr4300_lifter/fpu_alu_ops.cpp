#include "vr4300_lifter/fpu_alu_ops.hpp"
#include <format>

namespace n64::lifter {

std::optional<std::string> translate_extended_op(const mips::Instruction& inst) {
    using mips::Opcode;
    using mips::FloatFmt;
    const auto sext32 = [](const std::string& e) {
        return std::format("static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>({})))", e);
    };

    switch (inst.op) {
        // Variable shifts & 64-bit shifts
        case Opcode::Sllv:  return inst.rd == 0 ? "    // nop" : std::format("    ctx.r[{}] = {};", inst.rd, sext32(std::format("static_cast<uint32_t>(ctx.r[{}]) << (ctx.r[{}] & 31)", inst.rt, inst.rs)));
        case Opcode::Srlv:  return inst.rd == 0 ? "    // nop" : std::format("    ctx.r[{}] = {};", inst.rd, sext32(std::format("static_cast<uint32_t>(ctx.r[{}]) >> (ctx.r[{}] & 31)", inst.rt, inst.rs)));
        case Opcode::Srav:  return inst.rd == 0 ? "    // nop" : std::format("    ctx.r[{}] = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(ctx.r[{}]) >> (ctx.r[{}] & 31)));", inst.rd, inst.rt, inst.rs);
        case Opcode::Dsll:  return inst.rd == 0 ? "    // nop" : std::format("    ctx.r[{}] = ctx.r[{}] << {};", inst.rd, inst.rt, inst.sa);
        case Opcode::Dsrl:  return inst.rd == 0 ? "    // nop" : std::format("    ctx.r[{}] = ctx.r[{}] >> {};", inst.rd, inst.rt, inst.sa);
        case Opcode::Dsra:  return inst.rd == 0 ? "    // nop" : std::format("    ctx.r[{}] = static_cast<uint64_t>(static_cast<int64_t>(ctx.r[{}]) >> {});", inst.rd, inst.rt, inst.sa);
        case Opcode::Dsll32:return inst.rd == 0 ? "    // nop" : std::format("    ctx.r[{}] = ctx.r[{}] << ({} + 32);", inst.rd, inst.rt, inst.sa);
        case Opcode::Dsrl32:return inst.rd == 0 ? "    // nop" : std::format("    ctx.r[{}] = ctx.r[{}] >> ({} + 32);", inst.rd, inst.rt, inst.sa);
        case Opcode::Dsra32:return inst.rd == 0 ? "    // nop" : std::format("    ctx.r[{}] = static_cast<uint64_t>(static_cast<int64_t>(ctx.r[{}]) >> ({} + 32));", inst.rd, inst.rt, inst.sa);

        // Multiply / Divide & HI/LO
        case Opcode::Mult:  return std::format("    {{ int64_t p = static_cast<int64_t>(static_cast<int32_t>(ctx.r[{}])) * static_cast<int32_t>(ctx.r[{}]); ctx.lo = {}; ctx.hi = {}; }}", inst.rs, inst.rt, sext32("static_cast<uint32_t>(p)"), sext32("static_cast<uint32_t>(static_cast<uint64_t>(p) >> 32)"));
        case Opcode::Multu: return std::format("    {{ uint64_t p = static_cast<uint64_t>(static_cast<uint32_t>(ctx.r[{}])) * static_cast<uint32_t>(ctx.r[{}]); ctx.lo = {}; ctx.hi = {}; }}", inst.rs, inst.rt, sext32("static_cast<uint32_t>(p)"), sext32("static_cast<uint32_t>(p >> 32)"));
        case Opcode::Div:   return std::format("    if (static_cast<int32_t>(ctx.r[{}]) != 0) {{ ctx.lo = {}; ctx.hi = {}; }}", inst.rt, sext32(std::format("static_cast<int32_t>(ctx.r[{}]) / static_cast<int32_t>(ctx.r[{}])", inst.rs, inst.rt)), sext32(std::format("static_cast<int32_t>(ctx.r[{}]) % static_cast<int32_t>(ctx.r[{}])", inst.rs, inst.rt)));
        case Opcode::Divu:  return std::format("    if (static_cast<uint32_t>(ctx.r[{}]) != 0) {{ ctx.lo = {}; ctx.hi = {}; }}", inst.rt, sext32(std::format("static_cast<uint32_t>(ctx.r[{}]) / static_cast<uint32_t>(ctx.r[{}])", inst.rs, inst.rt)), sext32(std::format("static_cast<uint32_t>(ctx.r[{}]) % static_cast<uint32_t>(ctx.r[{}])", inst.rs, inst.rt)));
        case Opcode::Mfhi:  return inst.rd == 0 ? "    // nop" : std::format("    ctx.r[{}] = ctx.hi;", inst.rd);
        case Opcode::Mflo:  return inst.rd == 0 ? "    // nop" : std::format("    ctx.r[{}] = ctx.lo;", inst.rd);
        case Opcode::Mthi:  return std::format("    ctx.hi = ctx.r[{}];", inst.rs);
        case Opcode::Mtlo:  return std::format("    ctx.lo = ctx.r[{}];", inst.rs);

        // 64-bit Loads & Stores
        case Opcode::Ld:    return inst.rt == 0 ? "    // nop" : std::format("    ctx.r[{}] = n64_rt::mem_read<uint64_t>(ctx, static_cast<uint32_t>(ctx.r[{}]) + {});", inst.rt, inst.rs, inst.imm);
        case Opcode::Sd:    return std::format("    n64_rt::mem_write<uint64_t>(ctx, static_cast<uint32_t>(ctx.r[{}]) + {}, ctx.r[{}]);", inst.rs, inst.imm, inst.rt);

        // COP1 Floating Point Loads, Stores & Moves
        case Opcode::Lwc1:  return std::format("    ctx.f[{}] = static_cast<double>(std::bit_cast<float>(n64_rt::mem_read<uint32_t>(ctx, static_cast<uint32_t>(ctx.r[{}]) + {})));", inst.ft, inst.rs, inst.imm);
        case Opcode::Swc1:  return std::format("    n64_rt::mem_write<uint32_t>(ctx, static_cast<uint32_t>(ctx.r[{}]) + {}, std::bit_cast<uint32_t>(static_cast<float>(ctx.f[{}])));", inst.rs, inst.imm, inst.ft);
        case Opcode::Ldc1:  return std::format("    ctx.f[{}] = std::bit_cast<double>(n64_rt::mem_read<uint64_t>(ctx, static_cast<uint32_t>(ctx.r[{}]) + {}));", inst.ft, inst.rs, inst.imm);
        case Opcode::Sdc1:  return std::format("    n64_rt::mem_write<uint64_t>(ctx, static_cast<uint32_t>(ctx.r[{}]) + {}, std::bit_cast<uint64_t>(ctx.f[{}]));", inst.rs, inst.imm, inst.ft);
        case Opcode::Mfc1:  return inst.rt == 0 ? "    // nop" : std::format("    ctx.r[{}] = {};", inst.rt, sext32(std::format("std::bit_cast<uint32_t>(static_cast<float>(ctx.f[{}]))", inst.fs)));
        case Opcode::Mtc1:  return std::format("    ctx.f[{}] = static_cast<double>(std::bit_cast<float>(static_cast<uint32_t>(ctx.r[{}])));", inst.fs, inst.rt);
        case Opcode::AddFmt:return std::format("    ctx.f[{}] = ctx.f[{}] + ctx.f[{}];", inst.fd, inst.fs, inst.ft);
        case Opcode::SubFmt:return std::format("    ctx.f[{}] = ctx.f[{}] - ctx.f[{}];", inst.fd, inst.fs, inst.ft);
        case Opcode::MulFmt:return std::format("    ctx.f[{}] = ctx.f[{}] * ctx.f[{}];", inst.fd, inst.fs, inst.ft);
        case Opcode::DivFmt:return std::format("    ctx.f[{}] = ctx.f[{}] / ctx.f[{}];", inst.fd, inst.fs, inst.ft);
        case Opcode::SqrtFmt:return std::format("    ctx.f[{}] = std::sqrt(ctx.f[{}]);", inst.fd, inst.fs);
        case Opcode::AbsFmt:return std::format("    ctx.f[{}] = std::fabs(ctx.f[{}]);", inst.fd, inst.fs);
        case Opcode::MovFmt:return std::format("    ctx.f[{}] = ctx.f[{}];", inst.fd, inst.fs);
        case Opcode::NegFmt:return std::format("    ctx.f[{}] = -ctx.f[{}];", inst.fd, inst.fs);
        case Opcode::CvtSFmt:
            if (inst.fmt == FloatFmt::W) return std::format("    ctx.f[{}] = static_cast<double>(static_cast<float>(std::bit_cast<int32_t>(static_cast<uint32_t>(std::bit_cast<uint64_t>(ctx.f[{}])))));", inst.fd, inst.fs);
            return std::format("    ctx.f[{}] = static_cast<double>(static_cast<float>(ctx.f[{}]));", inst.fd, inst.fs);
        case Opcode::CvtDFmt:return std::format("    ctx.f[{}] = static_cast<double>(ctx.f[{}]);", inst.fd, inst.fs);
        case Opcode::TruncWFmt:
        case Opcode::CvtWFmt:return std::format("    ctx.f[{}] = std::bit_cast<double>(static_cast<uint64_t>(static_cast<uint32_t>(static_cast<int32_t>(ctx.f[{}]))));", inst.fd, inst.fs);
        case Opcode::CFmt: {
            uint8_t cond = inst.raw & 0x0F;
            if (cond & 0x4) return std::format("    ctx.cp1_cond = (ctx.f[{}] < ctx.f[{}]);", inst.fs, inst.ft);
            if (cond & 0x2) return std::format("    ctx.cp1_cond = (ctx.f[{}] == ctx.f[{}]);", inst.fs, inst.ft);
            return "    ctx.cp1_cond = false;";
        }
        default:
            return std::nullopt;
    }
}

} // namespace n64::lifter
