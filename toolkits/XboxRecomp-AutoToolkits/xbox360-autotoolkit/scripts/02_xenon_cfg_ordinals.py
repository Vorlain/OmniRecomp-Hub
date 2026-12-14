#!/usr/bin/env python3
import argparse
import json
import struct
from collections import deque
from pathlib import Path

XBOXKRNL_ORDINALS = {
    0x000D: "KeSetBasePriorityThread",
    0x0011: "KeDelayExecutionThread",
    0x002B: "ExCreateThread",
    0x0052: "MmAllocatePhysicalMemoryEx",
    0x00D8: "NtCreateFile",
    0x00F3: "NtReadFile",
    0x0190: "VdSetDisplayMode",
    0x0194: "VdSwap",
}

def sign_ext(v: int, bits: int) -> int:
    if v & (1 << (bits - 1)):
        v -= 1 << bits
    return v

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--project", required=True)
    args = parser.parse_args()

    proj = Path(args.project)
    work = proj / "work"
    meta = json.loads((work / "xex_meta.json").read_text(encoding="utf-8"))
    code = (work / "xex_payload.bin").read_bytes()

    base_va = meta["base_addr"]
    entry_va = meta["entry_va"]

    def read_u32(va: int) -> int | None:
        off = va - base_va
        if 0 <= off <= len(code) - 4:
            return struct.unpack(">I", code[off : off + 4])[0]
        return None

    start_pc = entry_va if read_u32(entry_va) is not None else base_va
    discovered = {start_pc}
    worklist = deque([start_pc])
    funcs = []

    while worklist:
        fn_start = worklist.popleft()
        visited = set()
        q = deque([fn_start])
        max_pc = fn_start

        while q:
            pc = q.popleft()
            if pc in visited:
                continue
            insn = read_u32(pc)
            if insn is None:
                continue
            visited.add(pc)
            max_pc = max(max_pc, pc)

            op = (insn >> 26) & 0x3F
            if op == 18:  # b / bl
                li = sign_ext(insn & 0x03FFFFFC, 26)
                aa = (insn >> 1) & 1
                lk = insn & 1
                target = (li if aa else pc + li) & 0xFFFFFFFF
                if lk == 1:
                    if target not in discovered and read_u32(target) is not None:
                        discovered.add(target)
                        worklist.append(target)
                    q.append(pc + 4)
                else:
                    q.append(target)
                continue
            if op == 16:  # bc
                bd = sign_ext(insn & 0xFFFC, 16)
                aa = (insn >> 1) & 1
                q.append((bd if aa else pc + bd) & 0xFFFFFFFF)
                q.append(pc + 4)
                continue
            if op == 19 and ((insn >> 1) & 0x3FF) == 16 and (insn & 1) == 0:  # blr
                continue

            q.append(pc + 4)

        funcs.append({
            "name": f"xenon_sub_{fn_start:08X}",
            "start": fn_start,
            "end": max_pc + 4,
            "insn_count": len(visited),
        })

    funcs.sort(key=lambda f: f["start"])
    (work / "xenon_functions.json").write_text(json.dumps(funcs, indent=2), encoding="utf-8")
    (work / "xboxkrnl_ordinals.json").write_text(json.dumps(XBOXKRNL_ORDINALS, indent=2), encoding="utf-8")
    print(f"[OK] Discovered {len(funcs)} Xenon PowerPC functions & mapped xboxkrnl ordinals.")

if __name__ == "__main__":
    main()
