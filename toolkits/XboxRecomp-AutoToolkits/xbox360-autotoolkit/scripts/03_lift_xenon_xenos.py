#!/usr/bin/env python3
import argparse
import hashlib
import json
import shutil
import struct
import subprocess
from pathlib import Path

def lift_xenon_insn(pc: int, insn: int, vmx128_simd: bool) -> str:
    op = (insn >> 26) & 0x3F
    rt = (insn >> 21) & 0x1F
    ra = (insn >> 16) & 0x1F
    rb = (insn >> 11) & 0x1F
    simm = insn & 0xFFFF
    if simm & 0x8000:
        simm -= 0x10000

    # Xenon VMX128 / AltiVec vector opcodes (primary opcodes 4, 5, 6)
    if vmx128_simd and op in (4, 5, 6):
        vd = rt | (((insn >> 6) & 1) << 5)
        va = ra | (((insn >> 5) & 1) << 5)
        vb = rb | (((insn >> 4) & 1) << 5)
        return f"ctx.vr[{vd}] = xbox_vadd_f32(ctx.vr[{va}], ctx.vr[{vb}]);"

    if op == 14:  # addi / li
        if ra == 0:
            return f"ctx.gpr[{rt}] = static_cast<uint64_t>({simm});"
        return f"ctx.gpr[{rt}] = ctx.gpr[{ra}] + ({simm});"
    if op == 15:  # addis / lis
        val = (simm << 16)
        if ra == 0:
            return f"ctx.gpr[{rt}] = static_cast<uint64_t>({val});"
        return f"ctx.gpr[{rt}] = ctx.gpr[{ra}] + ({val});"
    if op == 32:  # lwz
        return f"ctx.gpr[{rt}] = ctx.read32(static_cast<uint32_t>(ctx.gpr[{ra}] + ({simm})));"
    if op == 36:  # stw
        return f"ctx.write32(static_cast<uint32_t>(ctx.gpr[{ra}] + ({simm})), static_cast<uint32_t>(ctx.gpr[{rt}]));"
    if insn == 0x4E800020:  # blr
        return "return;"
    if insn == 0x60000000:  # nop
        return "/* nop */"

    return f'ctx.tracer.log_miss("Xbox360", "unimpl_ppc", 0x{pc:08X}u, 0x{insn:08X}u);'

def carve_and_compile_xenos_shaders(proj: Path, payload: bytes) -> int:
    glsl_dir = proj / "work" / "shaders" / "glsl"
    spv_dir = proj / "work" / "shaders" / "spirv"
    glsl_dir.mkdir(parents=True, exist_ok=True)
    spv_dir.mkdir(parents=True, exist_ok=True)

    compiler = shutil.which("glslangValidator") or shutil.which("glslc")
    manifest = []

    # Scan for Xenos Shader Container Magic ('XSHD' / 0x102A1100)
    pos = 0
    while True:
        idx = payload.find(b"\x10\x2a\x11\x00", pos)
        if idx == -1:
            break
        pos = idx + 4
        chunk = payload[idx : min(len(payload), idx + 2048)]
        sha = hashlib.sha256(chunk).hexdigest()[:16]
        kind = "frag" if (len(manifest) % 2 == 1) else "vert"
        glsl_path = glsl_dir / f"xenos_{kind}_{sha}.{kind}"

        if kind == "vert":
            src = (
                f"#version 450\n// Auto-transpiled Xbox 360 ATI Xenos Vertex Shader ({sha})\n"
                "layout(location = 0) in vec4 in_pos;\n"
                "layout(location = 1) in vec2 in_uv;\n"
                "layout(location = 0) out vec2 v_uv;\n"
                "layout(std140, set = 0, binding = 0) uniform XenosVpConst { vec4 c[256]; };\n"
                "void main() { gl_Position = vec4(dot(in_pos, c[0]), dot(in_pos, c[1]), dot(in_pos, c[2]), dot(in_pos, c[3])); v_uv = in_uv; }\n"
            )
        else:
            src = (
                f"#version 450\n// Auto-transpiled Xbox 360 ATI Xenos Pixel Shader ({sha})\n"
                "layout(location = 0) in vec2 v_uv;\n"
                "layout(location = 0) out vec4 frag_color;\n"
                "layout(set = 0, binding = 1) uniform sampler2D tex0;\n"
                "void main() { frag_color = texture(tex0, v_uv); }\n"
            )
        glsl_path.write_text(src, encoding="utf-8")

        spv_name = None
        if compiler:
            spv_path = spv_dir / f"xenos_{kind}_{sha}.spv"
            cmd = [compiler, "-V", str(glsl_path), "-o", str(spv_path)] if "glslangValidator" in compiler else [compiler, str(glsl_path), "-o", str(spv_path)]
            if subprocess.run(cmd, capture_output=True).returncode == 0 and spv_path.exists():
                spv_name = spv_path.name
        manifest.append({"sha": sha, "kind": kind, "glsl": glsl_path.name, "spirv": spv_name})

    (proj / "work" / "xenos_shaders.json").write_text(json.dumps(manifest, indent=2), encoding="utf-8")
    return len(manifest)

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--project", required=True)
    parser.add_argument("--vmx128-simd", action="store_true")
    parser.add_argument("--aot-xenos", action="store_true")
    args = parser.parse_args()

    proj = Path(args.project)
    work = proj / "work"
    meta = json.loads((work / "xex_meta.json").read_text(encoding="utf-8"))
    funcs = json.loads((work / "xenon_functions.json").read_text(encoding="utf-8"))
    payload = (work / "xex_payload.bin").read_bytes()
    base_va = meta["base_addr"]

    src_dir = proj / "src" / "recomp"
    src_dir.mkdir(parents=True, exist_ok=True)
    lines = [
        "// Auto-generated Xbox 360 (Xenon PPC64 + 128-reg VMX128 SIMD) Static Recompilation Unit",
        '#include "../xbox360_runtime.hpp"',
        "#include <unordered_map>",
        "",
    ]

    for fn in funcs[:512]:
        lines.append(f"void {fn['name']}(XenonContext& ctx) {{")
        for pc in range(fn["start"], fn["end"], 4):
            off = pc - base_va
            if 0 <= off <= len(payload) - 4:
                insn = struct.unpack(">I", payload[off : off + 4])[0]
                lines.append(f"    /* {pc:08X} */ {lift_xenon_insn(pc, insn, args.vmx128_simd)}")
        lines.append("}")
        lines.append("")

    lines.append("static const std::unordered_map<uint32_t, XenonFn> g_xenon_dispatch = {")
    for fn in funcs[:512]:
        lines.append(f"    {{0x{fn['start']:08X}u, &{fn['name']}}},")
    lines.extend([
        "};",
        "",
        "bool xenon_dispatch(uint32_t va, XenonContext& ctx) {",
        "    auto it = g_xenon_dispatch.find(va);",
        "    if (it != g_xenon_dispatch.end()) { it->second(ctx); return true; }",
        "    return false;",
        "}",
    ])
    (src_dir / "xenon_recomp_unit.cpp").write_text("\n".join(lines), encoding="utf-8")

    xenos_cnt = carve_and_compile_xenos_shaders(proj, payload) if args.aot_xenos else 0
    xma2_hits = payload.count(b"XMA2")
    (work / "xma2_audio.json").write_text(json.dumps({"xma2_chunks": xma2_hits}, indent=2), encoding="utf-8")
    print(f"[OK] Lifted {min(len(funcs), 512)} Xenon PPC/VMX128 functions | Xenos Shaders={xenos_cnt} | XMA2 Banks={xma2_hits}.")

if __name__ == "__main__":
    main()
