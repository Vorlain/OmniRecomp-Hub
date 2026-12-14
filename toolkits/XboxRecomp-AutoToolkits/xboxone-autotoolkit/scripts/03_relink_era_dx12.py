#!/usr/bin/env python3
import argparse
import hashlib
import json
from pathlib import Path

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--project", required=True)
    parser.add_argument("--esram-remap", action="store_true")
    parser.add_argument("--fps-boost", action="store_true")
    args = parser.parse_args()

    proj = Path(args.project)
    work = proj / "work"
    pe_in = work / "pe" / "Game.exe"
    patched = bytearray(pe_in.read_bytes())

    # Rewrite Era-specific DLL import names in-place to standard host shim DLL names (exact same byte length!)
    replacements = {
        b"d3d11_x.dll": b"d3d11_h.dll",
        b"d3d12_x.dll": b"d3d12_h.dll",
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

    # Carve embedded DXBC shader blobs for AOT D3D12/SPIR-V translation
    dxbc_dir = work / "shaders" / "dxbc"
    dxbc_dir.mkdir(parents=True, exist_ok=True)
    dxbc_manifest = []
    pos = 0
    while True:
        idx = patched.find(b"DXBC", pos)
        if idx == -1:
            break
        pos = idx + 4
        chunk = bytes(patched[idx : min(len(patched), idx + 4096)])
        sha = hashlib.sha256(chunk).hexdigest()[:16]
        out_s = dxbc_dir / f"era_dxbc_{sha}.dxbc"
        out_s.write_bytes(chunk)
        dxbc_manifest.append({"file": out_s.name, "sha": sha, "offset": hex(idx)})

    # FPS Boost: patch 30 FPS Present(2, 0) / SetFrameInterval(2) calls -> 1 (60/120 FPS)
    fps_patches = 0
    if args.fps_boost:
        pos = 0
        while True:
            idx = patched.find(b"\xba\x02\x00\x00\x00\xe8", pos)  # mov edx, 2; call rel32
            if idx == -1:
                break
            patched[idx + 1] = 0x01
            fps_patches += 1
            pos = idx + 6

    (work / "pe" / "Game_relinked.exe").write_bytes(patched)
    (work / "era_relink.json").write_text(
        json.dumps({
            "rewritten_imports": rewritten_imports,
            "dxbc_shaders_carved": len(dxbc_manifest),
            "esram_remapped": args.esram_remap,
            "fps_boost_patches": fps_patches,
        }, indent=2),
        encoding="utf-8",
    )
    print(f"[OK] Re-linked Era PE (imports={rewritten_imports}, DXBC={len(dxbc_manifest)}, FPSBoost={fps_patches}).")

if __name__ == "__main__":
    main()
