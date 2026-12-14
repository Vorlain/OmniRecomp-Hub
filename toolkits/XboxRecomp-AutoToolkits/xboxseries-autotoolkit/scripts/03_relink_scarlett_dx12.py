#!/usr/bin/env python3
import argparse
import hashlib
import json
from pathlib import Path

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--project", required=True)
    parser.add_argument("--fps-120", action="store_true")
    args = parser.parse_args()

    proj = Path(args.project)
    work = proj / "work"
    pe_in = work / "pe" / "Game.exe"
    patched = bytearray(pe_in.read_bytes())

    replacements = {
        b"d3d12_xs.dll": b"d3d12_hs.dll",
        b"d3d12_x.dll": b"d3d12_h.dll",
        b"xg_xs.dll": b"xg_hs.dll",
        b"dstorage_xs.dll": b"dstorage_hs.dll",
        b"kernelx.dll": b"kernelh.dll",
    }
    rewritten_imports = 0
    for old_b, new_b in replacements.items():
        pos = 0
        while True:
            idx = patched.find(old_b, pos)
            if idx == -1:
                break
            patched[idx : idx + len(old_b)] = new_b
            rewritten_imports += 1
            pos = idx + len(old_b)

    dxil_dir = work / "shaders" / "dxil"
    dxil_dir.mkdir(parents=True, exist_ok=True)
    dxil_manifest = []
    pos = 0
    while True:
        idx = patched.find(b"DXIL", pos)
        if idx == -1:
            break
        pos = idx + 4
        chunk = bytes(patched[idx : min(len(patched), idx + 4096)])
        sha = hashlib.sha256(chunk).hexdigest()[:16]
        out_s = dxil_dir / f"scarlett_dxil_{sha}.dxil"
        out_s.write_bytes(chunk)
        dxil_manifest.append({"file": out_s.name, "sha": sha, "offset": hex(idx)})

    vrr_patches = 0
    if args.fps_120:
        pos = 0
        while True:
            idx = patched.find(b"\xba\x02\x00\x00\x00\xe8", pos)
            if idx == -1:
                break
            patched[idx + 1] = 0x00  # Present(0, DXGI_PRESENT_ALLOW_TEARING) for unlocked 120Hz VRR
            vrr_patches += 1
            pos = idx + 6

    (work / "pe" / "Game_relinked.exe").write_bytes(patched)
    (work / "scarlett_relink.json").write_text(
        json.dumps({
            "rewritten_imports": rewritten_imports,
            "dxil_shaders_carved": len(dxil_manifest),
            "vrr_120fps_patches": vrr_patches,
        }, indent=2),
        encoding="utf-8",
    )
    print(f"[OK] Re-linked Scarlett PE (imports={rewritten_imports}, DXIL={len(dxil_manifest)}, 120HzVRR={vrr_patches}).")

if __name__ == "__main__":
    main()
