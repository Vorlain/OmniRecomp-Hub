#!/usr/bin/env python3
import argparse
import json
import re
import shutil
from pathlib import Path

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", required=True)
    parser.add_argument("--out", required=True)
    parser.add_argument("--profile", default="seriesx")
    args = parser.parse_args()

    src = Path(args.input).resolve()
    proj = Path(args.out).resolve()
    work = proj / "work"
    pe_dir = work / "pe"
    assets_dir = work / "assets"
    for d in (work, pe_dir, assets_dir):
        d.mkdir(parents=True, exist_ok=True)

    title = src.stem
    if src.is_dir():
        shutil.copytree(src, assets_dir, dirs_exist_ok=True)
        for cfg in list(assets_dir.rglob("MicrosoftGame.config")) + list(assets_dir.rglob("AppxManifest.xml")):
            txt = cfg.read_text(encoding="utf-8", errors="ignore")
            m = re.search(r'Name="([^"]+)"', txt)
            if m:
                title = m.group(1)
        exes = list(assets_dir.rglob("*.exe"))
        if not exes:
            raise RuntimeError(f"No Scarlett x86-64 PE executable found in {src}")
        main_exe = max(exes, key=lambda p: p.stat().st_size)
        shutil.copy2(main_exe, pe_dir / "Game.exe")
        for dll in assets_dir.rglob("*.dll"):
            shutil.copy2(dll, pe_dir / dll.name)
    else:
        raw = src.read_bytes()
        mz_idx = raw.find(b"MZ")
        if mz_idx == -1:
            raise RuntimeError(f"Could not locate Scarlett PE image inside {src}")
        (pe_dir / "Game.exe").write_bytes(raw[mz_idx:])

    meta = {
        "title": title,
        "hardware_profile": args.profile,
        "exe_file": "Game.exe",
    }
    (work / "xboxseries_meta.json").write_text(json.dumps(meta, indent=2), encoding="utf-8")
    print(f"[OK] Ingested Xbox Series X|S ({title}) | Profile={args.profile.upper()}")

if __name__ == "__main__":
    main()
