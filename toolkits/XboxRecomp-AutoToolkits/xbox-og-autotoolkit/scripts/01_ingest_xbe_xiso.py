#!/usr/bin/env python3
import argparse
import json
import shutil
import struct
from pathlib import Path

XBE_MAGIC = b"XBEH"

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", required=True)
    parser.add_argument("--out", required=True)
    args = parser.parse_args()

    src = Path(args.input).resolve()
    proj = Path(args.out).resolve()
    work = proj / "work"
    work.mkdir(parents=True, exist_ok=True)

    xbe_out = work / "default.xbe"
    if src.is_dir():
        cand = src / "default.xbe"
        if not cand.exists():
            matches = list(src.rglob("*.xbe"))
            if not matches:
                raise RuntimeError(f"No .xbe found in {src}")
            cand = matches[0]
        shutil.copy2(cand, xbe_out)
    else:
        raw = src.read_bytes()
        if raw[:4] == XBE_MAGIC:
            shutil.copy2(src, xbe_out)
        else:
            idx = raw.find(XBE_MAGIC)
            if idx == -1:
                raise RuntimeError(f"Could not locate XBEH executable inside {src}")
            xbe_out.write_bytes(raw[idx:])

    hdr = xbe_out.read_bytes()
    if len(hdr) < 0x180 or hdr[:4] != XBE_MAGIC:
        raise RuntimeError("Invalid XBE header")

    base_addr, hdr_size, img_size = struct.unpack("<III", hdr[0x104:0x110])
    cert_addr, num_sections, sec_hdr_addr = struct.unpack("<III", hdr[0x118:0x124])
    oep_encoded, kthunk_encoded = struct.unpack("<II", hdr[0x128:0x130])

    oep_retail = oep_encoded ^ 0xA8FC57AB
    oep_debug = oep_encoded ^ 0x94859D4B
    entry_va = oep_retail if base_addr <= oep_retail < base_addr + img_size else oep_debug

    meta = {
        "title": src.stem,
        "base_addr": base_addr,
        "image_size": img_size,
        "num_sections": num_sections,
        "entry_va": entry_va,
        "kthunk_encoded": kthunk_encoded,
    }
    (work / "xbe_meta.json").write_text(json.dumps(meta, indent=2), encoding="utf-8")
    print(f"[OK] Ingested Original Xbox XBE ({src.stem}) | Base=0x{base_addr:08X} | Entry=0x{entry_va:08X}")

if __name__ == "__main__":
    main()
