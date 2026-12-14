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
    parser.add_argument("--profile", default="auto")
    args = parser.parse_args()

    src = Path(args.input).resolve()
    proj = Path(args.out).resolve()
    work = proj / "work"
    pe_dir = work / "pe"
    assets_dir = work / "assets"
    for d in (work, pe_dir, assets_dir):
        d.mkdir(parents=True, exist_ok=True)

    title = src.stem
    detected_profile = args.profile
    has_scorpio_4k = False

    if src.is_dir():
        shutil.copytree(src, assets_dir, dirs_exist_ok=True)
        for cfg in list(assets_dir.rglob("AppxManifest.xml")) + list(assets_dir.rglob("MicrosoftGame.config")):
            txt = cfg.read_text(encoding="utf-8", errors="ignore")
            m = re.search(r'Name="([^"]+)"', txt)
            if m:
                title = m.group(1)
            if "Scorpio" in txt or "XboxOneX" in txt or "4K" in txt:
                has_scorpio_4k = True
        exes = list(assets_dir.rglob("*.exe"))
        if not exes:
            raise RuntimeError(f"No x86-64 PE executable found in {src}")
        main_exe = max(exes, key=lambda p: p.stat().st_size)
        shutil.copy2(main_exe, pe_dir / "Game.exe")
        for dll in assets_dir.rglob("*.dll"):
            shutil.copy2(dll, pe_dir / dll.name)
    else:
        raw = src.read_bytes()
        mz_idx = raw.find(b"MZ")
        if mz_idx == -1:
            raise RuntimeError(f"Could not locate Windows/Era PE image inside {src}")
        (pe_dir / "Game.exe").write_bytes(raw[mz_idx:])

    if detected_profile == "auto":
        detected_profile = "onex" if has_scorpio_4k else "ones"

    meta = {
        "title": title,
        "hardware_profile": detected_profile,
        "scorpio_4k_assets": has_scorpio_4k,
        "esram_active": detected_profile in ("fat", "ones"),
        "exe_file": "Game.exe",
    }
    (work / "xboxone_meta.json").write_text(json.dumps(meta, indent=2), encoding="utf-8")
    print(f"[OK] Ingested Xbox One ({title}) | Profile={detected_profile.upper()} | Scorpio4K={has_scorpio_4k}")

if __name__ == "__main__":
    main()
