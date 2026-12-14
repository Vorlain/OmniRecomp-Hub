#!/usr/bin/env python3
import argparse
import json
import re
from pathlib import Path

ERA_SYSTEM_DLLS = [
    b"era.dll", b"d3d11_x.dll", b"d3d12_x.dll", b"xg.dll",
    b"xaudio2_9.dll", b"kernelx.dll", b"mmdevapi.dll",
]

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--project", required=True)
    args = parser.parse_args()

    proj = Path(args.project)
    work = proj / "work"
    pe_bytes = (work / "pe" / "Game.exe").read_bytes()

    detected_dlls = [dll.decode("ascii") for dll in ERA_SYSTEM_DLLS if re.search(re.escape(dll), pe_bytes, re.IGNORECASE)]
    dxbc_count = pe_bytes.count(b"DXBC")

    # Extract embedded achievement strings if present
    achievements = []
    for m in re.finditer(rb"<Achievement[^>]*Name=\"([^\"]{2,80})\"", pe_bytes):
        achievements.append(m.group(1).decode("utf-8", errors="ignore"))

    scan = {
        "era_imports": detected_dlls,
        "dxbc_shader_containers": dxbc_count,
        "achievements_found": len(achievements),
    }
    (work / "xboxone_scan.json").write_text(json.dumps(scan, indent=2), encoding="utf-8")
    print(f"[OK] Scanned Xbox One Era PE -> Imports={detected_dlls} | DXBC Shaders={dxbc_count}")

if __name__ == "__main__":
    main()
