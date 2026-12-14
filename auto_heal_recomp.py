#!/usr/bin/env python3
import argparse
import json
import subprocess
import sys
from pathlib import Path

def find_built_binary(out_dir: Path):
    for pattern in ("build/Release/*.exe", "build/*.exe", "build/*"):
        for p in out_dir.glob(pattern):
            if p.is_file() and p.suffix not in (".obj", ".pdb", ".lib", ".exp", ".cmake", ".txt", ".json", ".log"):
                if sys.platform == "win32" or (p.stat().st_mode & 0o111):
                    return p
    return None

def auto_heal_project(out_dir: Path, passes: int = 3):
    out_dir = out_dir.resolve()
    src_dir = out_dir / "src"
    src_dir.mkdir(parents=True, exist_ok=True)
    stubs_hpp = src_dir / "auto_hle_stubs.hpp"

    known_misses = {}
    for p in range(1, passes + 1):
        exe = find_built_binary(out_dir)
        if not exe:
            break
        try:
            subprocess.run([str(exe)], cwd=str(out_dir), timeout=4, check=False)
        except subprocess.TimeoutExpired:
            pass

        new_count = 0
        for trace_file in out_dir.glob("*_trace_misses.jsonl"):
            for line in trace_file.read_text(encoding="utf-8", errors="ignore").splitlines():
                if not line.strip():
                    continue
                ev = json.loads(line)
                key = f"{ev.get('kind')}:{ev.get('pc')}:{ev.get('detail')}"
                if key not in known_misses:
                    known_misses[key] = ev
                    new_count += 1

        stub_lines = [
            "#pragma once",
            "#include <cstdint>",
            "inline uint64_t auto_hle_resolve_stub(uint64_t pc, uint64_t id) {",
            "    switch (id) {",
        ]
        seen_ids = set()
        for ev in known_misses.values():
            detail = str(ev.get("detail", "0x0"))
            if detail not in seen_ids:
                seen_ids.add(detail)
                stub_lines.append(f"        case {detail}ull: return 0;")
        stub_lines += ["        default: (void)pc; return 0;", "    }", "}"]
        stubs_hpp.write_text("\n".join(stub_lines) + "\n", encoding="utf-8")

        if new_count == 0:
            break
        if (out_dir / "CMakeLists.txt").exists():
            subprocess.run(["cmake", "-S", str(out_dir), "-B", str(out_dir / "build")], check=False)
            subprocess.run(["cmake", "--build", str(out_dir / "build"), "--config", "Release"], check=False)

if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--project", "-p", required=True)
    ap.add_argument("--passes", type=int, default=3)
    args = ap.parse_args()
    auto_heal_project(Path(args.project), args.passes)
